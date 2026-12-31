#pragma once

#include <QJsonObject>
#include <QObject>
#include <QStringList>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>

class Twitch;

// What viewers take part in: polls, predictions and channel point rewards.
class TwitchEngage : public QObject {
    Q_OBJECT
    // id, title, status, open, choices (name, share, detail). Empty when there never was one.
    Q_PROPERTY(QVariantMap poll READ poll NOTIFY changed)
    Q_PROPERTY(QVariantMap prediction READ prediction NOTIFY changed) // as poll, choices with id
    // id, title, cost, enabled, paused, mine (made here, so it can be changed)
    Q_PROPERTY(QVariantList rewards READ rewards NOTIFY changed)
    Q_PROPERTY(QVariantList redemptions READ redemptions NOTIFY changed) // id, reward, title, user, input
    Q_PROPERTY(QString problem READ problem NOTIFY changed) // why there are no rewards, if so

public:
    explicit TwitchEngage(Twitch &twitch) : m_twitch(twitch) { wait(); }

    QVariantMap poll() const { return m_poll; }
    QVariantMap prediction() const { return m_prediction; }
    QVariantList rewards() const { return m_rewards; }
    QVariantList redemptions() const { return m_redemptions; }
    QString problem() const { return m_problem; }

    Q_INVOKABLE void load();
    Q_INVOKABLE void startPoll(const QString &title, const QStringList &choices, int seconds);
    Q_INVOKABLE void endPoll();
    Q_INVOKABLE void startPrediction(const QString &title, const QStringList &outcomes, int seconds);
    Q_INVOKABLE void lockPrediction();
    Q_INVOKABLE void resolvePrediction(const QString &outcomeId);
    Q_INVOKABLE void cancelPrediction(); // everyone gets their points back
    Q_INVOKABLE void createReward(const QString &title, int cost);
    Q_INVOKABLE void setReward(const QString &id, const QString &what, bool on); // "is_enabled", "is_paused"
    Q_INVOKABLE void deleteReward(const QString &id);
    Q_INVOKABLE void settle(const QString &rewardId, const QString &id, bool fulfilled); // or refunded

    void heard(const QString &type);
    void clear();

signals:
    void changed();

private:
    void wait();
    void loadPoll();
    void loadPrediction();
    void loadRewards();
    void loadRedemptions(const QString &rewardId);
    void end(const QString &status, const QString &outcomeId, const QString &done);

    Twitch &m_twitch;
    QTimer m_again; // votes come in far faster than the totals need reading
    QVariantMap m_poll, m_prediction;
    QVariantList m_rewards, m_redemptions;
    QString m_problem;
};
