#include "app/brightness.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QDBusVariant>
#include <QProcess>
#include <QRegularExpression>
#include <QStandardPaths>
#include <algorithm>

namespace {
const QString kService = QStringLiteral("org.kde.ScreenBrightness");
const QString kRoot = QStringLiteral("/org/kde/ScreenBrightness");

// A property of one of KDE's objects, asked for with a short wait.
QVariant asked(const QString &path, const QString &interface, const QString &name) {
    QDBusMessage ask = QDBusMessage::createMethodCall(kService, path, "org.freedesktop.DBus.Properties", "Get");
    ask << interface << name;
    const QDBusMessage answer = QDBusConnection::sessionBus().call(ask, QDBus::Block, 1000);
    return answer.type() == QDBusMessage::ReplyMessage && !answer.arguments().isEmpty()
        ? answer.arguments().first().value<QDBusVariant>().variant() : QVariant();
}

// Runs ddcutil without holding up the dashboard, for the screen can be slow to answer.
void ddc(QObject *owner, const QStringList &arguments, std::function<void(const QByteArray &)> then) {
    auto *process = new QProcess(owner);
    QObject::connect(process, &QProcess::finished, owner, [process, then](int code) {
        process->deleteLater();
        then(code == 0 ? process->readAllStandardOutput() : QByteArray());
    });
    QObject::connect(process, &QProcess::errorOccurred, owner, [process, then](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            process->deleteLater();
            then({});
        }
    });
    process->start(QStringLiteral("ddcutil"), arguments);
}
}

int ddcBus(const QByteArray &detect, const QString &connector) {
    static const QRegularExpression bus(QStringLiteral("I2C bus:\\s+/dev/i2c-(\\d+)"));
    // "card1-HDMI-A-1": the connector, after the graphics card's own name.
    const QRegularExpression on("DRM[_ ]connector:\\s+card\\d+-" + QRegularExpression::escape(connector) + "\\s*$",
                                QRegularExpression::MultilineOption);
    for (const QString &screen : QString::fromUtf8(detect).split("\n\n")) {
        const auto found = bus.match(screen);
        if (found.hasMatch() && on.match(screen).hasMatch()) {
            return found.captured(1).toInt();
        }
    }
    return -1;
}

double ddcShare(const QByteArray &answer) {
    // "VCP 10 C 90 100": the value and the most it can be.
    const QList<QByteArray> words = answer.simplified().split(' ');
    const int most = words.value(4).toInt();
    return words.value(1) == "10" && most > 0 ? std::clamp(words.value(3).toInt() / double(most), 0.0, 1.0) : -1;
}

Brightness::Brightness(std::function<Screen()> screen, QObject *parent) : QObject(parent), m_screen(std::move(screen)) {
    m_write.setSingleShot(true);
    m_write.setInterval(150);
    connect(&m_write, &QTimer::timeout, this, &Brightness::write);
    QDBusConnection::sessionBus().connect(kService, kRoot, kService, QStringLiteral("BrightnessChanged"), this,
                                          SLOT(reread()));
}

void Brightness::show(double level) {
    m_level = level;
    emit changed();
}

void Brightness::refresh() {
    const Screen screen = m_screen();
    if (askKde(screen)) {
        return;
    }
    m_display.clear();
    askDdc(screen);
}

// False when KDE's service is not there or does not know this screen for certain.
bool Brightness::askKde(const Screen &screen) {
    if (screen.model.isEmpty()) {
        return false;
    }
    const QStringList names = asked(kRoot, kService, "DisplaysDBusNames").toStringList();
    QStringList matches;
    for (const QString &name : names) {
        const QString path = kRoot + "/" + name;
        if (asked(path, kService + ".Display", "Label").toString().contains(screen.model, Qt::CaseInsensitive)) {
            matches << path;
        }
    }
    // Two screens of one model cannot be told apart here, so neither is touched.
    if (matches.size() != 1) {
        return false;
    }
    m_display = matches.first();
    m_bus = -1;
    const QString display = kService + ".Display";
    m_maximum = asked(m_display, display, "MaxBrightness").toInt();
    if (m_maximum <= 0) {
        m_display.clear();
        return false;
    }
    show(asked(m_display, display, "Brightness").toInt() / double(m_maximum));
    return true;
}

void Brightness::askDdc(const Screen &screen) {
    if (m_busy) {
        return;
    }
    if (screen.connector.isEmpty() || QStandardPaths::findExecutable(QStringLiteral("ddcutil")).isEmpty()) {
        m_bus = -1;
        emit changed();
        return;
    }
    m_busy = true;
    ddc(this, {"detect", "--brief"}, [this, screen](const QByteArray &detect) {
        const int bus = ddcBus(detect, screen.connector);
        if (bus < 0) {
            m_busy = false;
            m_bus = -1;
            emit changed();
            return;
        }
        ddc(this, {"--bus", QString::number(bus), "getvcp", "10", "--brief"}, [this, bus](const QByteArray &answer) {
            m_busy = false;
            const double share = ddcShare(answer);
            m_bus = share < 0 ? -1 : bus;
            show(std::max(0.0, share));
        });
    });
}

void Brightness::reread() {
    if (!m_display.isEmpty() && !m_write.isActive()) {
        show(asked(m_display, kService + ".Display", "Brightness").toInt() / double(m_maximum));
    }
}

void Brightness::set(double level) {
    if (!ready()) {
        return;
    }
    show(std::clamp(level, kLowest, 1.0));
    if (!m_write.isActive()) {
        m_write.start();
    }
}

void Brightness::write() {
    if (!m_display.isEmpty()) {
        // 1: without KDE's own pop-up, since the slider already shows it.
        QDBusMessage ask = QDBusMessage::createMethodCall(kService, m_display, kService + ".Display", "SetBrightness");
        ask << int(m_level * m_maximum) << uint(1);
        QDBusConnection::sessionBus().asyncCall(ask);
    } else if (m_bus >= 0 && !m_busy) {
        m_busy = true;
        const double sent = m_level;
        ddc(this, {"--bus", QString::number(m_bus), "setvcp", "10", QString::number(qRound(sent * 100))},
            [this, sent](const QByteArray &) {
                m_busy = false;
                if (sent != m_level) {
                    m_write.start(); // the slider moved on meanwhile
                }
            });
    } else if (m_bus >= 0) {
        m_write.start();
    }
}
