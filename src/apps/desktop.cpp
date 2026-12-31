#include "apps/desktop.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QSet>
#include <QStandardPaths>
#include <algorithm>
#include <optional>

namespace {
// The keys of the [Desktop Entry] group, with the format's escapes undone.
QHash<QString, QString> entryKeys(const QString &path) {
    QHash<QString, QString> keys;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly) || file.size() > 512 * 1024) {
        return keys;
    }
    bool inside = false;
    for (const QString &line : QString::fromUtf8(file.readAll()).split(u'\n')) {
        if (line.startsWith(u'[')) {
            inside = line.trimmed() == u"[Desktop Entry]";
            continue;
        }
        const qsizetype equals = line.indexOf(u'=');
        if (!inside || equals < 1 || line.startsWith(u'#')) {
            continue;
        }
        const QString raw = line.mid(equals + 1).trimmed();
        QString value;
        for (qsizetype i = 0; i < raw.size(); ++i) {
            if (raw[i] != u'\\' || i + 1 == raw.size()) {
                value += raw[i];
                continue;
            }
            const QChar next = raw[++i];
            value += next == u's' ? u' ' : next == u'n' ? u'\n' : next == u't' ? u'\t' : next;
        }
        keys.insert(line.left(equals).trimmed(), value);
    }
    return keys;
}

bool listed(const QString &list, const QString &desktop) {
    const QStringList wanted = list.split(u';', Qt::SkipEmptyParts);
    const QStringList current = desktop.split(u':', Qt::SkipEmptyParts);
    return std::any_of(current.begin(), current.end(), [&](const QString &name) { return wanted.contains(name); });
}

std::optional<AppEntry> readEntry(const QString &path, const QString &desktop, const QString &locale) {
    const QHash<QString, QString> keys = entryKeys(path);
    const auto yes = [&](const char *key) { return keys.value(QLatin1String(key)) == u"true"; };
    // Terminal programs need a terminal, which is not something to start by touch.
    if (keys.value("Type") != u"Application" || yes("NoDisplay") || yes("Hidden") || yes("Terminal")
        || (keys.contains("OnlyShowIn") && !listed(keys.value("OnlyShowIn"), desktop))
        || listed(keys.value("NotShowIn"), desktop)) {
        return std::nullopt;
    }
    const QString needed = keys.value("TryExec");
    if (!needed.isEmpty() && QStandardPaths::findExecutable(needed).isEmpty()) {
        return std::nullopt;
    }
    QString name = keys.value("Name[" + locale + "]", keys.value("Name[" + locale.section(u'_', 0, 0) + "]"));
    if (name.isEmpty()) {
        name = keys.value("Name");
    }
    const QString icon = keys.value("Icon");
    const QStringList command = execCommand(keys.value("Exec"), name, icon);
    if (name.isEmpty() || command.isEmpty()) {
        return std::nullopt;
    }
    // Steam itself and the shortcuts it makes would only repeat what the Steam library shows.
    const bool steam = command.join(u' ').contains(QLatin1String("steam://"))
        || QFileInfo(command.first()).fileName() == QLatin1String("steam")
        || command.contains(QLatin1String("com.valvesoftware.Steam"));
    const bool game = !steam && keys.value("Categories").split(u';').contains(QLatin1String("Game"));
    return AppEntry{{}, name, icon, keys.value("Path"), command, game};
}
}

QStringList execCommand(const QString &exec, const QString &name, const QString &icon) {
    QStringList words;
    QString word;
    bool quoted = false, started = false;
    for (qsizetype i = 0; i < exec.size(); ++i) {
        const QChar c = exec[i];
        if (c == u'"') {
            quoted = !quoted;
            started = true;
        } else if (quoted && c == u'\\' && i + 1 < exec.size()) {
            word += exec[++i];
        } else if (!quoted && c == u' ') {
            if (started) {
                words << word;
            }
            word.clear();
            started = false;
        } else if (c == u'%' && i + 1 < exec.size()) {
            const QChar code = exec[++i];
            if (code == u'%') {
                word += u'%';
                started = true;
            } else if (code == u'c') {
                word += name;
                started = true;
            } else if (code == u'i' && !icon.isEmpty()) {
                words << QStringLiteral("--icon") << icon;
            }
            // %f, %u and the like stand for files to open, and there are none.
        } else {
            word += c;
            started = true;
        }
    }
    if (started) {
        words << word;
    }
    return quoted ? QStringList() : words;
}

bool countsAsGame(const AppEntry &app, const QStringList &added, const QStringList &removed) {
    return added.contains(app.id) || (app.game && !removed.contains(app.id));
}

QList<AppEntry> installedApps(const QStringList &dataDirectories, const QString &desktop, const QString &locale) {
    QList<AppEntry> apps;
    QSet<QString> seen;
    for (const QString &data : dataDirectories) {
        const QDir root(data + "/applications");
        QDirIterator files(root.path(), {"*.desktop"}, QDir::Files, QDirIterator::Subdirectories);
        while (files.hasNext()) {
            const QString path = files.next();
            const QString id = root.relativeFilePath(path).replace(u'/', u'-');
            if (seen.contains(id)) {
                continue;
            }
            seen.insert(id);
            if (auto entry = readEntry(path, desktop, locale)) {
                entry->id = id;
                apps << *entry;
            }
        }
    }
    std::sort(apps.begin(), apps.end(), [](const AppEntry &a, const AppEntry &b) {
        return a.name.localeAwareCompare(b.name) < 0;
    });
    return apps;
}
