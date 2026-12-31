#pragma once

#include <QDBusConnection>
#include <functional>

// Asks Feral's GameMode how many programs have it switched on; 0 when it is not there.
void askGameMode(const QDBusConnection &bus, QObject *context, std::function<void(int)> then);
