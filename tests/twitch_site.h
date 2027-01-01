#pragma once

#include <QJsonArray>
#include <QJsonDocument>
#include <QTcpServer>
#include <QTcpSocket>

// Stands in for Twitch's sign-in and its API, over plain HTTP.
class Site : public QObject {

public:
    QTcpServer server;
    QStringList asked; // "METHOD path"
    QList<QJsonObject> bodies;
    int approvals = 1;  // polls answered "not yet" before the user says yes
    int stale = 0;      // API calls to turn away as expired
    int refreshes = 0;
    bool noFollowScope = false;

    Site() {
        server.listen(QHostAddress::LocalHost);
        connect(&server, &QTcpServer::newConnection, this, [this] {
            QTcpSocket *socket = server.nextPendingConnection();
            connect(socket, &QTcpSocket::readyRead, this, [this, socket] { serve(socket); });
        });
    }

    static QJsonObject rows(const QList<QJsonObject> &all) {
        QJsonArray data;
        for (const QJsonObject &one : all) {
            data.append(one);
        }
        return {{"data", data}};
    }

    QString base() const { return QStringLiteral("http://127.0.0.1:%1").arg(server.serverPort()); }

private:
    void serve(QTcpSocket *socket) {
        QByteArray request = socket->property("so far").toByteArray() + socket->readAll();
        socket->setProperty("so far", request);
        const int head = request.indexOf("\r\n\r\n");
        const int at = request.toLower().indexOf("content-length:");
        const int length = at < 0 ? 0 : request.mid(at + 15, request.indexOf('\r', at) - at - 15).trimmed().toInt();
        if (head < 0 || request.size() < head + 4 + length) {
            return;
        }
        socket->setProperty("so far", QByteArray());
        const QList<QByteArray> line = request.left(request.indexOf('\r')).split(' ');
        const QString path = QString::fromUtf8(line.at(1));
        const QByteArray body = request.mid(head + 4, length);
        asked << QString::fromUtf8(line.at(0)) + " " + path;
        bodies << QJsonDocument::fromJson(body).object();

        int status = 200;
        QJsonObject answer;
        if (path == "/device") {
            answer = {{"device_code", "d"}, {"user_code", "ABCD-EFGH"}, {"interval", 1},
                      {"verification_uri", "https://www.twitch.tv/activate"}};
        } else if (path == "/token") {
            if (body.contains("refresh_token=")) {
                ++refreshes;
                answer = {{"access_token", "new"}, {"refresh_token", QString("r%1").arg(refreshes + 1)}};
            } else if (approvals-- > 0) {
                status = 400;
                answer = {{"message", "authorization_pending"}};
            } else {
                answer = {{"access_token", "a"}, {"refresh_token", "r1"}};
            }
        } else if (path == "/validate") {
            answer = {{"user_id", "42"}, {"login", "streamer"}};
        } else if (stale > 0) {
            --stale;
            status = 401;
        } else if (path.startsWith("/users?login=nobody")) {
            answer = rows({});
        } else if (path.startsWith("/users?")) {
            answer = rows({{{"id", "900"}, {"display_name", "BobRoss"}}});
        } else if (path.startsWith("/streams/followed?") && noFollowScope) {
            status = 401;
        } else if (path.startsWith("/streams/followed?")) {
            const auto stream = [](const QString &login, int viewers, const QString &picture) {
                return QJsonObject{{"user_login", login}, {"user_name", login}, {"viewer_count", viewers},
                                   {"thumbnail_url", picture}};
            };
            answer = rows({stream("small", 3, "https://elsewhere.example/{width}.jpg"),
                           stream("big", 900, "https://static-cdn.jtvnw.net/p-{width}x{height}.jpg")});
        } else if (path == "/chat/messages") {
            answer = rows({{{"is_sent", true}}});
        } else if (path.startsWith("/streams?")) {
            answer = {{"data", QJsonArray{QJsonObject{{"viewer_count", 7}, {"started_at", "2026-12-31T10:00:00Z"}}}}};
        } else if (path == "/eventsub/subscriptions") {
            status = 202;
        } else if (path.startsWith("/moderation/channels?")) {
            answer = rows({{{"broadcaster_id", "77"}, {"broadcaster_name", "Friend"}}});
        } else if (path.startsWith("/chat/badges/global")) {
            answer = rows({{{"set_id", "vip"}, {"versions", QJsonArray{QJsonObject{{"id", "1"},
                {"image_url_2x", "https://static-cdn.jtvnw.net/badges/vip.png"}}}}}});
        } else if (path.startsWith("/polls?")) {
            answer = rows({{{"id", "p1"}, {"title", "Next map?"}, {"status", "ACTIVE"},
                {"choices", QJsonArray{QJsonObject{{"title", "Ice"}, {"votes", 3}},
                                       QJsonObject{{"title", "Sand"}, {"votes", 1}}}}}});
        } else if (path.startsWith("/channel_points/custom_rewards/redemptions?")) {
            answer = rows({{{"id", "x1"}, {"user_name", "ann"}, {"reward", QJsonObject{{"id", "r9"},
                                                                  {"title", "Hydrate"}}}}});
        } else if (path.startsWith("/channel_points/custom_rewards?")) {
            const QJsonObject mine{{"id", "r9"}, {"title", "Hydrate"}, {"cost", 100}, {"is_enabled", true}};
            const QJsonObject theirs{{"id", "r2"}, {"title", "Posture"}, {"cost", 50}};
            answer = path.contains("only_manageable") ? rows({mine}) : rows({mine, theirs});
        } else if (path.startsWith("/moderation/bans")) {
            status = 400;
            answer = {{"message", "not a moderator"}};
        }
        const QByteArray data = QJsonDocument(answer).toJson(QJsonDocument::Compact);
        socket->write("HTTP/1.1 " + QByteArray::number(status) + " x\r\nContent-Type: application/json\r\n"
                      "Connection: close\r\nContent-Length: " + QByteArray::number(data.size()) + "\r\n\r\n" + data);
        socket->disconnectFromHost();
    }
};
