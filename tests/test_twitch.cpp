#include "settings/accounts.h"
#include "twitch/twitch.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QSettings>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QTest>
#include <QWebSocketServer>

// Stands in for Twitch's sign-in and its API, over plain HTTP.
class Site : public QObject {
    Q_OBJECT

public:
    QTcpServer server;
    QStringList asked; // "METHOD path"
    QList<QJsonObject> bodies;
    int approvals = 1;  // polls answered "not yet" before the user says yes
    int stale = 0;      // API calls to turn away as expired
    int refreshes = 0;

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

class TwitchTest : public QObject {
    Q_OBJECT
    QTemporaryDir m_home;

    static void send(QWebSocket *to, const QString &type, const QJsonObject &payload) {
        to->sendTextMessage(QString::fromUtf8(QJsonDocument(QJsonObject{
            {"metadata", QJsonObject{{"message_type", type}}}, {"payload", payload}}).toJson()));
    }
    static QJsonObject chatLine(const QString &id, const QString &user, const QString &text) {
        return {{"subscription", QJsonObject{{"type", "channel.chat.message"}}},
                {"event", QJsonObject{{"message_id", id}, {"chatter_user_id", user}, {"chatter_user_name", user},
                                      {"message", QJsonObject{{"text", text}}}}}};
    }

private slots:
    void initTestCase() {
        QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, m_home.path());
    }
    void init() { Accounts::write("twitch/refresh", {}); }

    void saysWhenItIsNotSetUp() {
        Twitch twitch("");
        QCOMPARE(twitch.state(), "unset");
        twitch.signIn();
        QCOMPARE(twitch.state(), "unset");
    }

    void signsInFollowsAndActs() {
        Site site;
        QWebSocketServer events("events", QWebSocketServer::NonSecureMode);
        QVERIFY(events.listen(QHostAddress::LocalHost));
        QList<QWebSocket *> clients;
        connect(&events, &QWebSocketServer::newConnection, this, [&] {
            clients << events.nextPendingConnection();
            send(clients.last(), "session_welcome",
                 {{"session", QJsonObject{{"id", "s"}, {"keepalive_timeout_seconds", 30}}}});
        });
        const QString address = QString("ws://127.0.0.1:%1").arg(events.serverPort());

        Twitch twitch("client", {{site.base(), site.base()}, address});
        twitch.signIn();
        QTRY_COMPARE(twitch.state(), "code");
        QCOMPARE(twitch.code(), "ABCD-EFGH");
        QTRY_COMPARE_WITH_TIMEOUT(twitch.state(), "in", 5000);
        QCOMPARE(twitch.name(), "streamer");
        QCOMPARE(Accounts::read("twitch/refresh"), "r1");

        QTRY_COMPARE(site.asked.count("POST /eventsub/subscriptions"), 26);
        QTRY_COMPARE(twitch.viewers(), 7);
        QVERIFY(twitch.live());

        send(clients.first(), "notification", chatLine("m1", "ann", "hello"));
        send(clients.first(), "notification", chatLine("m2", "bob", "hi"));
        send(clients.first(), "notification", {{"subscription", QJsonObject{{"type", "channel.raid"}}},
             {"event", QJsonObject{{"from_broadcaster_user_name", "Friend"}, {"viewers", 3}}}});
        QTRY_COMPARE(twitch.chat()->rowCount(), 2);
        QTRY_COMPARE(twitch.alerts().size(), 1);
        QCOMPARE(twitch.alerts().first().toMap().value("text").toString(), "Friend raided with 3");

        // An expired token is renewed, once, and what was asked for is asked again.
        site.stale = 1;
        twitch.remove("m1");
        QTRY_COMPARE(twitch.chat()->rowCount(), 1);
        QCOMPARE(site.refreshes, 1);
        QCOMPARE(Accounts::read("twitch/refresh"), "r2");
        QCOMPARE(twitch.note(), "Message deleted");

        twitch.timeout("bob", 60);
        QTRY_COMPARE(twitch.note(), "not a moderator");
        QCOMPARE(twitch.chat()->rowCount(), 1); // nothing happened, so it stays

        twitch.engage()->load();
        QTRY_COMPARE(twitch.engage()->redemptions().size(), 1);
        QCOMPARE(twitch.engage()->rewards().size(), 2);
        QCOMPARE(twitch.engage()->rewards().at(0).toMap().value("mine").toBool(), true);
        QCOMPARE(twitch.engage()->rewards().at(1).toMap().value("mine").toBool(), false);
        QTRY_VERIFY(!twitch.engage()->poll().isEmpty());
        const QVariantList choices = twitch.engage()->poll().value("choices").toList();
        QCOMPARE(choices.at(0).toMap().value("share").toDouble(), 0.75);

        send(clients.first(), "notification", {{"subscription", QJsonObject{{"type", "automod.message.hold"}}},
             {"event", QJsonObject{{"message_id", "h1"}, {"user_name", "eve"},
                                   {"message", QJsonObject{{"text", "rude"}}}}}});
        QTRY_COMPARE(twitch.moderation()->held().size(), 1);
        twitch.moderation()->review("h1", false);
        QTRY_COMPARE(twitch.moderation()->held().size(), 0);
        QCOMPARE(site.bodies.at(site.asked.lastIndexOf("POST /moderation/automod/message"))
                     .value("action").toString(), "DENY");

        twitch.extras()->setRule("slow", 30);
        const QString rules = "PATCH /chat/settings?broadcaster_id=42&moderator_id=42";
        QTRY_VERIFY(site.asked.contains(rules));
        QCOMPARE(site.bodies.at(site.asked.indexOf(rules)),
                 (QJsonObject{{"slow_mode", true}, {"slow_mode_wait_time", 30}}));

        // Twitch moves the connection: the new one takes over without subscribing again.
        send(clients.first(), "session_reconnect", {{"session", QJsonObject{{"reconnect_url", address}}}});
        QTRY_COMPARE(clients.size(), 2);
        QTest::qWait(300);
        send(clients.last(), "notification", chatLine("m3", "cat", "after the move"));
        QTRY_COMPARE(twitch.chat()->rowCount(), 2);
        QCOMPARE(site.asked.count("POST /eventsub/subscriptions"), 26);

        // Losing it altogether starts again, with a new session.
        clients.last()->abort();
        QTRY_COMPARE_WITH_TIMEOUT(clients.size(), 3, 9000);
        QTRY_COMPARE(site.asked.count("POST /eventsub/subscriptions"), 52);

        // Emotes become pictures; what people type stays text.
        QJsonObject line = chatLine("m4", "dan", "<b>x</b> Kappa");
        QJsonObject event = line.value("event").toObject();
        event.insert("badges", QJsonArray{QJsonObject{{"set_id", "vip"}, {"id", "1"}}});
        event.insert("message", QJsonObject{{"text", "<b>x</b> Kappa"}, {"fragments", QJsonArray{
            QJsonObject{{"type", "text"}, {"text", "<b>x</b> "}},
            QJsonObject{{"type", "emote"}, {"text", "Kappa"}, {"emote", QJsonObject{{"id", "25"}}}}}}});
        line.insert("event", event);
        send(clients.last(), "notification", line);
        QTRY_COMPARE(twitch.chat()->rowCount(), 2 + 1);
        const QModelIndex last = twitch.chat()->index(twitch.chat()->rowCount() - 1);
        const QString rich = last.data(TwitchChat::Rich).toString();
        QVERIFY(rich.startsWith("&lt;b&gt;x&lt;/b&gt; <img src=\"https://static-cdn.jtvnw.net/emoticons/v2/25/"));
        QCOMPARE(last.data(TwitchChat::Badges).toStringList().size(), 1);

        // A channel the user moderates: everything is asked about that one, as the user.
        QCOMPARE(twitch.channels().size(), 2);
        twitch.choose("77");
        QCOMPARE(twitch.channelName(), "Friend");
        QCOMPARE(twitch.chat()->rowCount(), 0);
        QTRY_COMPARE(site.asked.count("POST /eventsub/subscriptions"), 78);
        twitch.say("hi");
        QTRY_VERIFY(site.asked.contains("POST /chat/messages"));
        const QJsonObject said = site.bodies.at(site.asked.lastIndexOf("POST /chat/messages"));
        QCOMPARE(said.value("broadcaster_id").toString(), "77");
        QCOMPARE(said.value("sender_id").toString(), "42");

        QVERIFY(!twitch.extras()->addSlot("x", "soon", "later", 60));

        twitch.signOut();
        QCOMPARE(twitch.state(), "out");
        QCOMPARE(twitch.chat()->rowCount(), 0);
        QCOMPARE(Accounts::read("twitch/refresh"), "");
    }

    void signsInAgainByItself() {
        Site site;
        Accounts::write("twitch/refresh", "r1");
        Twitch twitch("client", {{site.base(), site.base()}, "ws://127.0.0.1:1"});
        twitch.resume();
        QTRY_COMPARE(twitch.state(), "in");
        QCOMPARE(site.refreshes, 1);
    }
};

QTEST_GUILESS_MAIN(TwitchTest)
#include "test_twitch.moc"
