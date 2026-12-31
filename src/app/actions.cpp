#include "app/actions.h"

#include <QDBusConnection>
#include <QDBusInterface>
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
}

Actions::Actions(QObject *parent) : QObject(parent) {
    // KDE and a few others let a program hold notifications back.
    m_canQuiet = notifications().property("Inhibited").isValid();
    for (const char *tool : {"spectacle", "grim"}) {
        if (m_shooter.isEmpty() && !QStandardPaths::findExecutable(QLatin1String(tool)).isEmpty()) {
            m_shooter = QLatin1String(tool);
        }
    }
}

void Actions::announceTimer() {
    notifications().asyncCall(QStringLiteral("Notify"), "Underdeck", 0u, "alarm-symbolic", "Time is up",
                              "The timer on the dashboard has finished.", QStringList(), QVariantMap(), 10000);
    // Silent where libcanberra is not installed.
    QProcess::startDetached(QStringLiteral("canberra-gtk-play"), {"-i", "complete"});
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

void Actions::screenshot() {
    if (m_shooter == QLatin1String("spectacle")) {
        QProcess::startDetached(m_shooter, {"-b", "-f"});
    } else if (m_shooter == QLatin1String("grim")) {
        const QString file = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation)
            + QDateTime::currentDateTime().toString(QStringLiteral("'/Screenshot-'yyyyMMdd-HHmmss'.png'"));
        QProcess::startDetached(m_shooter, {file});
    }
}
