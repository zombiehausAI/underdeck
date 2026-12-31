#pragma once

#include <QObject>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>

class Twitch;

// The channel's ads, goals, tags and the finer chat settings.
class TwitchChannel : public QObject {
    Q_OBJECT
    Q_PROPERTY(double nextAd READ nextAd NOTIFY changed) // in ms, 0 when none is due
    Q_PROPERTY(int snoozes READ snoozes NOTIFY changed)
    Q_PROPERTY(QVariantList goals READ goals NOTIFY changed) // name, detail, share
    Q_PROPERTY(QStringList tags READ tags NOTIFY changed)
    // id, name, detail, off (called off this once)
    Q_PROPERTY(QVariantList schedule READ schedule NOTIFY changed)
    Q_PROPERTY(bool away READ away NOTIFY changed) // on vacation
    // slow (s), followers (min), delay (s), each 0 when off; unique
    Q_PROPERTY(QVariantMap chatRules READ chatRules NOTIFY changed)

public:
    explicit TwitchChannel(Twitch &twitch) : m_twitch(twitch) {}

    double nextAd() const { return m_nextAd; }
    int snoozes() const { return m_snoozes; }
    QVariantList goals() const { return m_goals; }
    QStringList tags() const { return m_tags; }
    QVariantList schedule() const { return m_schedule; }
    bool away() const { return m_away; }
    // day is "2026-12-31", time "19:30"; a slot repeats every week. False when they cannot be read.
    Q_INVOKABLE bool addSlot(const QString &title, const QString &day, const QString &time, int minutes);
    Q_INVOKABLE void skipSlot(const QString &id, bool skip);
    Q_INVOKABLE void removeSlot(const QString &id);
    Q_INVOKABLE void setAway(int days); // from now; 0 ends it
    QVariantMap chatRules() const { return m_rules; }

    Q_INVOKABLE void load();
    Q_INVOKABLE void runAd(int seconds);
    Q_INVOKABLE void snooze(); // puts the next ad off by five minutes
    Q_INVOKABLE void setTags(const QString &words); // separated by spaces or commas
    // rule is "slow", "followers", "delay" or "unique"; value 0 turns it off.
    Q_INVOKABLE void setRule(const QString &rule, int value);

    void heard(const QString &type);
    void clear();

signals:
    void changed();

private:
    void loadSchedule();

    Twitch &m_twitch;
    QVariantList m_schedule;
    bool m_away = false;
    double m_nextAd = 0;
    int m_snoozes = 0;
    QVariantList m_goals;
    QStringList m_tags;
    QVariantMap m_rules;
};
