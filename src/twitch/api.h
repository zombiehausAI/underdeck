#pragma once

#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QObject>
#include <QTimer>
#include <QUrlQuery>
#include <functional>

class QNetworkReply;

// Signing in to Twitch and asking it things. Signing in is by a short code entered on Twitch's
// own site, so no password is typed here and there is no secret to ship.
class TwitchApi : public QObject {
    Q_OBJECT

public:
    struct Endpoints {
        QString auth = QStringLiteral("https://id.twitch.tv/oauth2");
        QString helix = QStringLiteral("https://api.twitch.tv/helix");
    };
    // The status is 0 when Twitch could not be reached.
    using Answer = std::function<void(int status, const QJsonObject &body)>;

    TwitchApi(const QString &clientId, const Endpoints &endpoints, QObject *parent = nullptr);

    // "unset" (no client id), "out", "code" (waiting for the user) or "in"
    QString state() const { return m_state; }
    QString code() const { return m_code; }
    QString url() const { return m_url; }
    QString problem() const { return m_problem; }
    QString userId() const { return m_userId; }
    QString userName() const { return m_login; }
    QString accessToken() const { return m_access; }
    QString clientId() const { return m_clientId; }

    void resume(); // with the sign-in kept from before
    void signIn();
    void signOut();
    void call(const QByteArray &method, const QString &path, const QUrlQuery &query,
              const QJsonObject &body, Answer then);

signals:
    void changed();
    void signedIn();
    void signedOut();

private:
    void post(const QString &path, const QUrlQuery &form, Answer then);
    void send(const QByteArray &method, const QString &path, const QUrlQuery &query,
              const QJsonObject &body, Answer then, bool mayRefresh);
    void finish(QNetworkReply *reply, Answer then);
    void poll();
    void keep(const QJsonObject &tokens);
    void validate();
    void refresh(std::function<void()> then);
    void setState(const QString &state);

    QString m_clientId;
    Endpoints m_endpoints;
    QNetworkAccessManager m_network;
    QTimer m_poll, m_hourly;
    QString m_state, m_code, m_url, m_problem, m_device, m_access, m_refresh, m_userId, m_login;
    std::vector<std::function<void()>> m_waiting; // for a new token
    bool m_refreshing = false;
    int m_attempt = 0; // answers to an abandoned sign-in are not acted on
};
