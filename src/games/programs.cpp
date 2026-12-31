#include "games/programs.h"

#include <QDir>
#include <QFile>

QStringList processFolders(const QString &proc) {
    QStringList folders;
    for (const QString &pid : QDir(proc).entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        if (!pid.isEmpty() && pid.at(0).isDigit()) {
            folders << proc + "/" + pid;
        }
    }
    return folders;
}

QByteArray programPath(const QString &folder) {
    QFile file(folder + "/cmdline");
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    // Only the program itself: a launcher that is handed the game's path is not the game.
    QByteArray first = file.read(4096).split('\0').first();
    return first.replace('\\', '/');
}

QSet<QString> runningPrograms(const QString &proc) {
    QSet<QString> programs;
    for (const QString &folder : processFolders(proc)) {
        const QByteArray path = programPath(folder);
        const QByteArray name = path.mid(path.lastIndexOf('/') + 1);
        if (!name.isEmpty()) {
            programs.insert(QString::fromUtf8(name).toLower());
        }
    }
    return programs;
}
