#pragma once

#include "twitch/api.h"
#include "twitch/chat.h"
#include "twitch/events.h"

#include <QVariantList>

// The channel being watched, which may be anyone's: who the user follows that is live, and
// that channel's chat. Kept apart from the user's own channel and its tools.
class TwitchWatch : public QObject {
    Q_OBJECT
    // Each: login, name, title, category, viewers, thumbnail. Most watched first.
    Q_PROPERTY(QVariantList following READ following NOTIFY followingChanged)
    // "out", "busy", "ok", "scope" (signed in before this needed asking) or "failed"
    Q_PROPERTY(QString followState READ followState NOTIFY followingChanged)
    Q_PROPERTY(QString login READ login NOTIFY channelChanged) // empty: nothing chosen
    Q_PROPERTY(QString name READ name NOTIFY channelChanged)
    Q_PROPERTY(QString problem READ problem NOTIFY channelChanged)
    Q_PROPERTY(TwitchChat *chat READ chat CONSTANT)

public:
    TwitchWatch(TwitchApi &api, const QUrl &events, QObject *parent = nullptr);

    QVariantList following() const { return m_following; }
    QString followState() const { return m_followState; }
    QString login() const { return m_login; }
    QString name() const { return m_name.isEmpty() ? m_login : m_name; }
    QString problem() const { return m_problem; }
    TwitchChat *chat() { return &m_chat; }

    Q_INVOKABLE void refresh(); // who is live
    Q_INVOKABLE void watch(const QString &login);
    // Chat is only read while it is being looked at.
    Q_INVOKABLE void listen(bool on);
    Q_INVOKABLE void say(const QString &text);

    // Keeps the last channel chosen, for the next start.
    void restore(const QString &login);

signals:
    void followingChanged();
    void channelChanged();
    void chosen(const QString &login);

private:
    void find();  // the channel's id
    void join();  // its chat
    void leave();
    void fail(const QString &problem);
    void subscribe(const QString &session);
    bool signedIn() const { return m_api.state() == QLatin1String("in"); }

    TwitchApi &m_api;
    TwitchEvents m_events;
    TwitchChat m_chat;
    QVariantList m_following;
    QString m_followState = QStringLiteral("out"), m_login, m_name, m_id, m_problem;
    bool m_listening = false;
};
