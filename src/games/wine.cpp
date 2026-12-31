#include "games/wine.h"

#include "games/programs.h"

#include <QFile>
#include <QRegularExpression>

namespace {
constexpr qint64 kLeastKilobytes = 200 * 1024;

// Big Windows programs that are not the game.
bool isHelper(const QString &name) {
    static const QRegularExpression part(QStringLiteral(
        "launcher|helper|crash|setup|install|unins|updat|redist|webview|cefhost|cefprocess|cefsharp|xalia"));
    static const QStringList whole{"agent.exe",     "battle.net.exe",     "eadesktop.exe", "galaxyclient.exe",
                                   "steam.exe",     "ubisoftconnect.exe", "upc.exe"};
    return part.match(name).hasMatch() || whole.contains(name);
}

qint64 kilobytes(const QString &folder) {
    QFile file(folder + "/status");
    if (!file.open(QIODevice::ReadOnly)) {
        return 0;
    }
    for (const QByteArray &line : file.readAll().split('\n')) {
        if (line.startsWith("VmRSS:")) {
            return line.mid(6).simplified().split(' ').first().toLongLong();
        }
    }
    return 0;
}

// Direct3D, translated or not, or Vulkan.
bool draws(const QString &folder) {
    QFile file(folder + "/maps");
    if (!file.open(QIODevice::ReadOnly)) {
        return false;
    }
    static const QRegularExpression library(QStringLiteral("/(d3d8|d3d9|d3d10core|d3d11|d3d12|d3d12core|winevulkan)\\.(dll|so)"),
                                            QRegularExpression::CaseInsensitiveOption);
    return library.match(QString::fromUtf8(file.readAll())).hasMatch();
}

QString letters(const QString &name) {
    QString out = name.toLower();
    static const QRegularExpression other(QStringLiteral("[^a-z0-9]"));
    return out.remove(other);
}

// "FooGame-Win64-Shipping.exe" is FooGame, or what the menu calls it.
QString title(QString name, const QStringList &known) {
    name.chop(4);
    static const QRegularExpression build(QStringLiteral("([-_. ](win64|win32|wingdk|shipping|x64|x86|dx11|dx12))+$"),
                                          QRegularExpression::CaseInsensitiveOption);
    name.remove(build);
    for (const QString &game : known) {
        if (letters(game) == letters(name)) {
            return game;
        }
    }
    return name;
}
}

QString wineGame(const QStringList &known, const QString &proc) {
    QString found;
    qint64 most = kLeastKilobytes;
    for (const QString &folder : processFolders(proc)) {
        const QString path = QString::fromUtf8(programPath(folder));
        const QString name = path.mid(path.lastIndexOf('/') + 1);
        if (!name.endsWith(".exe", Qt::CaseInsensitive) || path.startsWith("c:/windows/", Qt::CaseInsensitive)
            || isHelper(name.toLower())) {
            continue;
        }
        const qint64 size = kilobytes(folder);
        if (size >= most && draws(folder)) {
            most = size;
            found = name;
        }
    }
    return found.isEmpty() ? QString() : title(found, known);
}
