#include "twitch/engage.h"

#include "twitch/twitch.h"

#include <QJsonArray>

namespace {
// The entries of a poll or prediction, with each one's share of the whole.
QVariantList shares(const QJsonArray &entries, const char *counted, const QString &unit) {
    double total = 0;
    for (const QJsonValue &one : entries) {
        total += one.toObject().value(QLatin1String(counted)).toDouble();
    }
    QVariantList out;
    for (const QJsonValue &one : entries) {
        const QJsonObject entry = one.toObject();
        const double count = entry.value(QLatin1String(counted)).toDouble();
        out << QVariantMap{{"id", entry.value("id").toString()}, {"name", entry.value("title").toString()},
                           {"share", total > 0 ? count / total : 0},
                           {"detail", QStringLiteral("%1 %2%3").arg(qint64(count)).arg(unit, count == 1 ? "" : "s")}};
    }
    return out;
}

QVariantMap vote(const QJsonObject &from, const char *entries, const char *counted, const QString &unit) {
    if (from.isEmpty()) {
        return {};
    }
    const QString status = from.value("status").toString();
    return {{"id", from.value("id").toString()}, {"title", from.value("title").toString()}, {"status", status},
            {"open", status == u"ACTIVE" || status == u"LOCKED"},
            {"choices", shares(from.value(QLatin1String(entries)).toArray(), counted, unit)}};
}

QJsonArray titled(const QStringList &names) {
    QJsonArray out;
    for (const QString &name : names) {
        if (!name.trimmed().isEmpty()) {
            out.append(QJsonObject{{"title", name.trimmed()}});
        }
    }
    return out;
}
}

void TwitchEngage::wait() {
    m_again.setSingleShot(true);
    m_again.setInterval(1500);
    connect(&m_again, &QTimer::timeout, this, &TwitchEngage::load);
}

void TwitchEngage::heard(const QString &type) {
    if ((type.startsWith(u"channel.poll.") || type.startsWith(u"channel.prediction.")
         || type.startsWith(u"channel.channel_points")) && !m_again.isActive()) {
        m_again.start();
    }
}

void TwitchEngage::clear() {
    m_again.stop();
    m_poll.clear();
    m_prediction.clear();
    m_rewards.clear();
    m_redemptions.clear();
    m_problem.clear();
    emit changed();
}

void TwitchEngage::load() {
    if (m_twitch.state() == QLatin1String("in")) {
        loadPoll();
        loadPrediction();
        loadRewards();
    }
}

void TwitchEngage::loadPoll() {
    m_twitch.m_api.call("GET", "/polls", m_twitch.mine(), {}, [this](int status, const QJsonObject &body) {
        if (status == 200) {
            m_poll = vote(body.value("data").toArray().first().toObject(), "choices", "votes", "vote");
            emit changed();
        }
    });
}

void TwitchEngage::loadPrediction() {
    m_twitch.m_api.call("GET", "/predictions", m_twitch.mine(), {}, [this](int status, const QJsonObject &body) {
        if (status == 200) {
            m_prediction = vote(body.value("data").toArray().first().toObject(), "outcomes", "channel_points",
                                "point");
            emit changed();
        }
    });
}

void TwitchEngage::loadRewards() {
    // Every reward, then those made here: only these may be changed, or their redemptions settled.
    m_twitch.m_api.call("GET", "/channel_points/custom_rewards", m_twitch.mine(), {},
                        [this](int status, const QJsonObject &body) {
        m_problem = status == 200 ? QString() : body.value("message").toString();
        const QJsonArray all = body.value("data").toArray();
        QUrlQuery query = m_twitch.mine();
        query.addQueryItem("only_manageable_rewards", "true");
        m_twitch.m_api.call("GET", "/channel_points/custom_rewards", query, {},
                            [this, all](int, const QJsonObject &own) {
            QStringList mine;
            for (const QJsonValue &one : own.value("data").toArray()) {
                mine << one.toObject().value("id").toString();
            }
            m_rewards.clear();
            m_redemptions.clear();
            for (const QJsonValue &one : all) {
                const QJsonObject reward = one.toObject();
                const QString id = reward.value("id").toString();
                m_rewards << QVariantMap{{"id", id}, {"title", reward.value("title").toString()},
                    {"cost", reward.value("cost").toInt()}, {"enabled", reward.value("is_enabled").toBool()},
                    {"paused", reward.value("is_paused").toBool()}, {"mine", mine.contains(id)}};
            }
            emit changed();
            for (const QString &id : std::as_const(mine)) {
                loadRedemptions(id);
            }
        });
    });
}

void TwitchEngage::loadRedemptions(const QString &rewardId) {
    QUrlQuery query = m_twitch.mine();
    query.addQueryItem("reward_id", rewardId);
    query.addQueryItem("status", "UNFULFILLED");
    m_twitch.m_api.call("GET", "/channel_points/custom_rewards/redemptions", query, {},
                        [this](int status, const QJsonObject &body) {
        if (status != 200) {
            return;
        }
        for (const QJsonValue &one : body.value("data").toArray()) {
            const QJsonObject redemption = one.toObject();
            const QJsonObject reward = redemption.value("reward").toObject();
            m_redemptions << QVariantMap{{"id", redemption.value("id").toString()},
                {"reward", reward.value("id").toString()}, {"title", reward.value("title").toString()},
                {"user", redemption.value("user_name").toString()},
                {"input", redemption.value("user_input").toString()}};
        }
        emit changed();
    });
}

void TwitchEngage::startPoll(const QString &title, const QStringList &choices, int seconds) {
    m_twitch.act("POST", "/polls", {}, {{"broadcaster_id", m_twitch.m_api.userId()}, {"title", title.left(60)},
        {"choices", titled(choices)}, {"duration", seconds}}, "Poll started", [this] { loadPoll(); });
}

void TwitchEngage::endPoll() {
    m_twitch.act("PATCH", "/polls", {}, {{"broadcaster_id", m_twitch.m_api.userId()},
        {"id", m_poll.value("id").toString()}, {"status", "TERMINATED"}}, "Poll ended", [this] { loadPoll(); });
}

void TwitchEngage::startPrediction(const QString &title, const QStringList &outcomes, int seconds) {
    m_twitch.act("POST", "/predictions", {}, {{"broadcaster_id", m_twitch.m_api.userId()},
        {"title", title.left(45)}, {"outcomes", titled(outcomes)}, {"prediction_window", seconds}},
        "Prediction started", [this] { loadPrediction(); });
}

void TwitchEngage::end(const QString &status, const QString &outcomeId, const QString &done) {
    QJsonObject body{{"broadcaster_id", m_twitch.m_api.userId()}, {"id", m_prediction.value("id").toString()},
                     {"status", status}};
    if (!outcomeId.isEmpty()) {
        body.insert("winning_outcome_id", outcomeId);
    }
    m_twitch.act("PATCH", "/predictions", {}, body, done, [this] { loadPrediction(); });
}

void TwitchEngage::lockPrediction() {
    end("LOCKED", {}, "No more guesses");
}

void TwitchEngage::resolvePrediction(const QString &outcomeId) {
    end("RESOLVED", outcomeId, "Points paid out");
}

void TwitchEngage::cancelPrediction() {
    end("CANCELED", {}, "Points given back");
}

void TwitchEngage::createReward(const QString &title, int cost) {
    m_twitch.act("POST", "/channel_points/custom_rewards", m_twitch.mine(),
        {{"title", title.left(45)}, {"cost", qMax(1, cost)}}, "Reward made", [this] { loadRewards(); });
}

void TwitchEngage::setReward(const QString &id, const QString &what, bool on) {
    QUrlQuery query = m_twitch.mine();
    query.addQueryItem("id", id);
    m_twitch.act("PATCH", "/channel_points/custom_rewards", query, {{what, on}}, "Reward changed",
                 [this] { loadRewards(); });
}

void TwitchEngage::deleteReward(const QString &id) {
    QUrlQuery query = m_twitch.mine();
    query.addQueryItem("id", id);
    m_twitch.act("DELETE", "/channel_points/custom_rewards", query, {}, "Reward deleted",
                 [this] { loadRewards(); });
}

void TwitchEngage::settle(const QString &rewardId, const QString &id, bool fulfilled) {
    QUrlQuery query = m_twitch.mine();
    query.addQueryItem("reward_id", rewardId);
    query.addQueryItem("id", id);
    m_twitch.act("PATCH", "/channel_points/custom_rewards/redemptions", query,
        {{"status", fulfilled ? "FULFILLED" : "CANCELED"}}, fulfilled ? "Marked done" : "Points given back",
        [this] { loadRewards(); });
}
