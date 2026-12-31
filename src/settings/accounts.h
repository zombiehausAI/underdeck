#pragma once

#include <QString>

// Keys and tokens for other services, kept apart from the settings in a file only the user
// can read. They are never part of a saved look.
namespace Accounts {
QString read(const QString &key);
void write(const QString &key, const QString &value); // empty forgets it
}
