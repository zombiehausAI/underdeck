#include "twitch/api.h"

#include "settings/accounts.h"

#include <QJsonDocument>
#include <QNetworkReply>

namespace {
// What the dashboard does, and nothing else.
const QString kScopes = QStringLiteral(
    "user:read:chat user:write:chat clips:edit channel:manage:broadcast channel:manage:raids "
    "moderator:manage:banned_users moderator:manage:chat_messages moderator:manage:shield_mode "
    "moderator:manage:chat_settings moderator:manage:announcements moderator:manage:shoutouts "
    "moderator:read:followers channel:read:subscriptions bits:read channel:manage:redemptions "
    "channel:manage:polls channel:manage:predictions channel:manage:ads channel:read:ads "
    "channel:edit:commercial channel:manage:vips channel:manage:moderators channel:read:goals "
    "channel:read:hype_train moderator:manage:automod moderator:manage:blocked_terms "
    "moderator:manage:unban_requests moderator:manage:warnings moderator:read:chatters "
    "channel:manage:schedule user:read:moderated_channels user:read:follows");
const QString kRefresh = QStringLiteral("twitch/refresh");
}

TwitchApi::TwitchApi(const QString &clientId, const Endpoints &endpoints, QObject *parent)
    : QObject(parent), m_clientId(clientId), m_endpoints(endpoints),
      m_state(clientId.isEmpty() ? QStringLiteral("unset") : QStringLiteral("out")) {
    m_poll.setSingleShot(true);
    connect(&m_poll, &QTimer::timeout, this, &TwitchApi::poll);
    // Twitch requires a signed-in app to check its token every hour.
    m_hourly.setInterval(60 * 60 * 1000);
    connect(&m_hourly, &QTimer::timeout, this, &TwitchApi::validate);
}

void TwitchApi::setState(const QString &state) {
    m_state = state;
    emit changed();
}

void TwitchApi::finish(QNetworkReply *reply, Answer then) {
    connect(reply, &QNetworkReply::finished, this, [reply, then = std::move(then)] {
        reply->deleteLater();
        const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        then(status, QJsonDocument::fromJson(reply->read(1024 * 1024)).object());
    });
}

void TwitchApi::post(const QString &path, const QUrlQuery &form, Answer then) {
    QNetworkRequest request(QUrl(m_endpoints.auth + path));
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/x-www-form-urlencoded"));
    request.setTransferTimeout(15000);
    finish(m_network.post(request, form.toString(QUrl::FullyEncoded).toUtf8()), std::move(then));
}

void TwitchApi::resume() {
    m_refresh = Accounts::read(kRefresh);
    if (m_state == QLatin1String("out") && !m_refresh.isEmpty()) {
        refresh([this] { validate(); });
    }
}

void TwitchApi::signIn() {
    if (m_state != QLatin1String("out")) {
        return;
    }
    m_problem.clear();
    const int attempt = ++m_attempt;
    post(QStringLiteral("/device"), {{"client_id", m_clientId}, {"scopes", kScopes}},
         [this, attempt](int status, const QJsonObject &body) {
             if (attempt != m_attempt) {
                 return;
             }
             m_device = body.value("device_code").toString();
             if (status != 200 || m_device.isEmpty()) {
                 m_problem = status ? body.value("message").toString() : QStringLiteral("Twitch cannot be reached.");
                 emit changed();
                 return;
             }
             m_code = body.value("user_code").toString();
             m_url = body.value("verification_uri").toString();
             m_poll.setInterval(qMax(1, body.value("interval").toInt(5)) * 1000);
             m_poll.start();
             setState(QStringLiteral("code"));
         });
}

void TwitchApi::poll() {
    const int attempt = m_attempt;
    post(QStringLiteral("/token"),
         {{"client_id", m_clientId}, {"scopes", kScopes}, {"device_code", m_device},
          {"grant_type", "urn:ietf:params:oauth:grant-type:device_code"}},
         [this, attempt](int status, const QJsonObject &body) {
             if (attempt != m_attempt) {
                 return;
             }
             if (status == 200) {
                 keep(body);
                 validate();
             } else if (status == 0 || body.value("message").toString() == QLatin1String("authorization_pending")) {
                 m_poll.start();
             } else {
                 // Refused, or the code ran out.
                 m_problem = body.value("message").toString();
                 setState(QStringLiteral("out"));
             }
         });
}

void TwitchApi::keep(const QJsonObject &tokens) {
    m_access = tokens.value("access_token").toString();
    m_refresh = tokens.value("refresh_token").toString();
    Accounts::write(kRefresh, m_refresh); // each one works only once
}

void TwitchApi::validate() {
    QNetworkRequest request(QUrl(m_endpoints.auth + "/validate"));
    request.setRawHeader("Authorization", "OAuth " + m_access.toUtf8());
    request.setTransferTimeout(15000);
    const int attempt = m_attempt;
    finish(m_network.get(request), [this, attempt](int status, const QJsonObject &body) {
        if (attempt != m_attempt) {
            return;
        }
        if (status == 401) {
            refresh([this] { validate(); });
        } else if (status == 200) {
            m_userId = body.value("user_id").toString();
            m_login = body.value("login").toString();
            m_hourly.start();
            if (m_state != QLatin1String("in")) {
                setState(QStringLiteral("in"));
                emit signedIn();
            }
        } else if (m_state != QLatin1String("in")) {
            QTimer::singleShot(30000, this, [this, attempt] { // no network yet
                if (attempt == m_attempt) {
                    validate();
                }
            });
        }
    });
}

void TwitchApi::refresh(std::function<void()> then) {
    m_waiting.push_back(std::move(then));
    if (m_refreshing) {
        return;
    }
    m_refreshing = true;
    const int attempt = m_attempt;
    post(QStringLiteral("/token"),
         {{"client_id", m_clientId}, {"grant_type", "refresh_token"}, {"refresh_token", m_refresh}},
         [this, attempt](int status, const QJsonObject &body) {
             if (attempt != m_attempt) {
                 return;
             }
             m_refreshing = false;
             const auto waiting = std::exchange(m_waiting, {});
             if (status == 200) {
                 keep(body);
                 for (const auto &next : waiting) {
                     next();
                 }
             } else if (status == 400 || status == 401) {
                 signOut(); // revoked, or unused for too long
             } else {
                 QTimer::singleShot(30000, this, [this, attempt] {
                     if (attempt == m_attempt && m_state != QLatin1String("in")) {
                         refresh([this] { validate(); });
                     }
                 });
             }
         });
}

void TwitchApi::signOut() {
    ++m_attempt;
    m_poll.stop();
    m_hourly.stop();
    m_waiting.clear();
    m_refreshing = false;
    m_access.clear();
    m_refresh.clear();
    m_userId.clear();
    m_login.clear();
    m_code.clear();
    Accounts::write(kRefresh, {});
    setState(m_clientId.isEmpty() ? QStringLiteral("unset") : QStringLiteral("out"));
    emit signedOut();
}

void TwitchApi::call(const QByteArray &method, const QString &path, const QUrlQuery &query,
                     const QJsonObject &body, Answer then) {
    send(method, path, query, body, std::move(then), true);
}

void TwitchApi::send(const QByteArray &method, const QString &path, const QUrlQuery &query,
                     const QJsonObject &body, Answer then, bool mayRefresh) {
    QUrl url(m_endpoints.helix + path);
    url.setQuery(query);
    QNetworkRequest request(url);
    request.setRawHeader("Authorization", "Bearer " + m_access.toUtf8());
    request.setRawHeader("Client-Id", m_clientId.toUtf8());
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    request.setTransferTimeout(15000);
    const QByteArray data = body.isEmpty() ? QByteArray() : QJsonDocument(body).toJson(QJsonDocument::Compact);
    finish(m_network.sendCustomRequest(request, method, data),
           [this, method, path, query, body, then = std::move(then), mayRefresh, attempt = m_attempt](
               int status, const QJsonObject &answer) {
               if (attempt != m_attempt) {
                   return;
               }
               if (status == 401 && mayRefresh) {
                   refresh([=, this] { send(method, path, query, body, then, false); });
               } else if (then) {
                   then(status, answer);
               }
           });
}
