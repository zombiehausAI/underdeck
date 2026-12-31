#include "games/steam.h"

#include <QDir>
#include <QDirIterator>
#include <QRegularExpression>

namespace {
QString readText(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.read(1024 * 1024)) : QString();
}

// Cover art moved between Steam versions and sits in hashed folders, so search by name.
QString findArt(const QString &folder) {
    for (const char *name : {"library_600x900.jpg", "library_capsule.jpg", "library_header.jpg", "header.jpg"}) {
        QDirIterator found(folder, {QLatin1String(name)}, QDir::Files, QDirIterator::Subdirectories);
        if (found.hasNext()) {
            return found.next();
        }
    }
    return {};
}
}

QString vdfValue(const QString &text, const QString &key) {
    const QRegularExpression line("\"" + QRegularExpression::escape(key) + "\"\\s+\"([^\"]*)\"",
                                  QRegularExpression::CaseInsensitiveOption);
    return line.match(text).captured(1);
}

QStringList steamLibraries(const QString &steam) {
    QStringList libraries{steam};
    static const QRegularExpression path(QStringLiteral("\"path\"\\s+\"([^\"]*)\""));
    auto found = path.globalMatch(readText(steam + "/steamapps/libraryfolders.vdf"));
    while (found.hasNext()) {
        libraries << found.next().captured(1);
    }
    libraries.removeDuplicates();
    return libraries;
}

QList<SteamGame> installedGames(const QString &steam) {
    const QStringList libraries = steamLibraries(steam);
    QList<SteamGame> games;
    static const QRegularExpression tool(QStringLiteral("^(Proton|Steam Linux Runtime|Steamworks)"));
    for (const QString &library : libraries) {
        const QDir apps(library + "/steamapps");
        for (const QString &file : apps.entryList({"appmanifest_*.acf"}, QDir::Files)) {
            const QString text = readText(apps.filePath(file));
            SteamGame game{vdfValue(text, "appid"), vdfValue(text, "name"), {},
                           vdfValue(text, "LastPlayed").toLongLong()};
            if (game.id.isEmpty() || game.name.isEmpty() || tool.match(game.name).hasMatch()) {
                continue;
            }
            game.art = findArt(steam + "/appcache/librarycache/" + game.id);
            games << game;
        }
    }
    std::sort(games.begin(), games.end(), [](const SteamGame &a, const SteamGame &b) {
        return a.lastPlayed != b.lastPlayed ? a.lastPlayed > b.lastPlayed : a.name < b.name;
    });
    return games;
}

QString runningId(const QString &proc) {
    static const QRegularExpression launch(QStringLiteral("^\\d+$"));
    for (const QString &pid : QDir(proc).entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        if (!launch.match(pid).hasMatch()) {
            continue;
        }
        QFile file(proc + "/" + pid + "/cmdline");
        if (!file.open(QIODevice::ReadOnly)) {
            continue;
        }
        // Steam wraps every game as: reaper SteamLaunch AppId=123 -- ...
        const QList<QByteArray> words = file.read(4096).split('\0');
        const int at = words.indexOf("SteamLaunch");
        if (at >= 0 && words.value(at + 1).startsWith("AppId=")) {
            return QString::fromLatin1(words.at(at + 1).mid(6));
        }
    }
    return {};
}
