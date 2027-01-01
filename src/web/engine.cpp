#include "web/engine.h"

#include "app/release.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLibrary>
#include <QNetworkReply>
#include <QProcess>
#include <QSettings>
#include <QStandardPaths>
#include <cstdlib>

namespace {
const QString kReleases = QStringLiteral("https://github.com/zombiehausAI/underdeck/releases/download/v");
constexpr qint64 kMaxDownload = 400LL * 1024 * 1024;

QSettings settings() {
    return QSettings(QStringLiteral("underdeck"), QStringLiteral("underdeck"));
}

// What load() found, for the object made later.
QString loaded;

// There while a start with the engine has not yet proved itself.
QString marker() {
    return WebEngine::folder() + ".starting";
}

bool fits(const QString &folder) {
    QFile qt(folder + "/QT");
    return qt.open(QIODevice::ReadOnly) && qt.readAll().trimmed() == qVersion();
}

bool initialize(const QString &library) {
    // Looked up rather than linked, so that the program starts without it.
    QLibrary quick(library);
    quick.setLoadHints(QLibrary::ExportExternalSymbolsHint);
    const auto start = reinterpret_cast<void (*)()>(quick.resolve("_ZN16QtWebEngineQuick10initializeEv"));
    if (start) {
        start();
    }
    return start != nullptr;
}
}

QString WebEngine::folder() {
    const QString chosen = qEnvironmentVariable("UNDERDECK_WEB_DIR");
    return chosen.isEmpty()
        ? QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/underdeck/web-engine"
        : chosen;
}

QString WebEngine::imports() {
    return QFile::exists(folder() + "/QT") ? folder() + "/qml" : QString();
}

QString WebEngine::archiveName() {
    return QStringLiteral("webengine-qt%1-x86_64.tar.gz").arg(QLatin1String(qVersion()));
}

void WebEngine::load(bool packaged) {
    const QString from = folder();
    const bool added = QFile::exists(from + "/QT");
    if (!added && packaged) {
        loaded = QStringLiteral("missing"); // never the system's: it belongs to another Qt
        return;
    }
    if (added && !fits(from)) {
        loaded = QStringLiteral("outdated");
        return;
    }
    if (QFile::exists(marker())) {
        loaded = QStringLiteral("crashed");
        return;
    }
    QDir().mkpath(QFileInfo(marker()).path());
    QFile mark(marker());
    if (mark.open(QIODevice::WriteOnly)) {
        mark.close();
    }
    if (added) {
        // Its helper program is started apart, and needs the Qt this program carries.
        const QString program = QFileInfo(QStringLiteral("/proc/self/exe")).canonicalPath();
        qputenv("UNDERDECK_LIB", QFile::encodeName(QDir::cleanPath(program + "/../lib")));
        qputenv("QTWEBENGINEPROCESS_PATH", QFile::encodeName(from + "/libexec/run.sh"));
        qputenv("QTWEBENGINE_RESOURCES_PATH", QFile::encodeName(from + "/resources"));
        qputenv("QTWEBENGINE_LOCALES_PATH", QFile::encodeName(from + "/locales"));
    }
    // Any ordinary way out clears the mark, a self-check's too; only a crash leaves it.
    std::atexit([] { QFile::remove(marker()); });
    const bool started = initialize(added ? from + "/lib/libQt6WebEngineQuick.so.6"
                                          : QStringLiteral("libQt6WebEngineQuick.so.6"));
    if (started) {
        loaded = QStringLiteral("ready");
    } else {
        QFile::remove(marker());
        loaded = packaged || added ? QStringLiteral("missing") : QStringLiteral("unavailable");
    }
}

WebEngine::WebEngine(const QString &version, QObject *parent)
    : QObject(parent), m_version(version), m_state(loaded.isEmpty() ? QStringLiteral("unavailable") : loaded) {
    m_settled.setSingleShot(true);
    m_settled.setInterval(15000);
    connect(&m_settled, &QTimer::timeout, this, [] { QFile::remove(marker()); });
    if (m_state == QLatin1String("ready")) {
        m_settled.start();
    }
}

void WebEngine::setProfile(QObject *profile) {
    if (m_profile != profile) {
        m_profile = profile;
        // It holds a sign-in, so only its owner reads it.
        const QString kept = profile ? profile->property("persistentStoragePath").toString() : QString();
        if (!kept.isEmpty() && QDir().mkpath(kept)) {
            QFile::setPermissions(kept, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
        }
    }
}

bool WebEngine::sound() const {
    return settings().value("watch/sound", false).toBool();
}

void WebEngine::setSound(bool on) {
    settings().setValue("watch/sound", on);
    emit choicesChanged();
}

bool WebEngine::stopInGames() const {
    return settings().value("watch/stopInGames", false).toBool();
}

void WebEngine::setStopInGames(bool on) {
    settings().setValue("watch/stopInGames", on);
    emit choicesChanged();
}

void WebEngine::say(const QString &state, const QString &status) {
    m_state = state;
    m_status = status;
    emit changed();
}

void WebEngine::retry() {
    QFile::remove(marker());
    say(QStringLiteral("restart"), {});
}

void WebEngine::remove() {
    if (m_state != QLatin1String("busy")) {
        QDir(folder()).removeRecursively();
        QFile::remove(marker());
        say(QStringLiteral("missing"), QStringLiteral("Removed. The memory it uses is freed at the next start."));
    }
}

void WebEngine::download() {
    if (m_state == QLatin1String("busy")) {
        return;
    }
    // Beside where it goes, so that moving it into place cannot half happen.
    const QString beside = QFileInfo(folder()).path();
    QDir().mkpath(beside);
    m_work = std::make_unique<QTemporaryDir>(beside + "/web-download-XXXXXX");
    say(QStringLiteral("busy"), QStringLiteral("Downloading…"));
    fetch(QStringLiteral("SHA256SUMS"), [this] { fetch(archiveName(), [this] { unpack(); }); });
}

void WebEngine::fetch(const QString &name, std::function<void()> then) {
    QNetworkRequest request(QUrl(kReleases + m_version + "/" + name));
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
    connect(reply, &QNetworkReply::downloadProgress, this, [this](qint64 got, qint64 all) {
        if (all > 1 << 20) {
            say(QStringLiteral("busy"), QStringLiteral("Downloading… %1 of %2 MB").arg(got >> 20).arg(all >> 20));
        }
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply, file, then = std::move(then)] {
        reply->deleteLater();
        const bool ok = reply->error() == QNetworkReply::NoError && file->isOpen();
        file->close();
        if (ok) {
            then();
        } else {
            say(QStringLiteral("missing"), QStringLiteral("The download failed. If Underdeck has an update, "
                                                          "install it and try again."));
        }
    });
}

void WebEngine::unpack() {
    const QString archive = m_work->filePath(archiveName());
    QFile sums(m_work->filePath("SHA256SUMS"));
    if (!sums.open(QIODevice::ReadOnly) || !listedIn(sums.readAll(), archive)) {
        say(QStringLiteral("missing"), QStringLiteral("The download is damaged. Nothing was added."));
        return;
    }
    say(QStringLiteral("busy"), QStringLiteral("Unpacking…"));
    auto *tar = new QProcess(this);
    connect(tar, &QProcess::finished, this, [this, tar](int code) {
        tar->deleteLater();
        const QString fresh = m_work->filePath("web-engine");
        const bool ok = code == 0 && fits(fresh) && (QDir(folder()).removeRecursively(), QDir().rename(fresh, folder()));
        m_work.reset();
        QFile::remove(marker());
        say(ok ? QStringLiteral("restart") : QStringLiteral("missing"),
            ok ? QString() : QStringLiteral("The download could not be unpacked."));
    });
    tar->start("tar", {"-xzf", archive, "-C", m_work->path()});
}
