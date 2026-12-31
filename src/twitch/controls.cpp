// What the user can do to their channel.
#include "twitch/twitch.h"

#include <QJsonArray>

void Twitch::act(const QByteArray &method, const QString &path, const QUrlQuery &query,
                 const QJsonObject &body, const QString &done, std::function<void()> then) {
    if (state() != QLatin1String("in")) {
        return;
    }
    m_api.call(method, path, query, body, [this, done, then = std::move(then)](int status, const QJsonObject &answer) {
        if (status >= 200 && status < 300) {
            tell(done);
            if (then) {
                then();
            }
        } else {
            // Twitch says why: not live, not an Affiliate, and so on.
            tell(status ? answer.value("message").toString() : QStringLiteral("Twitch cannot be reached."));
        }
    });
}

void Twitch::clip() {
    act("POST", "/clips", mine(), {}, "Clip made", [this] {
        alert(QStringLiteral("You made a clip"));
        if (own()) {
            marker();
        }
    });
}

void Twitch::marker() {
    act("POST", "/streams/markers", {}, {{"user_id", m_api.userId()}}, "Marker set");
}

void Twitch::setMode(const QString &mode, bool on) {
    const auto then = [this, mode, on] {
        m_modes.insert(mode, on);
        emit channelChanged();
    };
    static const QHash<QString, QString> kSettings{{"slow", "slow_mode"}, {"followers", "follower_mode"},
        {"subscribers", "subscriber_mode"}, {"emotes", "emote_mode"}};
    if (mode == u"shield") {
        act("PUT", "/moderation/shield_mode", asModerator(), {{"is_active", on}},
            on ? "Shield mode is on" : "Shield mode is off", then);
    } else if (kSettings.contains(mode)) {
        act("PATCH", "/chat/settings", asModerator(), {{kSettings.value(mode), on}},
            on ? "Turned on" : "Turned off", then);
    }
}

void Twitch::say(const QString &text) {
    act("POST", "/chat/messages", {},
        {{"broadcaster_id", channelId()}, {"sender_id", m_api.userId()}, {"message", text.left(500)}}, "Sent");
}

void Twitch::announce(const QString &text) {
    act("POST", "/chat/announcements", asModerator(), {{"message", text.left(500)}}, "Announced");
}

void Twitch::remove(const QString &messageId) {
    QUrlQuery query = asModerator();
    query.addQueryItem("message_id", messageId);
    act("DELETE", "/moderation/chat", query, {}, "Message deleted", [this, messageId] { m_chat.remove(messageId); });
}

void Twitch::timeout(const QString &userId, int seconds) {
    QJsonObject data{{"user_id", userId}};
    if (seconds > 0) {
        data.insert("duration", seconds);
    }
    act("POST", "/moderation/bans", asModerator(), {{"data", data}}, seconds > 0 ? "Timed out" : "Banned",
        [this, userId] { m_chat.removeFrom(userId); });
}

void Twitch::shoutout(const QString &userId) {
    act("POST", "/chat/shoutouts",
        {{"from_broadcaster_id", channelId()}, {"to_broadcaster_id", userId}, {"moderator_id", m_api.userId()}},
        {}, "Shoutout sent");
}

void Twitch::raid(const QString &login) {
    if (state() != QLatin1String("in")) {
        return;
    }
    const QString wanted = login.trimmed().toLower();
    m_api.call("GET", "/users", {{"login", wanted}}, {}, [this, wanted](int, const QJsonObject &body) {
        const QString id = body.value("data").toArray().first().toObject().value("id").toString();
        if (id.isEmpty()) {
            tell(QStringLiteral("No channel is called %1").arg(wanted));
            return;
        }
        act("POST", "/raids", {{"from_broadcaster_id", m_api.userId()}, {"to_broadcaster_id", id}}, {},
            "Raid starting: confirm it on Twitch or wait");
    });
}

void Twitch::cancelRaid() {
    act("DELETE", "/raids", mine(), {}, "Raid called off");
}

void Twitch::setTitle(const QString &title) {
    act("PATCH", "/channels", mine(), {{"title", title.left(140)}}, "Title changed", [this] { refreshChannel(); });
}

void Twitch::findCategory(const QString &words) {
    m_api.call("GET", "/search/categories", {{"query", words}, {"first", "12"}}, {},
               [this](int, const QJsonObject &body) {
        m_categories.clear();
        for (const QJsonValue &found : body.value("data").toArray()) {
            m_categories << QVariantMap{{"name", found.toObject().value("name").toString()},
                                        {"id", found.toObject().value("id").toString()}};
        }
        if (m_categories.isEmpty()) {
            tell(QStringLiteral("No category matches that"));
        }
        emit foundChanged();
    });
}

void Twitch::setCategory(const QString &id) {
    act("PATCH", "/channels", mine(), {{"game_id", id}}, "Category changed", [this] { refreshChannel(); });
}
