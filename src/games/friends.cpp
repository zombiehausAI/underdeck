#include "games/friends.h"

#include "settings/accounts.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QNetworkReply>
#include <QRegularExpression>

#include <algorithm>

Friends::Friends(QString steamDirectory, QUrl api, QObject *parent)
    : QObject(parent), m_steam(std::move(steamDirectory)), m_api(std::move(api)) {
    m_timer.setInterval(60 * 1000);
    connect(&m_timer, &QTimer::timeout, this, [this] {
        refresh();
        refreshAchievements();
    });
}

bool Friends::connected() const {
    return !Accounts::read("steam/key").isEmpty();
}

// The account Steam was last signed in to, from its own list.
QString Friends::steamId() const {
    QFile file(m_steam + "/config/loginusers.vdf");
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    const QString text = QString::fromUtf8(file.read(64 * 1024));
    static const QRegularExpression account("\"(7656\\d{13})\"\\s*\\{([^}]*)\\}");
    static const QRegularExpression recent("\"mostrecent\"\\s*\"1\"", QRegularExpression::CaseInsensitiveOption);
    QString first;
    for (auto found = account.globalMatch(text); found.hasNext();) {
        const QRegularExpressionMatch match = found.next();
        if (match.captured(2).contains(recent)) {
            return match.captured(1);
        }
        if (first.isEmpty()) {
            first = match.captured(1);
        }
    }
    return first;
}

QString Friends::connectWith(const QString &key) {
    static const QRegularExpression shape("^[0-9A-Fa-f]{32}$");
    if (!shape.match(key.trimmed()).hasMatch()) {
        return QStringLiteral("A Steam Web API key is 32 letters and digits.");
    }
    if (steamId().isEmpty()) {
        return QStringLiteral("Sign in to Steam on this computer first.");
    }
    Accounts::write("steam/key", key.trimmed());
    m_status = QStringLiteral("Asking Steam…");
    emit changed();
    refresh();
    refreshAchievements();
    return {};
}

void Friends::forget() {
    Accounts::write("steam/key", {});
    m_online.clear();
    m_status.clear();
    m_achievements.clear();
    emit changed();
}

void Friends::watch(bool on) {
    m_watchers = std::max(0, m_watchers + (on ? 1 : -1));
    if (on && m_watchers == 1) {
        refresh();
    }
    if (!m_watchers && m_game.isEmpty()) {
        m_timer.stop();
    } else if (!m_timer.isActive()) {
        m_timer.start();
    }
}

void Friends::setGame(const QString &appId) {
    if (appId == m_game) {
        return;
    }
    m_game = appId;
    m_achievements.clear();
    emit changed();
    if (!m_game.isEmpty()) {
        m_timer.start();
        refreshAchievements();
    } else if (!m_watchers) {
        m_timer.stop();
    }
}

void Friends::get(const QString &path, QUrlQuery query, std::function<void(int, const QJsonObject &)> then) {
    query.addQueryItem("key", Accounts::read("steam/key"));
    QUrl url = m_api;
    url.setPath(path);
    url.setQuery(query);
    QNetworkRequest request(url);
    // The key is part of the address, so it must not follow a redirect, or be logged.
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    request.setTransferTimeout(15000);
    QNetworkReply *reply = m_network.get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply, then = std::move(then)] {
        reply->deleteLater();
        if (!connected()) {
            return; // the key was forgotten while we waited
        }
        then(reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt(),
             QJsonDocument::fromJson(reply->read(2 * 1024 * 1024)).object());
    });
}

void Friends::fail(const QString &why) {
    m_status = why;
    emit changed();
}

void Friends::refresh() {
    const QString id = steamId();
    if (!m_watchers || !connected() || id.isEmpty()) {
        return;
    }
    get("/ISteamUser/GetFriendList/v1/", {{"steamid", id}, {"relationship", "friend"}},
        [this](int code, const QJsonObject &answer) {
            if (code != 200) {
                fail(code == 401 ? QStringLiteral("Your Steam friends list is private.")
                     : code == 403 ? QStringLiteral("Steam did not accept the key.")
                                   : QStringLiteral("Could not reach Steam."));
                return;
            }
            QStringList ids;
            for (const QJsonValue &one : answer.value("friendslist").toObject().value("friends").toArray()) {
                ids << one.toObject().value("steamid").toString();
            }
            summaries(ids.mid(0, 100)); // one request's worth
        });
}

void Friends::summaries(const QStringList &ids) {
    get("/ISteamUser/GetPlayerSummaries/v2/", {{"steamids", ids.join(u',')}},
        [this](int code, const QJsonObject &answer) {
            if (code != 200) {
                fail(QStringLiteral("Could not reach Steam."));
                return;
            }
            m_online.clear();
            for (const QJsonValue &value : answer.value("response").toObject().value("players").toArray()) {
                const QJsonObject player = value.toObject();
                const QString game = player.value("gameextrainfo").toString();
                if (player.value("personastate").toInt() > 0 || !game.isEmpty()) {
                    m_online << QVariantMap{{"name", player.value("personaname").toString()}, {"game", game}};
                }
            }
            std::sort(m_online.begin(), m_online.end(), [](const QVariant &a, const QVariant &b) {
                const QVariantMap one = a.toMap(), two = b.toMap();
                const bool playing = !one.value("game").toString().isEmpty();
                if (playing != !two.value("game").toString().isEmpty()) {
                    return playing;
                }
                return one.value("name").toString().localeAwareCompare(two.value("name").toString()) < 0;
            });
            m_status = m_online.isEmpty() ? QStringLiteral("No friends are online.") : QString();
            emit changed();
        });
}

void Friends::refreshAchievements() {
    const QString id = steamId(), game = m_game;
    if (game.isEmpty() || !connected() || id.isEmpty()) {
        return;
    }
    get("/ISteamUserStats/GetPlayerAchievements/v1/", {{"steamid", id}, {"appid", game}},
        [this, game](int code, const QJsonObject &answer) {
            const QJsonArray all = answer.value("playerstats").toObject().value("achievements").toArray();
            if (code != 200 || game != m_game || all.isEmpty()) {
                return; // many games have none
            }
            const auto done = std::count_if(all.begin(), all.end(), [](const QJsonValue &one) {
                return one.toObject().value("achieved").toInt() == 1;
            });
            m_achievements = QStringLiteral("%1 of %2").arg(done).arg(all.size());
            emit changed();
        });
}
