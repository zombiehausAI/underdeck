#pragma once

#include "twitch/api.h"
#include "twitch/channel.h"
#include "twitch/chat.h"
#include "twitch/engage.h"
#include "twitch/events.h"
#include "twitch/moderation.h"
#include "twitch/watch.h"

#include <QVariantList>
#include <QVariantMap>

// Where Twitch is. A test points these elsewhere.
struct TwitchEndpoints {
    TwitchApi::Endpoints api;
    QString events = QStringLiteral("wss://eventsub.wss.twitch.tv/ws");
};

// The user's own Twitch channel: what is going on in it, and what can be done about it.
class Twitch : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString state READ state NOTIFY accountChanged) // as TwitchApi's
    Q_PROPERTY(QString code READ code NOTIFY accountChanged)
    Q_PROPERTY(QString url READ url NOTIFY accountChanged)
    Q_PROPERTY(QString problem READ problem NOTIFY accountChanged)
    Q_PROPERTY(QString name READ name NOTIFY accountChanged)
    // The channel being looked at: the user's own, or one they moderate.
    Q_PROPERTY(bool own READ own NOTIFY channelChanged)
    Q_PROPERTY(QString channelName READ channelName NOTIFY channelChanged)
    Q_PROPERTY(QVariantList channels READ channels NOTIFY channelChanged) // each: id, name, current
    Q_PROPERTY(bool live READ live NOTIFY channelChanged)
    Q_PROPERTY(int viewers READ viewers NOTIFY channelChanged)
    Q_PROPERTY(double started READ started NOTIFY channelChanged) // in ms, 0 when not live
    Q_PROPERTY(QString title READ title NOTIFY channelChanged)
    Q_PROPERTY(QString category READ category NOTIFY channelChanged)
    // "shield", "slow", "followers", "subscribers" and "emotes", each true when on
    Q_PROPERTY(QVariantMap modes READ modes NOTIFY channelChanged)
    Q_PROPERTY(QVariantList alerts READ alerts NOTIFY alertsChanged)        // newest first: text, at
    Q_PROPERTY(QVariantList categories READ categories NOTIFY foundChanged) // each: name, id
    Q_PROPERTY(QString note READ note NOTIFY noteChanged) // how the last thing asked for went
    Q_PROPERTY(TwitchChat *chat READ chat CONSTANT)
    Q_PROPERTY(TwitchEngage *engage READ engage CONSTANT)
    Q_PROPERTY(TwitchModeration *mods READ moderation CONSTANT)
    Q_PROPERTY(TwitchChannel *extras READ extras CONSTANT)
    Q_PROPERTY(TwitchWatch *watch READ watch CONSTANT)

public:
    explicit Twitch(const QString &clientId, const TwitchEndpoints &endpoints = {}, QObject *parent = nullptr);

    QString state() const { return m_api.state(); }
    QString code() const { return m_api.code(); }
    QString url() const { return m_api.url(); }
    QString problem() const { return m_api.problem(); }
    QString name() const { return m_api.userName(); }
    bool own() const { return m_channel.isEmpty(); }
    QString channelName() const { return own() ? name() : m_channelName; }
    QVariantList channels() const;
    Q_INVOKABLE void choose(const QString &channelId);
    bool live() const { return m_started > 0; }
    int viewers() const { return m_viewers; }
    double started() const { return m_started; }
    QString title() const { return m_title; }
    QString category() const { return m_category; }
    QVariantMap modes() const { return m_modes; }
    QVariantList alerts() const { return m_alerts; }
    QVariantList categories() const { return m_categories; }
    QString note() const { return m_note.isActive() ? m_noteText : QString(); }
    TwitchChat *chat() { return &m_chat; }
    TwitchEngage *engage() { return &m_engage; }
    TwitchModeration *moderation() { return &m_moderation; }
    TwitchChannel *extras() { return &m_extras; }
    TwitchWatch *watch() { return &m_watch; }

    void resume() { m_api.resume(); }
    Q_INVOKABLE void signIn() { m_api.signIn(); }
    Q_INVOKABLE void signOut() { m_api.signOut(); }

    Q_INVOKABLE void clip(); // and a marker, to find the moment again
    Q_INVOKABLE void marker();
    Q_INVOKABLE void setMode(const QString &mode, bool on);
    Q_INVOKABLE void say(const QString &text);
    Q_INVOKABLE void announce(const QString &text);
    Q_INVOKABLE void remove(const QString &messageId);
    Q_INVOKABLE void timeout(const QString &userId, int seconds); // 0 bans
    Q_INVOKABLE void shoutout(const QString &userId);
    Q_INVOKABLE void raid(const QString &login);
    Q_INVOKABLE void cancelRaid();
    Q_INVOKABLE void setTitle(const QString &title);
    Q_INVOKABLE void findCategory(const QString &words);
    Q_INVOKABLE void setCategory(const QString &id);

signals:
    void accountChanged();
    void channelChanged();
    void alertsChanged();
    void foundChanged();
    void noteChanged();

private:
    // The other parts of the same channel.
    friend class TwitchEngage;
    friend class TwitchModeration;
    friend class TwitchChannel;
    void begin();
    void end();
    void refreshChannel();
    void loadBadges();
    void loadModerated();
    void forget(); // what was known about the channel
    QString channelId() const { return own() ? m_api.userId() : m_channel; }
    void subscribe(const QString &session);
    void happened(const QString &type, const QJsonObject &event);
    void alert(const QString &text);
    void tell(const QString &text); // a note that fades
    QUrlQuery mine() const;          // broadcaster_id
    QUrlQuery asModerator() const;   // broadcaster_id and moderator_id
    // Does something, and says how it went.
    void act(const QByteArray &method, const QString &path, const QUrlQuery &query, const QJsonObject &body,
             const QString &done, std::function<void()> then = {});

    TwitchApi m_api;
    TwitchEvents m_events;
    TwitchChat m_chat;
    TwitchEngage m_engage{*this};
    TwitchModeration m_moderation{*this};
    TwitchChannel m_extras{*this};
    TwitchWatch m_watch;
    QTimer m_poll, m_note;
    QVariantList m_alerts, m_categories;
    QVariantMap m_modes;
    QString m_title, m_category, m_noteText, m_channel, m_channelName;
    QList<QPair<QString, QString>> m_moderated; // id, name
    double m_started = 0;
    int m_viewers = 0;
};
