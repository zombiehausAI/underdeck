#pragma once

#include <QList>
#include <QString>

// Reads the local Steam library. Nothing here touches the network.
struct SteamGame {
    QString id, name, art; // art is a local file, or empty
    qint64 lastPlayed = 0; // seconds since 1970, 0 when never
};

// The value of a "key" "value" line in Steam's text format.
QString vdfValue(const QString &text, const QString &key);
// Installed games under a Steam directory, most recently played first, without Steam's tools.
QList<SteamGame> installedGames(const QString &steam);
// The app id from the command line Steam starts a game with, or empty.
QString runningId(const QString &proc = QStringLiteral("/proc"));
