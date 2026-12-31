#include "app/updater.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QNetworkReply>
#include <QProcess>
#include <QSettings>

namespace {
const QString kLatest = QStringLiteral("https://api.github.com/repos/zombiehausAI/underdeck/releases/latest");
constexpr qint64 kMaxDownload = 400LL * 1024 * 1024;

QSettings settings() {
    return QSettings(QStringLiteral("underdeck"), QStringLiteral("underdeck"));
}

// The package's version file and installer sit one level above the program.
QString packageRoot() {
    return QDir::cleanPath(QCoreApplication::applicationDirPath() + "/..");
}
}

Updater::Updater(QObject *parent) : QObject(parent) {
    m_daily.setInterval(24 * 60 * 60 * 1000);
    connect(&m_daily, &QTimer::timeout, this, &Updater::check);
}

QString Updater::current() const {
    return QStringLiteral(UNDERDECK_VERSION);
}

bool Updater::automatic() const {
    return settings().value("update/check", true).toBool();
}

void Updater::setAutomatic(bool on) {
    settings().setValue("update/check", on);
    on ? start() : m_daily.stop();
    emit changed();
}

bool Updater::canInstall() const {
    return QFile::exists(packageRoot() + "/VERSION") && QFile::exists(packageRoot() + "/underdeck.sh");
}

void Updater::start() {
    if (automatic()) {
        m_daily.start();
        check();
    }
}

void Updater::later() {
    m_later = true;
    emit changed();
}

void Updater::say(const QString &status, bool busy) {
    m_status = status;
    m_busy = busy;
    emit changed();
}

void Updater::check() {
    if (m_busy) {
        return;
    }
    QNetworkRequest request{QUrl(kLatest)};
    request.setRawHeader("Accept", "application/vnd.github+json");
    request.setHeader(QNetworkRequest::UserAgentHeader, "underdeck");
    request.setTransferTimeout(15000);
    say(QStringLiteral("Checking…"), false);
    QNetworkReply *reply = m_network.get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        const int code = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (reply->error() != QNetworkReply::NoError && code != 404) {
            say(QStringLiteral("Could not reach GitHub."), false); // the daily timer tries again
            return;
        }
        m_release = newerRelease(reply->read(1024 * 1024), current());
        m_later = false;
        say(m_release ? "Version " + m_release->version + " is available." : QStringLiteral("Up to date."), false);
    });
}

void Updater::download(const QUrl &url, const QString &name, std::function<void()> then) {
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, "underdeck");
    request.setTransferTimeout(60000);
    QNetworkReply *reply = m_network.get(request);
    auto *file = new QFile(m_work->filePath(name), reply);
    if (!file->open(QIODevice::WriteOnly)) {
        reply->abort();
    }
    connect(reply, &QNetworkReply::readyRead, this, [reply, file] {
        if (file->write(reply->readAll()) < 0 || file->size() > kMaxDownload) {
            reply->abort();
        }
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply, file, then = std::move(then)] {
        reply->deleteLater();
        const bool ok = reply->error() == QNetworkReply::NoError && file->isOpen();
        file->close();
        ok ? then() : say(QStringLiteral("The download failed."), false);
    });
}

void Updater::install() {
    if (m_busy || !m_release || !canInstall()) {
        return;
    }
    m_work = std::make_unique<QTemporaryDir>();
    const QString package = "underdeck-" + m_release->version + "-x86_64.tar.gz";
    say(QStringLiteral("Downloading…"), true);
    download(m_release->sums, "SHA256SUMS", [this, package] {
        download(m_release->package, package, [this] { unpack(); });
    });
}

void Updater::unpack() {
    const QString package = m_work->filePath("underdeck-" + m_release->version + "-x86_64.tar.gz");
    QFile sums(m_work->filePath("SHA256SUMS"));
    if (!sums.open(QIODevice::ReadOnly) || !listedIn(sums.readAll(), package)) {
        say(QStringLiteral("The download is damaged. Nothing was installed."), false);
        return;
    }
    say(QStringLiteral("Installing…"), true);
    auto *tar = new QProcess(this);
    connect(tar, &QProcess::finished, this, [this, tar](int code) {
        tar->deleteLater();
        if (code != 0) {
            say(QStringLiteral("The package could not be unpacked."), false);
            return;
        }
        // The installer checks that the new version starts before switching to it.
        auto *installer = new QProcess(this);
        installer->setProcessChannelMode(QProcess::ForwardedChannels);
        connect(installer, &QProcess::finished, this, [this, installer](int result) {
            installer->deleteLater();
            if (result == 0) {
                // bin/underdeck under the prefix always points at the current version.
                emit installed(QDir::cleanPath(packageRoot() + "/../current/bin/underdeck"));
            } else {
                say(QStringLiteral("The new version did not start; this one is kept."), false);
            }
        });
        installer->start(m_work->filePath("underdeck/underdeck.sh"), {"install"});
    });
    tar->start("tar", {"-xzf", package, "-C", m_work->path()});
}
