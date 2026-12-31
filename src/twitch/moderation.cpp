#include "twitch/moderation.h"

#include "twitch/twitch.h"

#include <QJsonArray>

void TwitchModeration::fetch(const QString &path, const QUrlQuery &query, QVariantList &into, const char *id,
                             const char *name, const char *detail) {
    m_twitch.m_api.call("GET", path, query, {}, [this, &into, id, name, detail](int status, const QJsonObject &body) {
        if (status != 200) {
            return;
        }
        into.clear();
        for (const QJsonValue &one : body.value("data").toArray()) {
            const QJsonObject row = one.toObject();
            into << QVariantMap{{"id", row.value(QLatin1String(id)).toString()},
                                {"name", row.value(QLatin1String(name)).toString()},
                                {"detail", row.value(QLatin1String(detail)).toString()}};
        }
        emit changed();
    });
}

void TwitchModeration::load() {
    if (m_twitch.state() != QLatin1String("in")) {
        return;
    }
    QUrlQuery pending = m_twitch.asModerator();
    pending.addQueryItem("status", "pending");
    QUrlQuery many = m_twitch.asModerator();
    many.addQueryItem("first", "200");
    QUrlQuery own = m_twitch.mine();
    own.addQueryItem("first", "100");
    fetch("/moderation/unban_requests", pending, m_requests, "id", "user_name", "text");
    fetch("/moderation/banned", own, m_banned, "user_id", "user_name", "reason");
    fetch("/moderation/blocked_terms", m_twitch.asModerator(), m_terms, "id", "text", "expires_at");
    fetch("/channels/vips", own, m_vips, "user_id", "user_name", "");
    fetch("/moderation/moderators", own, m_moderators, "user_id", "user_name", "");
    fetch("/chat/chatters", many, m_chatters, "user_id", "user_name", "");
}

void TwitchModeration::heard(const QString &type, const QJsonObject &event) {
    const QString id = event.value("message_id").toString();
    if (type == u"automod.message.hold") {
        m_held.prepend(QVariantMap{{"id", id}, {"name", event.value("user_name").toString()},
                                   {"detail", event.value("message").toObject().value("text").toString()}});
        emit changed();
    } else if (type == u"automod.message.update") {
        // Settled here, by another moderator, or by running out of time.
        m_held.removeIf([&id](const QVariant &one) { return one.toMap().value("id").toString() == id; });
        emit changed();
    } else if (type == u"channel.unban_request.create") {
        load();
    }
}

void TwitchModeration::clear() {
    for (QVariantList *list : {&m_held, &m_requests, &m_banned, &m_terms, &m_vips, &m_moderators, &m_chatters}) {
        list->clear();
    }
    emit changed();
}

void TwitchModeration::review(const QString &messageId, bool allow) {
    m_twitch.act("POST", "/moderation/automod/message", {},
        {{"user_id", m_twitch.m_api.userId()}, {"msg_id", messageId}, {"action", allow ? "ALLOW" : "DENY"}},
        allow ? "Message let through" : "Message kept out", [this, messageId] {
            heard("automod.message.update", {{"message_id", messageId}});
        });
}

void TwitchModeration::decide(const QString &requestId, bool approve) {
    QUrlQuery query = m_twitch.asModerator();
    query.addQueryItem("unban_request_id", requestId);
    query.addQueryItem("status", approve ? "approved" : "denied");
    m_twitch.act("PATCH", "/moderation/unban_requests", query, {}, approve ? "Unbanned" : "Request turned down",
                 [this] { load(); });
}

void TwitchModeration::unban(const QString &userId) {
    QUrlQuery query = m_twitch.asModerator();
    query.addQueryItem("user_id", userId);
    m_twitch.act("DELETE", "/moderation/bans", query, {}, "Unbanned", [this] { load(); });
}

void TwitchModeration::warn(const QString &userId, const QString &reason) {
    m_twitch.act("POST", "/moderation/warnings", m_twitch.asModerator(),
        {{"data", QJsonObject{{"user_id", userId}, {"reason", reason.left(500)}}}}, "Warned");
}

void TwitchModeration::addTerm(const QString &text) {
    m_twitch.act("POST", "/moderation/blocked_terms", m_twitch.asModerator(), {{"text", text.left(500)}},
                 "Blocked", [this] { load(); });
}

void TwitchModeration::removeTerm(const QString &id) {
    QUrlQuery query = m_twitch.asModerator();
    query.addQueryItem("id", id);
    m_twitch.act("DELETE", "/moderation/blocked_terms", query, {}, "No longer blocked", [this] { load(); });
}

void TwitchModeration::addRole(const QString &role, const QString &login) {
    if (m_twitch.state() != QLatin1String("in")) {
        return;
    }
    const QString wanted = login.trimmed().toLower();
    m_twitch.m_api.call("GET", "/users", {{"login", wanted}}, {}, [this, role, wanted](int, const QJsonObject &body) {
        const QString id = body.value("data").toArray().first().toObject().value("id").toString();
        if (id.isEmpty()) {
            m_twitch.tell(QStringLiteral("No channel is called %1").arg(wanted));
            return;
        }
        QUrlQuery query = m_twitch.mine();
        query.addQueryItem("user_id", id);
        m_twitch.act("POST", role == u"vips" ? "/channels/vips" : "/moderation/moderators", query, {}, "Added",
                     [this] { load(); });
    });
}

void TwitchModeration::removeRole(const QString &role, const QString &userId) {
    QUrlQuery query = m_twitch.mine();
    query.addQueryItem("user_id", userId);
    m_twitch.act("DELETE", role == u"vips" ? "/channels/vips" : "/moderation/moderators", query, {}, "Removed",
                 [this] { load(); });
}

void TwitchModeration::clearChat() {
    m_twitch.act("DELETE", "/moderation/chat", m_twitch.asModerator(), {}, "Chat cleared",
                 [this] { m_twitch.m_chat.removeFrom({}); });
}
