#include "games/gamemode.h"

#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusVariant>

void askGameMode(const QDBusConnection &bus, QObject *context, std::function<void(int)> then) {
    auto call = QDBusMessage::createMethodCall(QStringLiteral("com.feralinteractive.GameMode"),
        QStringLiteral("/com/feralinteractive/GameMode"), QStringLiteral("org.freedesktop.DBus.Properties"),
        QStringLiteral("Get"));
    call << QStringLiteral("com.feralinteractive.GameMode") << QStringLiteral("ClientCount");
    call.setAutoStartService(false); // looking must not start it
    auto *watcher = new QDBusPendingCallWatcher(bus.asyncCall(call), context);
    QObject::connect(watcher, &QDBusPendingCallWatcher::finished, context, [watcher, then = std::move(then)] {
        const QDBusPendingReply<QDBusVariant> reply = *watcher;
        watcher->deleteLater();
        then(reply.isError() ? 0 : reply.value().variant().toInt());
    });
}
