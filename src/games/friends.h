#pragma once

#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QObject>
#include <QTimer>
#include <QUrl>
#include <QUrlQuery>
#include <QVariantList>

#include <functional>

// Friends who are online, and achievements in the running game, from the Steam Web API with
// the user's own key. Nothing is sent until they add one.
class Friends : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool connected READ connected NOTIFY changed)
    Q_PROPERTY(QVariantList online READ online NOTIFY changed)      // name, game; players first
    Q_PROPERTY(QString status READ status NOTIFY changed)           // why there is nothing, or empty
    Q_PROPERTY(QString achievements READ achievements NOTIFY changed) // "12 of 40", or empty

public:
    Friends(QString steamDirectory, QUrl api, QObject *parent = nullptr);

    bool connected() const;
    QVariantList online() const { return m_online; }
    QString status() const { return m_status; }
    QString achievements() const { return m_achievements; }

    Q_INVOKABLE QString connectWith(const QString &key); // what is wrong with it, or empty
    Q_INVOKABLE void forget();
    Q_INVOKABLE void watch(bool on); // friends are only asked for while shown
    void setGame(const QString &appId);
    void refresh();

signals:
    void changed();

private:
    QString steamId() const;
    void get(const QString &path, QUrlQuery query, std::function<void(int, const QJsonObject &)> then);
    void summaries(const QStringList &ids);
    void refreshAchievements();
    void fail(const QString &why);

    QNetworkAccessManager m_network;
    QTimer m_timer;
    QString m_steam, m_game, m_status, m_achievements;
    QUrl m_api;
    QVariantList m_online;
    int m_watchers = 0;
};
