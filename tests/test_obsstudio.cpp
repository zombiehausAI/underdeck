#include "obs/mixer.h"
#include "obs/obs.h"
#include "obs/studio.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QWebSocket>
#include <QWebSocketServer>

namespace {
void send(QWebSocket *socket, int op, const QJsonObject &d) {
    socket->sendTextMessage(QString::fromUtf8(QJsonDocument(QJsonObject{{"op", op}, {"d", d}}).toJson()));
}

// What a stand-in OBS answers to each request.
QJsonObject answer(const QString &type, const QJsonObject &data) {
    if (type == "GetSceneList") {
        return {{"currentProgramSceneName", "Game"}, {"scenes", QJsonArray{QJsonObject{{"sceneName", "Game"}}}}};
    }
    if (type == "GetSceneItemList") {
        return {{"sceneItems", QJsonArray{
            QJsonObject{{"sceneItemId", 1}, {"sourceName", "Screen"}, {"sceneItemEnabled", true}},
            QJsonObject{{"sceneItemId", 2}, {"sourceName", "Camera"}, {"sceneItemEnabled", false}}}}};
    }
    if (type == "GetInputList") {
        return {{"inputs", QJsonArray{QJsonObject{{"inputName", "Mic"}}, QJsonObject{{"inputName", "Picture"}}}}};
    }
    if (type == "GetInputVolume") {
        return {{"inputVolumeMul", 0.5}, {"inputVolumeDb", -6.0}};
    }
    if (type == "GetInputMute") {
        return {{"inputMuted", true}};
    }
    if (type == "GetProfileList") {
        return {{"currentProfileName", "Main"}, {"profiles", QJsonArray{"Main", "Other"}}};
    }
    if (type == "GetStats") {
        return {{"activeFps", 60}, {"outputSkippedFrames", 1}, {"outputTotalFrames", 100}};
    }
    if (type == "GetSourceScreenshot") {
        return {{"imageData", "data:image/jpg;base64," + data.value("sourceName").toString()}};
    }
    return {};
}
}

class ObsStudioTest : public QObject {
    Q_OBJECT

private slots:
    void followsTheViewAndSendsChanges() {
        static QTemporaryDir home; // keeps the user's own settings out of the test
        QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, home.path());
        QWebSocketServer server("obs", QWebSocketServer::NonSecureMode);
        QVERIFY(server.listen(QHostAddress::LocalHost));
        QStringList asked;
        QList<QJsonObject> sent;
        QWebSocket *client = nullptr;
        connect(&server, &QWebSocketServer::newConnection, this, [&] {
            client = server.nextPendingConnection();
            connect(client, &QWebSocket::textMessageReceived, this, [&](const QString &text) {
                const QJsonObject message = QJsonDocument::fromJson(text.toUtf8()).object();
                const QJsonObject d = message.value("d").toObject();
                const int op = message.value("op").toInt();
                if (op == 1 || op == 3) { // real OBS answers a change of subscriptions the same way
                    send(client, 2, {});
                } else if (op == 6) {
                    const QString type = d.value("requestType").toString();
                    const QJsonObject data = d.value("requestData").toObject();
                    asked << type;
                    sent << data;
                    // A picture source has no volume, and OBS says no.
                    const bool works = !(type == "GetInputVolume" && data.value("inputName") == "Picture");
                    send(client, 7, {{"requestType", type}, {"requestId", d.value("requestId")},
                                     {"requestStatus", QJsonObject{{"result", works}}},
                                     {"responseData", answer(type, data)}});
                }
            });
            send(client, 0, {});
        });

        QTemporaryDir dir;
        QFile config(dir.filePath("config.json"));
        QVERIFY(config.open(QIODevice::WriteOnly));
        config.write(QJsonDocument(QJsonObject{{"server_enabled", true},
                                               {"server_port", server.serverPort()}}).toJson());
        config.close();

        Obs obs({config.fileName()});
        ObsStudio studio(obs);
        ObsMixer mixer(obs);
        QTRY_VERIFY(obs.connected());
        QTest::qWait(50);
        QVERIFY(!asked.contains("GetSourceScreenshot")); // nothing while nobody looks

        studio.setWatching(true);
        mixer.setWatching(true);
        QTRY_COMPARE(studio.sources().size(), 2);
        QCOMPARE(studio.sources().first().toMap().value("name").toString(), "Camera");
        QTRY_COMPARE(studio.picture(), "data:image/jpg;base64,Game");
        QTRY_COMPARE(studio.profile(), "Main");
        QTRY_COMPARE(studio.stats().value("dropped").toDouble(), 1.0);
        QTRY_COMPARE(mixer.inputs(), QStringList{"Mic"});
        QTRY_VERIFY(mixer.state().value("Mic").toMap().value("muted").toBool());

        const QJsonArray channel{0.0, 1.0, 1.0};
        send(client, 5, {{"eventType", "InputVolumeMeters"}, {"eventData", QJsonObject{{"inputs",
            QJsonArray{QJsonObject{{"inputName", "Mic"}, {"inputLevelsMul", QJsonArray{channel}}}}}}}});
        QTRY_COMPARE(mixer.levels().value("Mic").toDouble(), 0.0);
        // Silence lets the meter fall gently rather than drop.
        send(client, 5, {{"eventType", "InputVolumeMeters"}, {"eventData", QJsonObject{{"inputs",
            QJsonArray{QJsonObject{{"inputName", "Mic"}, {"inputLevelsMul", QJsonArray{}}}}}}}});
        QTRY_COMPARE(mixer.levels().value("Mic").toDouble(), -1.5);

        // Asking for levels must not start everything over, or the strips blink.
        QSignalSpy rebuilt(&mixer, &ObsMixer::inputsChanged);
        QTest::qWait(300);
        QCOMPARE(rebuilt.count(), 0);

        studio.showSource(2, true);
        QTRY_VERIFY(asked.contains("SetSceneItemEnabled"));
        const QJsonObject shown = sent.at(asked.lastIndexOf("SetSceneItemEnabled"));
        QCOMPARE(shown.value("sceneName").toString(), "Game");
        QVERIFY(shown.value("sceneItemEnabled").toBool());

        mixer.setVolume("Mic", 3.0); // never louder than full
        QTRY_VERIFY(asked.contains("SetInputVolume"));
        QCOMPARE(sent.at(asked.lastIndexOf("SetInputVolume")).value("inputVolumeMul").toDouble(), 1.0);

        studio.setWatching(false);
        mixer.setWatching(false);
        QTest::qWait(100);
        asked.clear();
        QTest::qWait(700);
        QVERIFY(!asked.contains("GetSourceScreenshot"));
    }
};

QTEST_GUILESS_MAIN(ObsStudioTest)
#include "test_obsstudio.moc"
