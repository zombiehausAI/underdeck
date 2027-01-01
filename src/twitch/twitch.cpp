#include "twitch/twitch.h"

#include <QDateTime>
#include <QJsonArray>

namespace {
constexpr int kAlertsKept = 50;

QString who(const QJsonObject &event, const char *key = "user_name") {
    const QString name = event.value(QLatin1String(key)).toString();
    return name.isEmpty() ? QStringLiteral("Someone") : name;
}
}

Twitch::Twitch(const QString &clientId, const TwitchEndpoints &endpoints, QObject *parent)
    : QObject(parent), m_api(clientId, endpoints.api), m_events(QUrl(endpoints.events)),
      m_watch(m_api, QUrl(endpoints.events)) {
    connect(&m_api, &TwitchApi::changed, this, &Twitch::accountChanged);
    connect(&m_api, &TwitchApi::signedIn, this, &Twitch::begin);
    connect(&m_api, &TwitchApi::signedOut, this, &Twitch::end);
    connect(&m_events, &TwitchEvents::welcome, this, &Twitch::subscribe);
    connect(&m_events, &TwitchEvents::event, this, &Twitch::happened);
    // Viewers and modes changed elsewhere are not reported as they happen.
    m_poll.setInterval(30000);
    connect(&m_poll, &QTimer::timeout, this, &Twitch::refreshChannel);
    m_note.setSingleShot(true);
    m_note.setInterval(5000);
    connect(&m_note, &QTimer::timeout, this, &Twitch::noteChanged);
}

void Twitch::begin() {
    m_events.start();
    m_poll.start();
    refreshChannel();
    loadBadges();
    loadModerated();
}

void Twitch::end() {
    m_events.stop();
    m_poll.stop();
    m_channel.clear();
    m_channelName.clear();
    m_moderated.clear();
    forget();
}

void Twitch::forget() {
    m_chat.removeFrom({});
    m_alerts.clear();
    m_categories.clear();
    m_modes.clear();
    m_title.clear();
    m_category.clear();
    m_started = 0;
    m_viewers = 0;
    m_engage.clear();
    m_moderation.clear();
    m_extras.clear();
    emit alertsChanged();
    emit foundChanged();
    emit channelChanged();
}

QVariantList Twitch::channels() const {
    QVariantList out{QVariantMap{{"id", QString()}, {"name", name()}, {"current", own()}}};
    for (const auto &[id, label] : m_moderated) {
        out << QVariantMap{{"id", id}, {"name", label}, {"current", id == m_channel}};
    }
    return out;
}

void Twitch::choose(const QString &channelId) {
    QString label;
    for (const auto &[id, other] : std::as_const(m_moderated)) {
        if (id == channelId) {
            label = other;
        }
    }
    const QString wanted = label.isEmpty() ? QString() : channelId;
    if (state() != QLatin1String("in") || wanted == m_channel) {
        return;
    }
    // A new connection, so that nothing more arrives from the channel left behind.
    m_events.stop();
    m_channel = wanted;
    m_channelName = label;
    forget();
    m_events.start();
    refreshChannel();
    loadBadges();
}

void Twitch::loadModerated() {
    m_api.call("GET", "/moderation/channels", {{"user_id", m_api.userId()}, {"first", "100"}}, {},
               [this](int status, const QJsonObject &body) {
        if (status != 200) {
            return;
        }
        m_moderated.clear();
        for (const QJsonValue &one : body.value("data").toArray()) {
            m_moderated.append({one.toObject().value("broadcaster_id").toString(),
                                one.toObject().value("broadcaster_name").toString()});
        }
        emit channelChanged();
    });
}

void Twitch::loadBadges() {
    const auto learn = [this](int status, const QJsonObject &body) {
        if (status == 200) {
            m_chat.learnBadges(body);
        }
    };
    m_api.call("GET", "/chat/badges/global", {}, {}, learn);
    m_api.call("GET", "/chat/badges", mine(), {}, learn);
}

QUrlQuery Twitch::mine() const {
    return {{"broadcaster_id", channelId()}};
}

QUrlQuery Twitch::asModerator() const {
    return {{"broadcaster_id", channelId()}, {"moderator_id", m_api.userId()}};
}

void Twitch::refreshChannel() {
    m_api.call("GET", "/streams", {{"user_id", channelId()}}, {}, [this](int status, const QJsonObject &body) {
        if (status != 200) {
            return;
        }
        const QJsonObject stream = body.value("data").toArray().first().toObject();
        m_viewers = stream.value("viewer_count").toInt();
        const QDateTime since = QDateTime::fromString(stream.value("started_at").toString(), Qt::ISODate);
        m_started = since.isValid() ? double(since.toMSecsSinceEpoch()) : 0;
        emit channelChanged();
    });
    m_api.call("GET", "/channels", mine(), {}, [this](int status, const QJsonObject &body) {
        if (status != 200) {
            return;
        }
        const QJsonObject channel = body.value("data").toArray().first().toObject();
        m_title = channel.value("title").toString();
        m_category = channel.value("game_name").toString();
        emit channelChanged();
    });
    m_api.call("GET", "/chat/settings", asModerator(), {}, [this](int status, const QJsonObject &body) {
        if (status != 200) {
            return;
        }
        const QJsonObject settings = body.value("data").toArray().first().toObject();
        m_modes.insert("slow", settings.value("slow_mode").toBool());
        m_modes.insert("followers", settings.value("follower_mode").toBool());
        m_modes.insert("subscribers", settings.value("subscriber_mode").toBool());
        m_modes.insert("emotes", settings.value("emote_mode").toBool());
        emit channelChanged();
    });
    m_api.call("GET", "/moderation/shield_mode", asModerator(), {}, [this](int status, const QJsonObject &body) {
        if (status == 200) {
            m_modes.insert("shield", body.value("data").toArray().first().toObject().value("is_active").toBool());
            emit channelChanged();
        }
    });
}

void Twitch::subscribe(const QString &session) {
    const QString me = m_api.userId(), here = channelId();
    const QJsonObject channel{{"broadcaster_user_id", here}};
    const QJsonObject reader{{"broadcaster_user_id", here}, {"user_id", me}};
    const QJsonObject asMine{{"broadcaster_user_id", here}, {"moderator_user_id", me}};
    struct Wanted {
        const char *type, *version;
        QJsonObject condition;
    };
    const Wanted wanted[] = {
        {"channel.chat.message", "1", reader},
        {"channel.chat.message_delete", "1", reader},
        {"channel.chat.clear_user_messages", "1", reader},
        {"channel.chat.clear", "1", reader},
        {"channel.follow", "2", asMine},
        {"channel.subscribe", "1", channel},
        {"channel.subscription.message", "1", channel},
        {"channel.subscription.gift", "1", channel},
        {"channel.cheer", "1", channel},
        {"channel.raid", "1", {{"to_broadcaster_user_id", here}}},
        // Only Affiliates and Partners have these; for others Twitch just says no.
        {"channel.channel_points_custom_reward_redemption.add", "1", channel},
        {"stream.online", "1", channel},
        {"stream.offline", "1", channel},
        {"channel.poll.begin", "1", channel},
        {"channel.poll.progress", "1", channel},
        {"channel.poll.end", "1", channel},
        {"channel.prediction.begin", "1", channel},
        {"channel.prediction.progress", "1", channel},
        {"channel.prediction.lock", "1", channel},
        {"channel.prediction.end", "1", channel},
        {"channel.goal.progress", "1", channel},
        {"channel.hype_train.begin", "2", channel},
        {"channel.ad_break.begin", "1", channel},
        {"automod.message.hold", "2", asMine},
        {"automod.message.update", "2", asMine},
        {"channel.unban_request.create", "1", asMine},
    };
    for (const Wanted &one : wanted) {
        const bool chat = QLatin1String(one.type) == QLatin1String("channel.chat.message");
        m_api.call("POST", "/eventsub/subscriptions", {},
                   {{"type", one.type}, {"version", one.version}, {"condition", one.condition},
                    {"transport", QJsonObject{{"method", "websocket"}, {"session_id", session}}}},
                   [this, chat](int status, const QJsonObject &body) {
                       if (chat && status != 202) {
                           tell(QStringLiteral("Chat cannot be read: %1").arg(body.value("message").toString()));
                       }
                   });
    }
}

void Twitch::happened(const QString &type, const QJsonObject &event) {
    m_engage.heard(type);
    m_moderation.heard(type, event);
    m_extras.heard(type);
    if (type == u"channel.hype_train.begin") {
        alert(QStringLiteral("A hype train started"));
    } else if (type == u"channel.ad_break.begin") {
        alert(QStringLiteral("Ads are running for %1 s").arg(event.value("duration_seconds").toInt()));
    }
    if (type == u"channel.chat.message") {
        m_chat.add(event);
    } else if (type == u"channel.chat.message_delete") {
        m_chat.remove(event.value("message_id").toString());
    } else if (type == u"channel.chat.clear_user_messages") {
        m_chat.removeFrom(event.value("target_user_id").toString());
    } else if (type == u"channel.chat.clear") {
        m_chat.removeFrom({});
    } else if (type == u"channel.follow") {
        alert(QStringLiteral("%1 followed").arg(who(event)));
    } else if (type == u"channel.subscribe") {
        // A gift is reported once for the giver, so not again for each who got one.
        if (!event.value("is_gift").toBool()) {
            alert(QStringLiteral("%1 subscribed").arg(who(event)));
        }
    } else if (type == u"channel.subscription.message") {
        alert(QStringLiteral("%1 resubscribed, %2 months")
                  .arg(who(event)).arg(event.value("cumulative_months").toInt()));
    } else if (type == u"channel.subscription.gift") {
        alert(QStringLiteral("%1 gifted %2 subs").arg(who(event)).arg(event.value("total").toInt()));
    } else if (type == u"channel.cheer") {
        alert(QStringLiteral("%1 cheered %2 bits").arg(who(event)).arg(event.value("bits").toInt()));
    } else if (type == u"channel.raid") {
        alert(QStringLiteral("%1 raided with %2")
                  .arg(who(event, "from_broadcaster_user_name")).arg(event.value("viewers").toInt()));
    } else if (type == u"channel.channel_points_custom_reward_redemption.add") {
        alert(QStringLiteral("%1 redeemed %2")
                  .arg(who(event), event.value("reward").toObject().value("title").toString()));
    } else if (type == u"stream.online" || type == u"stream.offline") {
        refreshChannel();
    }
}

void Twitch::alert(const QString &text) {
    m_alerts.prepend(QVariantMap{{"text", text}, {"at", QDateTime::currentDateTime().toString("hh:mm")}});
    if (m_alerts.size() > kAlertsKept) {
        m_alerts.removeLast();
    }
    emit alertsChanged();
}

void Twitch::tell(const QString &text) {
    m_noteText = text;
    m_note.start();
    emit noteChanged();
}
