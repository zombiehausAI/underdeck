#include "obs/obs.h"
#include "obs/shortcuts.h"
#include "obs/tools.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>
#include <QWebSocket>
#include <QWebSocketServer>

namespace {
QJsonObject one(const char *key, const QString &value) {
    return {{key, value}};
}

// What a stand-in OBS answers to each request.
QJsonObject answer(const QString &type, const QJsonObject &data) {
    if (type == "GetSceneList") {
        return {{"currentProgramSceneName", "Game"}, {"scenes", QJsonArray{one("sceneName", "Game")}}};
    }
    if (type == "GetInputList") {
        const auto input = [](const char *name, const char *kind) {
            return QJsonObject{{"inputName", name}, {"unversionedInputKind", kind}};
        };
        return {{"inputs", QJsonArray{input("Mic", "pulse_input_capture"), input("Intro", "ffmpeg_source"),
                                      input("Sign", "text_ft2_source"), input("Alerts", "browser_source")}}};
    }
    if (type == "GetSourceFilterList" && data.value("sourceName") == "Mic") {
        return {{"filters", QJsonArray{QJsonObject{{"filterName", "Robot"}, {"filterEnabled", false}}}}};
    }
    if (type == "GetInputAudioMonitorType") {
        return one("monitorType", "OBS_MONITORING_TYPE_NONE");
    }
    if (type == "GetMediaInputStatus") {
        return one("mediaState", "OBS_MEDIA_STATE_PLAYING");
    }
    if (type == "GetInputSettings") {
        return {{"inputSettings", one("text", "Be right back")}};
    }
    if (type == "GetCurrentSceneTransition") {
        return {{"transitionDuration", 300}};
    }
    if (type == "GetHotkeyList") {
        return {{"hotkeys", QJsonArray{"OBSBasic.StartVirtualCam"}}};
    }
    return {};
}
}

class ObsToolsTest : public QObject {
    Q_OBJECT

private slots:
    void readsAndChanges() {
        static QTemporaryDir home; // keeps the user's own settings out of the test
        QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, home.path());
        QWebSocketServer server("obs", QWebSocketServer::NonSecureMode);
        QVERIFY(server.listen(QHostAddress::LocalHost));
        QStringList asked;
        QList<QJsonObject> sent;
        connect(&server, &QWebSocketServer::newConnection, this, [&] {
            QWebSocket *client = server.nextPendingConnection();
            const auto send = [client](int op, const QJsonObject &d) {
                client->sendTextMessage(QString::fromUtf8(QJsonDocument(QJsonObject{{"op", op}, {"d", d}}).toJson()));
            };
            connect(client, &QWebSocket::textMessageReceived, this, [&, send](const QString &text) {
                const QJsonObject message = QJsonDocument::fromJson(text.toUtf8()).object();
                const QJsonObject d = message.value("d").toObject();
                if (message.value("op").toInt() != 6) {
                    send(2, {});
                    return;
                }
                const QString type = d.value("requestType").toString();
                const QJsonObject data = d.value("requestData").toObject();
                asked << type;
                sent << data;
                const bool works = type != "SplitRecordFile";
                send(7, {{"requestType", type}, {"requestId", d.value("requestId")},
                         {"requestStatus", QJsonObject{{"result", works}, {"comment", "Not recording"}}},
                         {"responseData", answer(type, data)}});
            });
            send(0, {});
        });
        QTemporaryDir dir;
        QFile config(dir.filePath("config.json"));
        QVERIFY(config.open(QIODevice::WriteOnly));
        config.write(QJsonDocument(QJsonObject{{"server_enabled", true},
                                               {"server_port", server.serverPort()}}).toJson());
        config.close();

        Obs obs({config.fileName()});
        ObsTools tools(obs);
        ObsShortcuts shortcuts(obs);
        tools.setWatching(true);
        QTRY_COMPARE(tools.filters().size(), 1);
        QTRY_COMPARE(tools.texts().size(), 1);
        QTRY_COMPARE(tools.texts().first().toMap().value("text").toString(), "Be right back");
        QTRY_VERIFY(tools.media().first().toMap().value("playing").toBool());
        QCOMPARE(tools.browsers(), QStringList{"Alerts"});
        QTRY_COMPARE(tools.transitionTime(), 300);

        const auto last = [&](const QString &type) { return sent.value(asked.lastIndexOf(type)); };
        tools.setFilter("Mic", "Robot", true);
        tools.control("Intro", "RESTART");
        tools.setOffset("Mic", -5000);
        tools.splitRecording();
        QTRY_COMPARE(tools.note(), "Not recording");
        QCOMPARE(last("SetSourceFilterEnabled").value("filterEnabled").toBool(), true);
        QCOMPARE(last("TriggerMediaInputAction").value("mediaAction").toString(),
                 "OBS_WEBSOCKET_MEDIA_INPUT_ACTION_RESTART");
        QCOMPARE(last("SetInputAudioSyncOffset").value("inputAudioSyncOffset").toInt(), -950);

        QTRY_COMPARE(shortcuts.offered().size(), 1);
        QCOMPARE(shortcuts.offered().first().toMap().value("label").toString(), "Start Virtual Cam");
        shortcuts.add("OBSBasic.StartVirtualCam");
        QCOMPARE(shortcuts.chosen().size(), 1);
        QCOMPARE(shortcuts.offered().size(), 0);
        shortcuts.trigger("OBSBasic.StartVirtualCam");

        // A scene for a game is shown when it starts, once.
        shortcuts.setRule("Star Game", "Space");
        shortcuts.gameRunning("Star Game");
        shortcuts.gameRunning("Star Game");
        QTRY_VERIFY(asked.contains("TriggerHotkeyByName"));
        QTRY_COMPARE(asked.count("SetCurrentProgramScene"), 1);
        QCOMPARE(last("SetCurrentProgramScene").value("sceneName").toString(), "Space");
        shortcuts.setRule("Star Game", "");
        QCOMPARE(shortcuts.rules().size(), 0);
    }
};

QTEST_GUILESS_MAIN(ObsToolsTest)
#include "test_obstools.moc"
