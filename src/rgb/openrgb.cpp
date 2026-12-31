#include "rgb/openrgb.h"

#include <QDataStream>
#include <QHostAddress>
#include <QIODevice>

namespace {
constexpr quint32 kCount = 0, kDescribe = 1, kName = 50, kColours = 1050, kDirect = 1100;
constexpr int kHeader = 16;
constexpr quint32 kMostBytes = 4 * 1024 * 1024, kMostDevices = 64;

// Reads the little-endian fields of a description and notices running off its end.
struct Reader {
    QDataStream in;

    explicit Reader(const QByteArray &data) : in(data) { in.setByteOrder(QDataStream::LittleEndian); }
    quint16 small() {
        quint16 value = 0;
        in >> value;
        return value;
    }
    quint32 large() {
        quint32 value = 0;
        in >> value;
        return value;
    }
    void skip(qint64 bytes) {
        if (bytes < 0 || bytes > kMostBytes || in.skipRawData(int(bytes)) != bytes) {
            in.setStatus(QDataStream::ReadPastEnd);
        }
    }
    void text() { skip(small()); }
    bool good() const { return in.status() == QDataStream::Ok; }
};
}

int lightCount(const QByteArray &description) {
    Reader data(description);
    data.skip(8); // size and device type
    for (int i = 0; i < 5; ++i) {
        data.text(); // name, description, version, serial, location
    }
    const quint16 modes = data.small();
    data.skip(4); // the active mode
    for (int i = 0; i < modes && data.good(); ++i) {
        data.text();
        data.skip(9 * 4);
        data.skip(4 * data.small()); // the mode's colours
    }
    const quint16 zones = data.small();
    for (int i = 0; i < zones && data.good(); ++i) {
        data.text();
        data.skip(4 * 4);
        data.skip(data.small()); // the matrix map
    }
    const quint16 lights = data.small();
    for (int i = 0; i < lights && data.good(); ++i) {
        data.text();
        data.skip(4);
    }
    const quint16 colours = data.small();
    return data.good() ? colours : -1;
}

OpenRgb::OpenRgb(quint16 port, QObject *parent) : QObject(parent), m_port(port) {
    m_patience.setSingleShot(true);
    m_patience.setInterval(3000);
    connect(&m_patience, &QTimer::timeout, this, [this] { finish("OpenRGB did not answer."); });
    connect(&m_socket, &QTcpSocket::connected, this, [this] {
        send(0, kName, QByteArray("Underdeck\0", 10));
        send(0, kCount);
    });
    connect(&m_socket, &QTcpSocket::readyRead, this, &OpenRgb::read);
    connect(&m_socket, &QTcpSocket::errorOccurred, this,
            [this] { finish("Start OpenRGB with its SDK server turned on."); });
}

void OpenRgb::set(const QString &colour) {
    const QColor wanted(colour);
    if (!wanted.isValid()) {
        return;
    }
    if (m_busy) {
        m_wanted = wanted; // the last tap wins
        return;
    }
    m_colour = wanted;
    m_wanted = QColor();
    m_busy = true;
    m_buffer.clear();
    m_count = m_device = 0;
    m_patience.start();
    m_socket.abort(); // whatever is left of the last change
    m_socket.connectToHost(QHostAddress::LocalHost, m_port);
}

void OpenRgb::send(quint32 device, quint32 id, const QByteArray &data) {
    QByteArray packet("ORGB");
    QDataStream out(&packet, QIODevice::Append);
    out.setByteOrder(QDataStream::LittleEndian);
    out << device << id << quint32(data.size());
    m_socket.write(packet + data);
}

void OpenRgb::read() {
    m_buffer += m_socket.readAll();
    while (m_busy && m_buffer.size() >= kHeader) {
        Reader header(m_buffer.mid(4, kHeader - 4));
        header.large(); // the device
        const quint32 id = header.large(), size = header.large();
        if (!m_buffer.startsWith("ORGB") || size > kMostBytes) {
            finish("That is not OpenRGB.");
            return;
        }
        if (m_buffer.size() < kHeader + qsizetype(size)) {
            return;
        }
        const QByteArray data = m_buffer.mid(kHeader, size);
        m_buffer.remove(0, kHeader + size);
        if (id == kCount) {
            m_count = qMin(Reader(data).large(), kMostDevices);
            next();
        } else if (id == kDescribe) {
            const int lights = lightCount(data);
            if (lights > 0) {
                QByteArray colours;
                QDataStream out(&colours, QIODevice::WriteOnly);
                out.setByteOrder(QDataStream::LittleEndian);
                out << quint32(6 + 4 * lights) << quint16(lights);
                for (int i = 0; i < lights; ++i) {
                    out << quint8(m_colour.red()) << quint8(m_colour.green()) << quint8(m_colour.blue()) << quint8(0);
                }
                send(m_device, kDirect);
                send(m_device, kColours, colours);
            }
            ++m_device;
            next();
        }
    }
}

void OpenRgb::next() {
    if (m_device < m_count) {
        m_patience.start();
        send(m_device, kDescribe);
    } else {
        finish(m_count ? QString() : QStringLiteral("OpenRGB found no lights."));
    }
}

void OpenRgb::finish(const QString &status) {
    if (!m_busy) {
        return;
    }
    m_busy = false;
    m_patience.stop();
    m_socket.disconnectFromHost(); // sends what is still waiting first
    m_status = status;
    emit changed();
    if (m_wanted.isValid()) {
        const QString wanted = m_wanted.name();
        m_wanted = QColor();
        QTimer::singleShot(100, this, [this, wanted] { set(wanted); });
    }
}
