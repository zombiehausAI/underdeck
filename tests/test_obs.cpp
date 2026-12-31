#include "obs/obs.h"

#include <QCryptographicHash>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>
#include <QWebSocketServer>

namespace {
QByteArray hashed(const QByteArray &text) {
    return QCryptographicHash::hash(text, QCryptographicHash::Sha256).toBase64();
}

void send(QWebSocket *socket, int op, const QJsonObject &d) {
    socket->sendTextMessage(QString::fromUtf8(QJsonDocument(QJsonObject{{"op", op}, {"d", d}}).toJson()));
}
}

class ObsTest : public QObject {
    Q_OBJECT

private slots:
    void initTestCase() {
        static QTemporaryDir home; // keeps the user's own settings out of the test
        QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, home.path());
    }

    void signsInAndFollowsObs() {
        QWebSocketServer server("obs", QWebSocketServer::NonSecureMode);
        QVERIFY(server.listen(QHostAddress::LocalHost));
        QStringList asked;
        bool signedIn = false;
        connect(&server, &QWebSocketServer::newConnection, this, [&] {
            QWebSocket *client = server.nextPendingConnection();
            connect(client, &QWebSocket::textMessageReceived, this, [&, client](const QString &text) {
                const QJsonObject message = QJsonDocument::fromJson(text.toUtf8()).object();
                const QJsonObject d = message.value("d").toObject();
                if (message.value("op").toInt() == 1) {
                    signedIn = d.value("authentication").toString() == hashed(hashed("secretsalt") + "please");
                    send(client, 2, {});
                    return;
                }
                const QString type = d.value("requestType").toString();
                asked << type;
                if (type == "GetSceneList") {
                    const QJsonArray scenes{QJsonObject{{"sceneName", "Last"}}, QJsonObject{{"sceneName", "First"}}};
                    send(client, 7, {{"requestType", type},
                                     {"responseData", QJsonObject{{"currentProgramSceneName", "Last"},
                                                                  {"scenes", scenes}}}});
                } else if (type == "GetReplayBufferStatus") {
                    send(client, 7, {{"requestType", type}, {"responseData", QJsonObject{{"outputActive", false}}}});
                } else if (type == "SetProfileParameter") {
                    const QJsonObject p = d.value("requestData").toObject();
                    asked << p.value("parameterCategory").toString() + "/" + p.value("parameterName").toString()
                            + "=" + p.value("parameterValue").toString();
                } else if (type == "StartReplayBuffer" || type == "StopReplayBuffer") {
                    const bool start = type == "StartReplayBuffer";
                    send(client, 5, {{"eventType", "ReplayBufferStateChanged"},
                                     {"eventData", QJsonObject{{"outputActive", start},
                                         {"outputState", start ? "OBS_WEBSOCKET_OUTPUT_STARTED"
                                                               : "OBS_WEBSOCKET_OUTPUT_STOPPED"}}}});
                } else if (type == "SaveReplayBuffer") {
                    send(client, 5, {{"eventType", "ReplayBufferSaved"}});
                } else if (type == "ToggleRecord") {
                    send(client, 5, {{"eventType", "RecordStateChanged"},
                                     {"eventData", QJsonObject{{"outputActive", true}}}});
                }
            });
            send(client, 0, {{"authentication", QJsonObject{{"salt", "salt"}, {"challenge", "please"}}}});
        });

        QTemporaryDir dir;
        QFile config(dir.filePath("config.json"));
        QVERIFY(config.open(QIODevice::WriteOnly));
        config.write(QJsonDocument(QJsonObject{{"server_enabled", true}, {"server_password", "secret"},
                                               {"server_port", server.serverPort()}}).toJson());
        config.close();

        Obs obs({config.fileName()});
        QTRY_VERIFY(obs.connected());
        QVERIFY(signedIn);
        QTRY_COMPARE(obs.scenes().size(), 2);
        QCOMPARE(obs.scenes().first().toMap().value("name").toString(), "First");
        QCOMPARE(obs.scene(), "Last");
        QVERIFY(!obs.replaying()); // not until the user asks for it
        obs.keepReplay(300);
        QTRY_VERIFY(obs.replaying());
        QVERIFY(asked.contains("SimpleOutput/RecRBTime=300"));
        QVERIFY(asked.contains("AdvOut/RecRB=true"));
        obs.saveClip();
        QTRY_VERIFY(obs.saved());
        asked.clear();
        obs.keepReplay(60); // a new length takes a restart of the buffer
        QTRY_VERIFY(asked.contains("StartReplayBuffer"));
        QVERIFY(asked.indexOf("StopReplayBuffer") < asked.indexOf("StartReplayBuffer"));
        obs.keepReplay(0);
        QTRY_VERIFY(!obs.replaying());
        obs.toggleRecord();
        QTRY_VERIFY(obs.recording());
    }

    void connectsToObsStartedLater() {
        QWebSocketServer server("obs", QWebSocketServer::NonSecureMode);
        QVERIFY(server.listen(QHostAddress::LocalHost));
        const quint16 port = server.serverPort();
        server.close();
        QTemporaryDir dir;
        QFile config(dir.filePath("config.json"));
        QVERIFY(config.open(QIODevice::WriteOnly));
        config.write(QJsonDocument(QJsonObject{{"server_enabled", true}, {"server_port", port}}).toJson());
        config.close();

        Obs obs({config.fileName()});
        QTest::qWait(500);
        QVERIFY(server.listen(QHostAddress::LocalHost, port));
        QTRY_VERIFY_WITH_TIMEOUT(server.hasPendingConnections(), 8000);
    }

    void saysWhatToTurnOn() {
        Obs obs({"/nowhere"});
        QVERIFY(!obs.connected());
        QVERIFY(obs.help().contains("WebSocket"));
    }
};

QTEST_GUILESS_MAIN(ObsTest)
#include "test_obs.moc"
