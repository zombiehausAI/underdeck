#include "power/batteries.h"

#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>

namespace {
const QString kService = QStringLiteral("org.freedesktop.UPower");
const QString kPath = QStringLiteral("/org/freedesktop/UPower");

// What a device reports when it only knows roughly how full it is.
QString rough(uint level) {
    switch (level) {
    case 3: return QStringLiteral("Low");
    case 4: return QStringLiteral("Empty soon");
    case 6: return QStringLiteral("Fine");
    case 7: return QStringLiteral("High");
    case 8: return QStringLiteral("Full");
    default: return {};
    }
}

QVariantMap device(const QVariantMap &p) {
    // The computer's own battery and its chargers supply power; these do not.
    if (p.value("PowerSupply").toBool() || !p.value("IsPresent", true).toBool()) {
        return {};
    }
    const QString coarse = rough(p.value("BatteryLevel").toUInt());
    const double level = p.value("Percentage").toDouble();
    const uint state = p.value("State").toUInt();
    if (coarse.isEmpty() && state == 0 && level <= 0) {
        return {}; // nothing is known about it
    }
    const bool charging = state == 1 || state == 5;
    const QString model = p.value("Model").toString().trimmed();
    return {{"name", model.isEmpty() ? QStringLiteral("Device") : model},
            {"level", qRound(level)},
            {"rough", coarse},
            {"charging", charging},
            {"low", !charging && (coarse.isEmpty() ? level <= 15 : p.value("BatteryLevel").toUInt() <= 4)}};
}
}

Batteries::Batteries(QDBusConnection bus, QObject *parent) : QObject(parent), m_bus(std::move(bus)) {
    // Charge moves slowly; plugging in and unplugging are announced.
    m_timer.setInterval(30000);
    connect(&m_timer, &QTimer::timeout, this, &Batteries::refresh);
    m_timer.start();
    for (const char *signal : {"DeviceAdded", "DeviceRemoved"}) {
        m_bus.connect(kService, kPath, kService, QLatin1String(signal), this, SLOT(refresh()));
    }
    refresh();
}

void Batteries::refresh() {
    if (m_waiting) {
        return;
    }
    const auto call = QDBusMessage::createMethodCall(kService, kPath, kService, QStringLiteral("EnumerateDevices"));
    m_waiting = 1;
    auto *watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(call), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
        const QDBusPendingReply<QList<QDBusObjectPath>> reply = *watcher;
        watcher->deleteLater();
        read(reply.isError() ? QList<QDBusObjectPath>() : reply.value());
    });
}

void Batteries::read(const QList<QDBusObjectPath> &paths) {
    m_found.clear();
    m_waiting = paths.size();
    if (!m_waiting) {
        publish();
    }
    for (const QDBusObjectPath &path : paths) {
        auto call = QDBusMessage::createMethodCall(kService, path.path(),
            QStringLiteral("org.freedesktop.DBus.Properties"), QStringLiteral("GetAll"));
        call << QStringLiteral("org.freedesktop.UPower.Device");
        auto *watcher = new QDBusPendingCallWatcher(m_bus.asyncCall(call), this);
        connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher, name = path.path()] {
            const QDBusPendingReply<QVariantMap> reply = *watcher;
            watcher->deleteLater();
            const QVariantMap one = reply.isError() ? QVariantMap() : device(reply.value());
            if (!one.isEmpty()) {
                m_found.insert(name, one);
            }
            if (--m_waiting == 0) {
                publish();
            }
        });
    }
}

void Batteries::publish() {
    QVariantList devices;
    for (const QVariantMap &one : std::as_const(m_found)) {
        devices << one;
    }
    if (devices != m_devices) {
        m_devices = devices;
        emit changed();
    }
}
