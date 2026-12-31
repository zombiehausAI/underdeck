#pragma once

#include <QJsonObject>
#include <QObject>
#include <QVariantList>

class Twitch;

// Who and what is kept out: AutoMod, bans, unban requests, blocked words and roles.
class TwitchModeration : public QObject {
    Q_OBJECT
    // Each list: id, name, detail
    Q_PROPERTY(QVariantList held READ held NOTIFY changed) // messages AutoMod is holding
    Q_PROPERTY(QVariantList requests READ requests NOTIFY changed)
    Q_PROPERTY(QVariantList banned READ banned NOTIFY changed)
    Q_PROPERTY(QVariantList terms READ terms NOTIFY changed)
    Q_PROPERTY(QVariantList vips READ vips NOTIFY changed)
    Q_PROPERTY(QVariantList moderators READ moderators NOTIFY changed)
    Q_PROPERTY(QVariantList chatters READ chatters NOTIFY changed)

public:
    explicit TwitchModeration(Twitch &twitch) : m_twitch(twitch) {}

    QVariantList held() const { return m_held; }
    QVariantList requests() const { return m_requests; }
    QVariantList banned() const { return m_banned; }
    QVariantList terms() const { return m_terms; }
    QVariantList vips() const { return m_vips; }
    QVariantList moderators() const { return m_moderators; }
    QVariantList chatters() const { return m_chatters; }

    Q_INVOKABLE void load();
    Q_INVOKABLE void review(const QString &messageId, bool allow);
    Q_INVOKABLE void decide(const QString &requestId, bool approve);
    Q_INVOKABLE void unban(const QString &userId);
    Q_INVOKABLE void warn(const QString &userId, const QString &reason);
    Q_INVOKABLE void addTerm(const QString &text);
    Q_INVOKABLE void removeTerm(const QString &id);
    // role is "vips" or "moderators"; who is named by login, or removed by id.
    Q_INVOKABLE void addRole(const QString &role, const QString &login);
    Q_INVOKABLE void removeRole(const QString &role, const QString &userId);
    Q_INVOKABLE void clearChat();

    void heard(const QString &type, const QJsonObject &event);
    void clear();

signals:
    void changed();

private:
    // Fills a list from an answer's "data".
    void fetch(const QString &path, const QUrlQuery &query, QVariantList &into, const char *id,
               const char *name, const char *detail);

    Twitch &m_twitch;
    QVariantList m_held, m_requests, m_banned, m_terms, m_vips, m_moderators, m_chatters;
};
