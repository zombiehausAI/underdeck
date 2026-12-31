#include "plugins/installer.h"

#include "app/release.h"

#include <QDir>
#include <QNetworkReply>
#include <QProcess>

namespace {
constexpr qint64 kMaxDownload = 100LL * 1024 * 1024;

QNetworkRequest request(const QUrl &url, int timeout) {
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, "underdeck");
    request.setTransferTimeout(timeout);
    return request;
}
}

Installer::Installer(Plugins &plugins, QString state, QObject *parent)
    : QObject(parent), m_plugins(plugins), m_state(std::move(state)) {}

QVariantMap Installer::offer() const {
    if (!m_offer) {
        return {};
    }
    return {{"repo", m_offer->repo}, {"version", m_offer->version}, {"file", m_offer->file}};
}

void Installer::say(const QString &status, bool busy) {
    m_status = status;
    m_busy = busy;
    emit changed();
}

void Installer::clear() {
    if (!m_busy) {
        m_offer.reset();
        say(QString());
    }
}

void Installer::look(const QString &text) {
    if (m_busy) {
        return;
    }
    m_offer.reset();
    const QString repo = repository(text);
    if (repo.isEmpty()) {
        say(QStringLiteral("Type it as owner/name, or paste its GitHub address."));
        return;
    }
    QNetworkRequest ask = request(QUrl("https://api.github.com/repos/" + repo + "/releases/latest"), 15000);
    ask.setRawHeader("Accept", "application/vnd.github+json");
    say(QStringLiteral("Looking…"), true);
    QNetworkReply *reply = m_network.get(ask);
    connect(reply, &QNetworkReply::finished, this, [this, reply, repo] {
        reply->deleteLater();
        const int code = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (code == 404) {
            say("There is no release at " + repo + ".");
        } else if (reply->error() != QNetworkReply::NoError) {
            say(QStringLiteral("Could not reach GitHub."));
        } else {
            m_offer = offerIn(reply->read(1024 * 1024), repo);
            say(m_offer ? QString() : "The latest release of " + repo + " has no .tar.gz or .zip to install.");
        }
    });
}

void Installer::download(const QUrl &url, const QString &name, std::function<void()> then) {
    QNetworkReply *reply = m_network.get(request(url, 60000));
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
        ok ? then() : say(QStringLiteral("The download failed."));
    });
}

void Installer::install() {
    if (m_busy || !m_offer) {
        return;
    }
    // Beside the plugins folder, so the finished plugin only has to be moved.
    m_work = std::make_unique<QTemporaryDir>(m_state + "/plugin-download-XXXXXX");
    say(QStringLiteral("Downloading…"), true);
    const auto package = [this] { download(m_offer->package, m_offer->file, [this] { unpack(); }); };
    m_offer->sums.isEmpty() ? package() : download(m_offer->sums, "SHA256SUMS", package);
}

void Installer::unpack() {
    const QString file = m_work->filePath(m_offer->file), into = m_work->filePath("unpacked");
    if (!m_offer->sums.isEmpty()) {
        QFile sums(m_work->filePath("SHA256SUMS"));
        if (!sums.open(QIODevice::ReadOnly) || !listedIn(sums.readAll(), file)) {
            say(QStringLiteral("The download is damaged. Nothing was installed."));
            return;
        }
    }
    QDir().mkpath(into);
    auto *process = new QProcess(this);
    process->setWorkingDirectory(into);
    connect(process, &QProcess::finished, this, [this, process](int code, QProcess::ExitStatus status) {
        process->deleteLater();
        code == 0 && status == QProcess::NormalExit ? finish()
                                                    : say(QStringLiteral("The package could not be unpacked."));
    });
    connect(process, &QProcess::errorOccurred, this, [this, process](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            process->deleteLater();
            say(QStringLiteral("The package could not be unpacked."));
        }
    });
    if (m_offer->file.endsWith(".zip")) {
        // Python's own unzipping keeps every file inside the folder and makes no links.
        process->start("python3", {"-I", "-m", "zipfile", "-e", file, into});
    } else {
        process->start("tar", {"-xzf", file, "-C", into});
    }
}

void Installer::finish() {
    const Unpacked found = pluginIn(m_work->filePath("unpacked"), m_offer->repo);
    if (found.id.isEmpty()) {
        say(QStringLiteral("That package is not an Underdeck plugin."));
        return;
    }
    // Another repository must not take over a plugin, and with it what the user typed into it.
    auto *old = static_cast<Plugin *>(m_plugins.find(found.id));
    if (old && !old->source().isEmpty() && old->source().compare(m_offer->repo, Qt::CaseInsensitive) != 0) {
        say("You already have a plugin called " + found.id + ", from " + old->source() + ".");
        return;
    }
    const bool update = old != nullptr;
    m_plugins.unload(found.id);
    const bool placed = place(found, m_plugins.folder(), m_work->path());
    auto *plugin = static_cast<Plugin *>(m_plugins.load(found.id, placed ? m_offer->repo : QString(),
                                                        m_offer->version));
    if (!placed || !plugin) {
        say(QStringLiteral("The plugin could not be installed."));
        return;
    }
    m_plugins.setEnabled(found.id, true);
    plugin->installPackages();
    const QString name = plugin->name();
    m_offer.reset();
    m_work.reset();
    // Pages already shown stay in memory until the next start.
    say(update ? name + " is updated. Restart Underdeck to see its new pages." : name + " is installed.");
}
