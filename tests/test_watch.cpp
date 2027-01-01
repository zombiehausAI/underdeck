#include "settings/accounts.h"
#include "twitch/twitch.h"
#include "twitch_site.h"

#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QWebSocketServer>

// Watching a channel, which may be anyone's.
class WatchTest : public QObject {
    Q_OBJECT
    QTemporaryDir m_home;
    std::unique_ptr<Site> m_site;
    std::unique_ptr<QWebSocketServer> m_events;
    QList<QWebSocket *> m_clients;
    std::unique_ptr<Twitch> m_twitch;

    static void send(QWebSocket *to, const QString &type, const QJsonObject &payload) {
        to->sendTextMessage(QString::fromUtf8(QJsonDocument(QJsonObject{
            {"metadata", QJsonObject{{"message_type", type}}}, {"payload", payload}}).toJson()));
    }

    void signIn() {
        m_twitch->signIn();
        QTRY_COMPARE_WITH_TIMEOUT(m_twitch->state(), "in", 5000);
        QTRY_COMPARE(m_site->asked.count("POST /eventsub/subscriptions"), 26); // the user's own channel
    }

private slots:
    void initTestCase() {
        QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, m_home.path());
    }

    void init() {
        Accounts::write("twitch/refresh", {});
        m_site = std::make_unique<Site>();
        m_events = std::make_unique<QWebSocketServer>("events", QWebSocketServer::NonSecureMode);
        QVERIFY(m_events->listen(QHostAddress::LocalHost));
        m_clients.clear();
        connect(m_events.get(), &QWebSocketServer::newConnection, this, [this] {
            m_clients << m_events->nextPendingConnection();
            send(m_clients.last(), "session_welcome",
                 {{"session", QJsonObject{{"id", "s"}, {"keepalive_timeout_seconds", 30}}}});
        });
        const QString address = QString("ws://127.0.0.1:%1").arg(m_events->serverPort());
        m_twitch = std::make_unique<Twitch>("client", TwitchEndpoints{{m_site->base(), m_site->base()}, address});
    }

    void cleanup() { m_twitch.reset(); }

    void listsWhoIsLiveMostWatchedFirst() {
        signIn();
        m_twitch->watch()->refresh();
        QTRY_COMPARE(m_twitch->watch()->followState(), "ok");
        const QVariantList live = m_twitch->watch()->following();
        QCOMPARE(live.size(), 2);
        QCOMPARE(live.at(0).toMap().value("login").toString(), "big");
        QCOMPARE(live.at(0).toMap().value("thumbnail").toString(), "https://static-cdn.jtvnw.net/p-320x180.jpg");
        QCOMPARE(live.at(1).toMap().value("thumbnail").toString(), ""); // not from Twitch
    }

    void saysWhenTheSignInIsTooOld() {
        m_site->noFollowScope = true;
        signIn();
        m_twitch->watch()->refresh();
        QTRY_COMPARE(m_twitch->watch()->followState(), "scope");
    }

    void takesOnlyChannelNames() {
        TwitchWatch *watch = m_twitch->watch();
        watch->watch("\"><script>");
        QCOMPARE(watch->login(), "");
        QVERIFY(!watch->problem().isEmpty());
        watch->watch("  BobRoss ");
        QCOMPARE(watch->login(), "bobross");
        signIn();
        QTRY_COMPARE(watch->name(), "BobRoss");
        watch->watch("nobody");
        QTRY_COMPARE(watch->problem(), "There is no channel called nobody.");
    }

    void readsAndWritesThatChannelsChat() {
        signIn();
        TwitchWatch *watch = m_twitch->watch();
        watch->watch("bobross");
        QTRY_COMPARE(watch->name(), "BobRoss");
        const int before = m_clients.size();
        watch->listen(true);
        QTRY_COMPARE(m_clients.size(), before + 1);
        QTRY_COMPARE(m_site->asked.count("POST /eventsub/subscriptions"), 30);
        QCOMPARE(m_site->bodies.at(m_site->asked.lastIndexOf("POST /eventsub/subscriptions"))
                     .value("condition").toObject().value("broadcaster_user_id").toString(), "900");
        send(m_clients.last(), "notification",
             {{"subscription", QJsonObject{{"type", "channel.chat.message"}}},
              {"event", QJsonObject{{"message_id", "m1"}, {"chatter_user_name", "ann"},
                                    {"message", QJsonObject{{"text", "hello"}}}}}});
        QTRY_COMPARE(watch->chat()->rowCount(), 1);
        QCOMPARE(m_twitch->chat()->rowCount(), 0); // the user's own chat is another

        watch->say("hi there");
        QTRY_VERIFY(m_site->asked.contains("POST /chat/messages"));
        QCOMPARE(m_site->bodies.at(m_site->asked.lastIndexOf("POST /chat/messages"))
                     .value("broadcaster_id").toString(), "900");

        watch->listen(false);
        QCOMPARE(watch->chat()->rowCount(), 0);
    }
};

QTEST_GUILESS_MAIN(WatchTest)
#include "test_watch.moc"
