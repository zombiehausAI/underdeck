#include "app/touch.h"

#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusReply>

namespace {
const QString kService = QStringLiteral("org.kde.KWin");
const QString kProperties = QStringLiteral("org.freedesktop.DBus.Properties");
const QString kDevice = QStringLiteral("org.kde.KWin.InputDevice");

QVariant property(const QString &path, const QString &interface, const QString &name) {
    QDBusInterface properties(kService, path, kProperties, QDBusConnection::sessionBus());
    properties.setTimeout(1000);
    const QDBusReply<QDBusVariant> reply = properties.call("Get", interface, name);
    return reply.isValid() ? reply.value().variant() : QVariant();
}

// The object paths of the Edge's controller, USB 27c0:0859. It is listed twice with the same
// ids, as a pointer and as the touchscreen.
QStringList devices(bool touchOnly) {
    QStringList result;
    const QStringList names = property("/org/kde/KWin/InputDevice", "org.kde.KWin.InputDeviceManager",
                                       "devicesSysNames").toStringList();
    for (const QString &name : names) {
        const QString path = "/org/kde/KWin/InputDevice/" + name;
        if (property(path, kDevice, "vendor").toUInt() == 0x27c0
            && property(path, kDevice, "product").toUInt() == 0x0859
            && (!touchOnly || property(path, kDevice, "touch").toBool())) {
            result << path;
        }
    }
    return result;
}
}

std::optional<QString> touch::assignedTo() {
    const QString path = devices(true).value(0);
    return path.isEmpty() ? std::nullopt : std::optional(property(path, kDevice, "outputName").toString());
}

bool touch::assign(const QString &connector) {
    // Only the touchscreen belongs to a screen. Clearing also clears the pointer, which an
    // earlier version assigned by mistake.
    const QStringList paths = devices(!connector.isEmpty());
    bool ok = !paths.isEmpty();
    for (const QString &path : paths) {
        QDBusInterface properties(kService, path, kProperties, QDBusConnection::sessionBus());
        const QDBusReply<void> reply = properties.call("Set", kDevice, "outputName",
                                                       QVariant::fromValue(QDBusVariant(connector)));
        ok = ok && reply.isValid();
    }
    return ok;
}
