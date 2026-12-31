#include "app/release.h"

#include <QCryptographicHash>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QVersionNumber>

std::optional<Release> newerRelease(const QByteArray &json, const QString &running) {
    const QJsonObject release = QJsonDocument::fromJson(json).object();
    static const QRegularExpression tag(QStringLiteral("^v(\\d+\\.\\d+\\.\\d+)$"));
    const QString version = tag.match(release.value("tag_name").toString()).captured(1);
    if (version.isEmpty() || release.value("draft").toBool() || release.value("prerelease").toBool()
        || QVersionNumber::fromString(version) <= QVersionNumber::fromString(running)) {
        return std::nullopt;
    }
    Release result{version, release.value("body").toString().left(4000), {}, {}};
    for (const QJsonValue &value : release.value("assets").toArray()) {
        const QString name = value.toObject().value("name").toString();
        const QUrl url(value.toObject().value("browser_download_url").toString());
        if (url.scheme() != QLatin1String("https") || url.host() != QLatin1String("github.com")) {
            continue;
        }
        if (name == "underdeck-" + version + "-x86_64.tar.gz") {
            result.package = url;
        } else if (name == QLatin1String("SHA256SUMS")) {
            result.sums = url;
        }
    }
    if (result.package.isEmpty() || result.sums.isEmpty()) {
        return std::nullopt;
    }
    return result;
}

bool listedIn(const QByteArray &sums, const QString &file) {
    QFile data(file);
    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (!data.open(QIODevice::ReadOnly) || !hash.addData(&data)) {
        return false;
    }
    const QByteArray line = hash.result().toHex() + "  " + QFileInfo(file).fileName().toUtf8();
    return sums.split('\n').contains(line);
}
