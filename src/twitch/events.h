#pragma once

#include <QJsonObject>
#include <QObject>
#include <QTimer>
#include <QUrl>
#include <QWebSocket>
#include <memory>

// Twitch's EventSub over a WebSocket: what happens in the channel, as it happens.
class TwitchEvents : public QObject {
    Q_OBJECT

public:
    explicit TwitchEvents(const QUrl &url, QObject *parent = nullptr);
    ~TwitchEvents() override;

    void start();
    void stop();

signals:
    // A new session, which has no subscriptions yet.
    void welcome(const QString &session);
    void event(const QString &type, const QJsonObject &data);

private:
    void open(const QUrl &url);
    void read(QWebSocket *from, const QString &text);
    void lost(QWebSocket *which);

    QUrl m_url;
    // The second is only there while moving to a new address Twitch gave.
    std::unique_ptr<QWebSocket> m_socket, m_next;
    QTimer m_retry, m_silence;
    bool m_wanted = false;
};
