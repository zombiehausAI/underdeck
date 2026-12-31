#include "twitch/channel.h"

#include "twitch/twitch.h"

#include <QDateTime>
#include <QJsonArray>
#include <QRegularExpression>
#include <QTimeZone>

namespace {
// Twitch has given this both as a time in seconds and written out.
double when(const QJsonValue &value) {
    if (value.isDouble()) {
        return value.toDouble() * 1000;
    }
    const QDateTime time = QDateTime::fromString(value.toString(), Qt::ISODate);
    return time.isValid() ? double(time.toMSecsSinceEpoch()) : value.toString().toDouble() * 1000;
}

QJsonObject first(const QJsonObject &body) {
    return body.value("data").toArray().first().toObject();
}
}

void TwitchChannel::load() {
    if (m_twitch.state() != QLatin1String("in")) {
        return;
    }
    TwitchApi &api = m_twitch.m_api;
    loadSchedule();
    api.call("GET", "/channels/ads", m_twitch.mine(), {}, [this](int status, const QJsonObject &body) {
        if (status == 200) {
            m_nextAd = when(first(body).value("next_ad_at"));
            m_snoozes = first(body).value("snooze_count").toInt();
            emit changed();
        }
    });
    api.call("GET", "/goals", m_twitch.mine(), {}, [this](int status, const QJsonObject &body) {
        if (status != 200) {
            return;
        }
        m_goals.clear();
        for (const QJsonValue &one : body.value("data").toArray()) {
            const QJsonObject goal = one.toObject();
            const int now = goal.value("current_amount").toInt(), target = goal.value("target_amount").toInt();
            const QString name = goal.value("description").toString();
            m_goals << QVariantMap{{"name", name.isEmpty() ? goal.value("type").toString() : name},
                {"detail", QStringLiteral("%1 of %2").arg(now).arg(target)},
                {"share", target > 0 ? qMin(1.0, double(now) / target) : 0}};
        }
        emit changed();
    });
    api.call("GET", "/channels", m_twitch.mine(), {}, [this](int status, const QJsonObject &body) {
        if (status == 200) {
            m_tags.clear();
            for (const QJsonValue &tag : first(body).value("tags").toArray()) {
                m_tags << tag.toString();
            }
            emit changed();
        }
    });
    api.call("GET", "/chat/settings", m_twitch.asModerator(), {}, [this](int status, const QJsonObject &body) {
        if (status != 200) {
            return;
        }
        const QJsonObject s = first(body);
        const auto value = [&s](const char *on, const char *amount) {
            return s.value(QLatin1String(on)).toBool() ? qMax(1, s.value(QLatin1String(amount)).toInt()) : 0;
        };
        m_rules = {{"slow", value("slow_mode", "slow_mode_wait_time")},
                   {"followers", value("follower_mode", "follower_mode_duration")},
                   {"delay", value("non_moderator_chat_delay", "non_moderator_chat_delay_duration")},
                   {"unique", s.value("unique_chat_mode").toBool() ? 1 : 0}};
        emit changed();
    });
}

void TwitchChannel::heard(const QString &type) {
    if (type == u"channel.goal.progress" || type == u"channel.ad_break.begin") {
        load();
    }
}

void TwitchChannel::clear() {
    m_nextAd = 0;
    m_snoozes = 0;
    m_schedule.clear();
    m_away = false;
    m_goals.clear();
    m_tags.clear();
    m_rules.clear();
    emit changed();
}

void TwitchChannel::runAd(int seconds) {
    m_twitch.act("POST", "/channels/commercial", {},
        {{"broadcaster_id", m_twitch.m_api.userId()}, {"length", seconds}}, "Ad started", [this] { load(); });
}

void TwitchChannel::snooze() {
    m_twitch.act("POST", "/channels/ads/schedule/snooze", m_twitch.mine(), {}, "Next ad put off",
                 [this] { load(); });
}

void TwitchChannel::setTags(const QString &words) {
    static const QRegularExpression gaps(QStringLiteral("[\\s,]+"));
    const QStringList tags = words.split(gaps, Qt::SkipEmptyParts).mid(0, 10);
    m_twitch.act("PATCH", "/channels", m_twitch.mine(), {{"tags", QJsonArray::fromStringList(tags)}},
                 "Tags changed", [this] { load(); });
}

void TwitchChannel::setRule(const QString &rule, int value) {
    struct Rule {
        const char *on, *amount;
    };
    static const QHash<QString, Rule> kRules{
        {"slow", {"slow_mode", "slow_mode_wait_time"}},
        {"followers", {"follower_mode", "follower_mode_duration"}},
        {"delay", {"non_moderator_chat_delay", "non_moderator_chat_delay_duration"}},
        {"unique", {"unique_chat_mode", nullptr}}};
    if (!kRules.contains(rule)) {
        return;
    }
    const Rule names = kRules.value(rule);
    QJsonObject body{{names.on, value > 0}};
    // Following for no time at all is "followers only", which is a value of its own.
    if (value > 0 && names.amount) {
        body.insert(names.amount, value);
    }
    m_twitch.act("PATCH", "/chat/settings", m_twitch.asModerator(), body, "Chat rules changed",
                 [this] { load(); });
}

void TwitchChannel::loadSchedule() {
    QUrlQuery query = m_twitch.mine();
    query.addQueryItem("first", "15");
    m_twitch.m_api.call("GET", "/schedule", query, {}, [this](int status, const QJsonObject &body) {
        // A channel that never made one is answered with "not found".
        if (status != 200 && status != 404) {
            return;
        }
        const QJsonObject data = body.value("data").toObject();
        m_away = data.value("vacation").isObject();
        m_schedule.clear();
        for (const QJsonValue &one : data.value("segments").toArray()) {
            const QJsonObject slot = one.toObject();
            const QDateTime start = QDateTime::fromString(slot.value("start_time").toString(), Qt::ISODate);
            const bool off = !slot.value("canceled_until").toString().isEmpty();
            const QString title = slot.value("title").toString();
            m_schedule << QVariantMap{{"id", slot.value("id").toString()},
                {"name", title.isEmpty() ? QStringLiteral("Stream") : title},
                {"detail", start.toLocalTime().toString("ddd d MMM, hh:mm") + (off ? ", called off" : "")},
                {"off", off}};
        }
        emit changed();
    });
}

bool TwitchChannel::addSlot(const QString &title, const QString &day, const QString &time, int minutes) {
    const QDateTime start(QDate::fromString(day.trimmed(), "yyyy-MM-dd"), QTime::fromString(time.trimmed(), "H:mm"));
    if (!start.isValid()) {
        return false;
    }
    m_twitch.act("POST", "/schedule/segment", m_twitch.mine(),
        {{"start_time", start.toUTC().toString(Qt::ISODate)},
         {"timezone", QString::fromLatin1(QTimeZone::systemTimeZoneId())}, {"duration", QString::number(minutes)},
         {"is_recurring", true}, {"title", title.left(140)}},
        "Added to the schedule", [this] { loadSchedule(); });
    return true;
}

void TwitchChannel::skipSlot(const QString &id, bool skip) {
    QUrlQuery query = m_twitch.mine();
    query.addQueryItem("id", id);
    m_twitch.act("PATCH", "/schedule/segment", query, {{"is_canceled", skip}},
                 skip ? "Called off" : "Back on", [this] { loadSchedule(); });
}

void TwitchChannel::removeSlot(const QString &id) {
    QUrlQuery query = m_twitch.mine();
    query.addQueryItem("id", id);
    m_twitch.act("DELETE", "/schedule/segment", query, {}, "Removed", [this] { loadSchedule(); });
}

void TwitchChannel::setAway(int days) {
    QUrlQuery query = m_twitch.mine();
    query.addQueryItem("is_vacation_enabled", days > 0 ? "true" : "false");
    if (days > 0) {
        const QDateTime now = QDateTime::currentDateTimeUtc();
        query.addQueryItem("vacation_start_time", now.toString(Qt::ISODate));
        query.addQueryItem("vacation_end_time", now.addDays(days).toString(Qt::ISODate));
        query.addQueryItem("timezone", QString::fromLatin1(QTimeZone::systemTimeZoneId()));
    }
    m_twitch.act("PATCH", "/schedule/settings", query, {}, days > 0 ? "Vacation set" : "Welcome back",
                 [this] { loadSchedule(); });
}
