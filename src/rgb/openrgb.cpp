#include "rgb/openrgb.h"

#include "rgb/protocol.h"

#include <QDataStream>
#include <QHostAddress>
#include <QIODevice>
#include <QtEndian>

namespace {
constexpr quint32 kCount = 0, kDescribe = 1, kVersion = 40, kName = 50, kProfiles = 150, kLoadProfile = 152,
                  kColours = 1050, kDirect = 1100, kMode = 1101;
constexpr quint32 kSpoken = 2; // the newest protocol used: it added profiles
constexpr int kHeader = 16;
constexpr quint32 kMostBytes = 4 * 1024 * 1024, kMostDevices = 64;

QByteArray number(quint32 value) {
    QByteArray bytes(4, 0);
    qToLittleEndian(value, bytes.data());
    return bytes;
}

QVariantMap row(const QString &kind, const QString &label, const QString &name) {
    return {{"name", kind + ':' + name}, {"label", label + name}, {"current", false}};
}
}

OpenRgb::OpenRgb(quint16 port, QObject *parent) : QObject(parent), m_port(port) {
    m_patience.setSingleShot(true);
    m_patience.setInterval(3000);
    connect(&m_patience, &QTimer::timeout, this, [this] { finish("OpenRGB did not answer."); });
    connect(&m_socket, &QTcpSocket::connected, this, [this] {
        send(0, kName, QByteArray("Underdeck\0", 10));
        send(0, kVersion, number(kSpoken)); // an old server says nothing
        send(0, kCount);
    });
    connect(&m_socket, &QTcpSocket::readyRead, this, &OpenRgb::read);
    connect(&m_socket, &QTcpSocket::errorOccurred, this,
            [this] { finish("Start OpenRGB with its SDK server turned on."); });
}

void OpenRgb::set(const QString &colour) {
    if (QColor(colour).isValid()) {
        start({Kind::Colour, colour});
    }
}

void OpenRgb::look() {
    start({Kind::Look, QString()});
}

void OpenRgb::choose(const QString &choice) {
    const QString value = choice.section(':', 1);
    if (choice.startsWith("effect:")) {
        start({Kind::Effect, value});
    } else if (choice.startsWith("profile:")) {
        start({Kind::Profile, value});
    }
}

void OpenRgb::start(const Job &job) {
    if (m_job.kind != Kind::None) {
        m_wanted = job; // the last tap wins
        return;
    }
    m_job = job;
    m_wanted = Job();
    m_buffer.clear();
    m_effects.clear();
    m_profiles.clear();
    m_count = m_device = m_version = 0;
    m_patience.start();
    m_socket.abort(); // whatever is left of the last request
    m_socket.connectToHost(QHostAddress::LocalHost, m_port);
}

void OpenRgb::send(quint32 device, quint32 id, const QByteArray &data) {
    m_socket.write("ORGB" + number(device) + number(id) + number(quint32(data.size())) + data);
}

void OpenRgb::read() {
    m_buffer += m_socket.readAll();
    while (m_job.kind != Kind::None && m_buffer.size() >= kHeader) {
        const quint32 id = qFromLittleEndian<quint32>(m_buffer.constData() + 8);
        const quint32 size = qFromLittleEndian<quint32>(m_buffer.constData() + 12);
        if (!m_buffer.startsWith("ORGB") || size > kMostBytes) {
            finish("That is not OpenRGB.");
            return;
        }
        if (m_buffer.size() < kHeader + qsizetype(size)) {
            return;
        }
        const QByteArray data = m_buffer.mid(kHeader, size);
        m_buffer.remove(0, kHeader + size);
        const quint32 first = data.size() >= 4 ? qFromLittleEndian<quint32>(data.constData()) : 0;
        if (id == kVersion) {
            m_version = qMin(first, kSpoken);
        } else if (id == kCount) {
            m_count = qMin(first, kMostDevices);
            begin();
        } else if (id == kProfiles) {
            m_profiles = readProfiles(data);
            next();
        } else if (id == kDescribe) {
            apply(data);
            ++m_device;
            next();
        }
    }
}

// What comes before going through the devices.
void OpenRgb::begin() {
    if (m_job.kind == Kind::Look && m_version >= 2) {
        send(0, kProfiles);
        return;
    }
    if (m_job.kind == Kind::Profile) {
        if (m_version < 2) {
            finish("This OpenRGB is too old for profiles.");
            return;
        }
        // The server only reads the profile in: each device is then told to show it.
        send(0, kLoadProfile, m_job.value.toUtf8() + '\0');
    }
    next();
}

void OpenRgb::apply(const QByteArray &description) {
    const RgbDevice device = readDevice(description, int(m_version));
    if (!device.good) {
        return;
    }
    const auto use = [&](int mode) {
        const QByteArray &block = device.modes.at(mode).block;
        send(m_device, kMode, number(quint32(8 + block.size())) + number(quint32(mode)) + block);
    };
    const auto paint = [&](const QByteArray &colours) {
        send(m_device, kColours, number(quint32(4 + colours.size())) + colours);
    };
    if (m_job.kind == Kind::Colour && device.lights > 0) {
        const QColor colour(m_job.value);
        QByteArray colours;
        QDataStream out(&colours, QIODevice::WriteOnly);
        out.setByteOrder(QDataStream::LittleEndian);
        out << quint16(device.lights);
        for (int i = 0; i < device.lights; ++i) {
            out << quint8(colour.red()) << quint8(colour.green()) << quint8(colour.blue()) << quint8(0);
        }
        send(m_device, kDirect);
        paint(colours);
    } else if (m_job.kind == Kind::Profile) {
        if (device.active >= 0 && device.active < device.modes.size()) {
            use(device.active);
        }
        if (device.lights > 0) {
            paint(device.colours);
        }
    }
    for (int i = 0; i < device.modes.size(); ++i) {
        const QString &name = device.modes.at(i).name;
        if (m_job.kind == Kind::Effect && name == m_job.value) {
            use(i);
            break;
        }
        // "Direct" is what a plain colour uses, so it is not an effect to offer.
        if (m_job.kind == Kind::Look && name != "Direct" && !m_effects.contains(name)) {
            m_effects << name;
        }
    }
}

void OpenRgb::next() {
    if (m_device < m_count) {
        m_patience.start();
        send(m_device, kDescribe, m_version ? number(m_version) : QByteArray());
    } else {
        finish(m_count ? QString() : QStringLiteral("OpenRGB found no lights."));
    }
}

void OpenRgb::finish(const QString &status) {
    if (m_job.kind == Kind::None) {
        return;
    }
    const bool looked = m_job.kind == Kind::Look;
    m_job = Job();
    m_patience.stop();
    m_socket.disconnectFromHost(); // sends what is still waiting first
    m_status = status;
    if (looked) {
        m_choices.clear();
        for (const QString &name : std::as_const(m_profiles)) {
            m_choices << row("profile", "Profile: ", name);
        }
        for (const QString &name : std::as_const(m_effects)) {
            m_choices << row("effect", "Effect: ", name);
        }
        if (m_choices.isEmpty() && m_status.isEmpty()) {
            m_status = "OpenRGB offers no effects or profiles here.";
        }
    }
    emit changed();
    if (m_wanted.kind != Kind::None) {
        const Job wanted = m_wanted;
        m_wanted = Job();
        QTimer::singleShot(100, this, [this, wanted] { start(wanted); });
    }
}
