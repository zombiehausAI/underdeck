#include "twitch/watch.h"

#include <QJsonArray>
#include <QRegularExpression>
#include <algorithm>

TwitchWatch::TwitchWatch(TwitchApi &api, const QUrl &events, QObject *parent)
    : QObject(parent), m_api(api), m_events(events) {
    connect(&m_events, &TwitchEvents::welcome, this, &TwitchWatch::subscribe);
    connect(&m_events, &TwitchEvents::event, this, [this](const QString &type, const QJsonObject &event) {
        if (type == u"channel.chat.message") {
            m_chat.add(event);
        } else if (type == u"channel.chat.message_delete") {
            m_chat.remove(event.value("message_id").toString());
        } else if (type == u"channel.chat.clear_user_messages") {
            m_chat.removeFrom(event.value("target_user_id").toString());
        } else if (type == u"channel.chat.clear") {
            m_chat.removeFrom({});
        }
    });
    connect(&m_api, &TwitchApi::signedIn, this, [this] {
        refresh();
        find();
    });
    connect(&m_api, &TwitchApi::signedOut, this, [this] {
        leave();
        m_id.clear();
        m_following.clear();
        m_followState = QStringLiteral("out");
        emit followingChanged();
    });
}

void TwitchWatch::restore(const QString &login) {
    watch(login);
}

void TwitchWatch::watch(const QString &login) {
    static const QRegularExpression valid(QStringLiteral("^[a-z0-9_]{1,25}$"));
    const QString wanted = login.trimmed().toLower();
    if (wanted == m_login) {
        return;
    }
    if (!valid.match(wanted).hasMatch()) {
        fail(QStringLiteral("That is not a channel name."));
        return;
    }
    leave();
    m_login = wanted;
    m_name.clear();
    m_id.clear();
    m_problem.clear();
    emit channelChanged();
    emit chosen(m_login);
    find();
}

void TwitchWatch::fail(const QString &problem) {
    m_problem = problem;
    emit channelChanged();
}

void TwitchWatch::find() {
    if (!signedIn() || m_login.isEmpty()) {
        return;
    }
    const QString asked = m_login;
    m_api.call("GET", "/users", {{"login", asked}}, {}, [this, asked](int status, const QJsonObject &body) {
        if (asked != m_login || status != 200) {
            return;
        }
        const QJsonObject user = body.value("data").toArray().first().toObject();
        m_id = user.value("id").toString();
        if (m_id.isEmpty()) {
            fail(QStringLiteral("There is no channel called %1.").arg(asked));
            return;
        }
        m_name = user.value("display_name").toString();
        emit channelChanged();
        join();
    });
}

void TwitchWatch::listen(bool on) {
    if (on != m_listening) {
        m_listening = on;
        on ? join() : leave();
    }
}

void TwitchWatch::join() {
    if (!m_listening || !signedIn() || m_id.isEmpty()) {
        return;
    }
    const auto learn = [this](int status, const QJsonObject &body) {
        if (status == 200) {
            m_chat.learnBadges(body);
        }
    };
    m_api.call("GET", "/chat/badges/global", {}, {}, learn);
    m_api.call("GET", "/chat/badges", {{"broadcaster_id", m_id}}, {}, learn);
    m_events.start();
}

void TwitchWatch::leave() {
    m_events.stop();
    m_chat.removeFrom({});
}

void TwitchWatch::subscribe(const QString &session) {
    const QJsonObject reader{{"broadcaster_user_id", m_id}, {"user_id", m_api.userId()}};
    for (const char *type : {"channel.chat.message", "channel.chat.message_delete",
                             "channel.chat.clear_user_messages", "channel.chat.clear"}) {
        const bool lines = QLatin1String(type) == QLatin1String("channel.chat.message");
        m_api.call("POST", "/eventsub/subscriptions", {},
                   {{"type", type}, {"version", "1"}, {"condition", reader},
                    {"transport", QJsonObject{{"method", "websocket"}, {"session_id", session}}}},
                   [this, lines](int status, const QJsonObject &body) {
                       if (lines && status != 202) {
                           fail(QStringLiteral("Chat cannot be read: %1").arg(body.value("message").toString()));
                       }
                   });
    }
}

void TwitchWatch::say(const QString &text) {
    if (!signedIn() || m_id.isEmpty() || text.trimmed().isEmpty()) {
        return;
    }
    m_api.call("POST", "/chat/messages", {},
               {{"broadcaster_id", m_id}, {"sender_id", m_api.userId()}, {"message", text.left(500)}},
               [this](int status, const QJsonObject &body) {
        const QJsonObject sent = body.value("data").toArray().first().toObject();
        if (status != 200 || !sent.value("is_sent").toBool()) {
            const QString why = sent.value("drop_reason").toObject().value("message").toString();
            fail(why.isEmpty() ? QStringLiteral("The message was not sent.") : why);
        } else if (!m_problem.isEmpty()) {
            fail({});
        }
    });
}

void TwitchWatch::refresh() {
    if (!signedIn()) {
        return;
    }
    if (m_followState != QLatin1String("ok")) {
        m_followState = QStringLiteral("busy");
        emit followingChanged();
    }
    m_api.call("GET", "/streams/followed", {{"user_id", m_api.userId()}, {"first", "100"}}, {},
               [this](int status, const QJsonObject &body) {
        if (status != 200) {
            m_followState = status == 401 ? QStringLiteral("scope") : QStringLiteral("failed");
            emit followingChanged();
            return;
        }
        m_following.clear();
        for (const QJsonValue &value : body.value("data").toArray()) {
            const QJsonObject one = value.toObject();
            QString picture = one.value("thumbnail_url").toString();
            picture.replace("{width}", "320").replace("{height}", "180");
            m_following << QVariantMap{
                {"login", one.value("user_login").toString()}, {"name", one.value("user_name").toString()},
                {"title", one.value("title").toString()}, {"category", one.value("game_name").toString()},
                {"viewers", one.value("viewer_count").toInt()},
                // Pictures only ever come from Twitch.
                {"thumbnail", picture.startsWith("https://static-cdn.jtvnw.net/") ? picture : QString()}};
        }
        std::stable_sort(m_following.begin(), m_following.end(), [](const QVariant &a, const QVariant &b) {
            return a.toMap().value("viewers").toInt() > b.toMap().value("viewers").toInt();
        });
        m_followState = QStringLiteral("ok");
        emit followingChanged();
    });
}
