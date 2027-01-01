#include "plugins/checker.h"

#include "plugins/package.h"

#include <QNetworkReply>

PluginChecker::PluginChecker(Plugins &plugins, QObject *parent) : QObject(parent), m_plugins(plugins) {
    m_daily.setInterval(24 * 60 * 60 * 1000);
    connect(&m_daily, &QTimer::timeout, this, &PluginChecker::check);
    // An update just installed, or a plugin removed, changes what there is to offer.
    connect(&plugins, &Plugins::changed, this, &PluginChecker::changed);
}

QVariantMap PluginChecker::available() const {
    QVariantMap newer;
    for (QObject *object : m_plugins.all()) {
        const auto *plugin = static_cast<Plugin *>(object);
        const QString latest = m_latest.value(plugin->id());
        if (newerVersion(latest, plugin->version())) {
            newer.insert(plugin->id(), latest);
        }
    }
    return newer;
}

void PluginChecker::setAutomatic(bool on) {
    if (!on) {
        m_daily.stop();
    } else if (!m_daily.isActive()) {
        m_daily.start();
        check();
    }
}

void PluginChecker::check() {
    if (busy()) {
        return;
    }
    m_failed = false;
    for (QObject *object : m_plugins.all()) {
        const auto *plugin = static_cast<Plugin *>(object);
        const QString id = plugin->id(), repo = repository(plugin->source());
        if (repo.isEmpty()) {
            continue; // put there by hand
        }
        QNetworkRequest ask(QUrl("https://api.github.com/repos/" + repo + "/releases/latest"));
        ask.setRawHeader("Accept", "application/vnd.github+json");
        ask.setHeader(QNetworkRequest::UserAgentHeader, "underdeck");
        ask.setTransferTimeout(15000);
        ++m_waiting;
        QNetworkReply *reply = m_network.get(ask);
        connect(reply, &QNetworkReply::finished, this, [this, reply, id, repo] {
            reply->deleteLater();
            const int code = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            if (reply->error() == QNetworkReply::NoError) {
                const auto offer = offerIn(reply->read(1024 * 1024), repo);
                m_latest.insert(id, offer ? offer->version : QString());
            } else if (code != 404) {
                m_failed = true; // no release is not a failure; no answer is
            }
            finished();
        });
    }
    m_status = busy() ? QStringLiteral("Checking…") : QStringLiteral("No plugin here came from GitHub.");
    emit changed();
}

void PluginChecker::finished() {
    if (--m_waiting == 0) {
        const int count = available().size();
        m_status = m_failed ? QStringLiteral("Could not reach GitHub.")
            : count == 0 ? QStringLiteral("Plugins are up to date.")
            : count == 1 ? QStringLiteral("1 update is ready.")
            : QStringLiteral("%1 updates are ready.").arg(count);
        emit changed();
    }
}
