#include "plugins/package.h"

#include <QVersionNumber>
#include <QDir>
#include <QDirIterator>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>

namespace {
QByteArray contents(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.read(1024 * 1024) : QByteArray();
}

bool hasManifest(const QString &directory) {
    return QJsonDocument::fromJson(contents(directory + "/manifest.json")).object().value("api").toInt() == 1;
}
}

QString repository(const QString &text) {
    static const QRegularExpression pattern(QStringLiteral(
        "^(?:(?:https://)?(?:www\\.)?github\\.com/)?"
        "([A-Za-z0-9][A-Za-z0-9-]{0,38}/[A-Za-z0-9_][A-Za-z0-9._-]{0,99}?)(?:\\.git)?(?:/releases(?:/.*)?|/)?$"));
    return pattern.match(text.trimmed()).captured(1);
}

std::optional<Offer> offerIn(const QByteArray &json, const QString &repo) {
    const QJsonObject release = QJsonDocument::fromJson(json).object();
    Offer offer{repo, release.value("tag_name").toString().left(40), {}, {}, {}};
    const QString prefix = "/" + repo + "/releases/download/";
    static const QRegularExpression name(QStringLiteral("^[A-Za-z0-9._+-]{1,100}\\.(tar\\.gz|tgz|zip)$"));
    for (const QJsonValue &value : release.value("assets").toArray()) {
        const QString file = value.toObject().value("name").toString();
        const QUrl url(value.toObject().value("browser_download_url").toString());
        if (url.scheme() != QLatin1String("https") || url.host() != QLatin1String("github.com")
            || !url.path().startsWith(prefix, Qt::CaseInsensitive)) {
            continue;
        }
        if (file == QLatin1String("SHA256SUMS")) {
            offer.sums = url;
        } else if (offer.package.isEmpty() && name.match(file).hasMatch()) {
            offer.file = file;
            offer.package = url;
        }
    }
    if (offer.package.isEmpty() || offer.version.isEmpty()) {
        return std::nullopt;
    }
    return offer;
}

Unpacked pluginIn(const QString &unpacked, const QString &repo) {
    QDirIterator every(unpacked, QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot,
                       QDirIterator::Subdirectories);
    while (every.hasNext()) {
        every.next();
        if (every.fileInfo().isSymLink()) {
            return {};
        }
    }
    Unpacked found;
    if (hasManifest(unpacked)) {
        // Nothing names the folder here but the repository.
        static const QRegularExpression extra(QStringLiteral("^underdeck[-_]|[-_]plugin$"));
        found = {unpacked, repo.section('/', 1).toLower().remove(extra)};
    } else {
        for (const QString &folder : QDir(unpacked).entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
            if (hasManifest(unpacked + "/" + folder)) {
                if (!found.id.isEmpty()) {
                    return {}; // more than one; which to install is not ours to guess
                }
                found = {unpacked + "/" + folder, folder};
            }
        }
    }
    static const QRegularExpression safe(QStringLiteral("^[a-z][a-z0-9_-]{0,40}$"));
    return safe.match(found.id).hasMatch() ? found : Unpacked();
}

bool place(const Unpacked &plugin, const QString &plugins, const QString &spare) {
    const QString target = plugins + "/" + plugin.id, old = spare + "/old";
    // A download must not bring its own Python: Underdeck would run it.
    QDir(plugin.directory + "/.venv").removeRecursively();
    const bool there = QFileInfo::exists(target);
    if (there && !QDir().rename(target, old)) {
        return false;
    }
    if (!QDir().rename(plugin.directory, target)) {
        if (there) {
            QDir().rename(old, target);
        }
        return false;
    }
    if (there && QDir().rename(old + "/.venv", target + "/.venv")
        && contents(old + "/requirements.txt") != contents(target + "/requirements.txt")) {
        QFile::remove(target + "/.venv/.ready"); // it asks for other packages now
    }
    return true;
}

bool newerVersion(const QString &offered, const QString &have) {
    const auto number = [](const QString &version) {
        return QVersionNumber::fromString(version.startsWith('v') ? version.mid(1) : version);
    };
    const QVersionNumber there = number(offered), here = number(have);
    if (there.isNull() || here.isNull()) {
        return !offered.isEmpty() && offered != have;
    }
    return there > here;
}
