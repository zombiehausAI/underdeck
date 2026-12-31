#include "app/actions.h"

#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusPendingCallWatcher>
#include <QDBusReply>
#include <QDateTime>
#include <QProcess>
#include <QStandardPaths>

namespace {
QDBusInterface screenSaver() {
    return QDBusInterface(QStringLiteral("org.freedesktop.ScreenSaver"),
                          QStringLiteral("/org/freedesktop/ScreenSaver"),
                          QStringLiteral("org.freedesktop.ScreenSaver"));
}

QDBusInterface notifications() {
    return QDBusInterface(QStringLiteral("org.freedesktop.Notifications"),
                          QStringLiteral("/org/freedesktop/Notifications"),
                          QStringLiteral("org.freedesktop.Notifications"));
}

// KDE closes programs properly first, so it is asked before the system is.
bool askKde(const QString &method) {
    const QDBusMessage ask = QDBusMessage::createMethodCall(
        QStringLiteral("org.kde.Shutdown"), QStringLiteral("/Shutdown"), QStringLiteral("org.kde.Shutdown"), method);
    return QDBusConnection::sessionBus().call(ask).type() != QDBusMessage::ErrorMessage;
}

// logind, which lets whoever sits at the machine do these without a password.
void askSystem(const QString &method) {
    QDBusMessage ask = QDBusMessage::createMethodCall(
        QStringLiteral("org.freedesktop.login1"), QStringLiteral("/org/freedesktop/login1"),
        QStringLiteral("org.freedesktop.login1.Manager"), method);
    ask << true; // let the system ask for a password if it must
    QDBusConnection::systemBus().asyncCall(ask);
}
}

Actions::Actions(QObject *parent) : QObject(parent) {
    // KDE and a few others let a program hold notifications back. Asked without waiting:
    // the notification service can take a long while to start, at login above all.
    QDBusMessage ask = QDBusMessage::createMethodCall(
        QStringLiteral("org.freedesktop.Notifications"), QStringLiteral("/org/freedesktop/Notifications"),
        QStringLiteral("org.freedesktop.DBus.Properties"), QStringLiteral("Get"));
    ask << QStringLiteral("org.freedesktop.Notifications") << QStringLiteral("Inhibited");
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(ask), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
        watcher->deleteLater();
        m_canQuiet = !watcher->isError();
        emit changed();
    });
    for (const char *tool : {"spectacle", "grim"}) {
        if (m_shooter.isEmpty() && !QStandardPaths::findExecutable(QLatin1String(tool)).isEmpty()) {
            m_shooter = QLatin1String(tool);
        }
    }
}

void Actions::toggleAwake() {
    if (m_awake) {
        screenSaver().call(QStringLiteral("UnInhibit"), m_awake);
        m_awake = 0;
    } else {
        const QDBusReply<uint> reply = screenSaver().call(QStringLiteral("Inhibit"), "Underdeck", "Keep awake");
        m_awake = reply.isValid() ? reply.value() : 0;
    }
    emit changed();
}

void Actions::toggleQuiet() {
    if (m_quiet) {
        notifications().call(QStringLiteral("UnInhibit"), m_quiet);
        m_quiet = 0;
    } else {
        const QDBusReply<uint> reply = notifications().call(
            QStringLiteral("Inhibit"), "underdeck", "Do not disturb, from the dashboard", QVariantMap());
        m_quiet = reply.isValid() ? reply.value() : 0;
    }
    emit changed();
}

void Actions::lock() {
    const QDBusMessage reply = screenSaver().call(QStringLiteral("Lock"));
    if (reply.type() == QDBusMessage::ErrorMessage) {
        QProcess::startDetached(QStringLiteral("loginctl"), {"lock-session"});
    }
}

void Actions::suspend() {
    askSystem(QStringLiteral("Suspend"));
}

void Actions::restart() {
    if (!askKde(QStringLiteral("logoutAndReboot"))) {
        askSystem(QStringLiteral("Reboot"));
    }
}

void Actions::shutDown() {
    if (!askKde(QStringLiteral("logoutAndShutdown"))) {
        askSystem(QStringLiteral("PowerOff"));
    }
}

void Actions::logOut() {
    if (!askKde(QStringLiteral("logout"))) {
        QProcess::startDetached(QStringLiteral("loginctl"),
                                {"terminate-session", qEnvironmentVariable("XDG_SESSION_ID")});
    }
}

void Actions::screenshot() {
    if (m_shooter == QLatin1String("spectacle")) {
        QProcess::startDetached(m_shooter, {"-b", "-f"});
    } else if (m_shooter == QLatin1String("grim")) {
        const QString file = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation)
            + QDateTime::currentDateTime().toString(QStringLiteral("'/Screenshot-'yyyyMMdd-HHmmss'.png'"));
        QProcess::startDetached(m_shooter, {file});
    }
}
