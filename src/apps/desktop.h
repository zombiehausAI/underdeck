#pragma once

#include <QList>
#include <QString>
#include <QStringList>

// Reads the desktop's application entries, as every Linux desktop publishes them.
struct AppEntry {
    QString id, name, icon, directory;
    QStringList command; // program first, then its arguments
    bool game = false;   // filed under games, and not one of Steam's, which are listed apart
};

// Whether it belongs with the games: its own category, unless the user said otherwise.
bool countsAsGame(const AppEntry &app, const QStringList &added, const QStringList &removed);
// An Exec line split into program and arguments, with the field codes filled in or removed.
QStringList execCommand(const QString &exec, const QString &name, const QString &icon);

// Applications found under the given data directories, by name. An entry in an earlier
// directory replaces one with the same id in a later directory, also when it hides it.
QList<AppEntry> installedApps(const QStringList &dataDirectories, const QString &desktop, const QString &locale);
