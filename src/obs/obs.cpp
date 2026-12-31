#include "obs/obs.h"

#include <QCryptographicHash>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSettings>
#include <QUrl>

#include <tuple>

namespace {
QSettings settings() {
    return QSettings(QStringLiteral("underdeck"), QStringLiteral("underdeck"));
}

QString hashed(const QString &text) {
    return QString::fromLatin1(QCryptographicHash::hash(text.toUtf8(), QCryptographicHash::Sha256).toBase64());
}
}

Obs::Obs(QStringList configs, QObject *parent) : QObject(parent), m_configs(std::move(configs)) {
    m_retry.setInterval(5000);
    connect(&m_retry, &QTimer::timeout, this, &Obs::connectNow);
    m_saved.setSingleShot(true);
    m_saved.setInterval(2500);
    connect(&m_saved, &QTimer::timeout, this, &Obs::changed);
    connect(&m_socket, &QWebSocket::textMessageReceived, this, &Obs::read);
    connect(&m_socket, &QWebSocket::disconnected, this, [this] {
        m_connected = m_recording = m_streaming = false;
        m_replaying = m_replayReady = m_restart = false;
        m_paused = m_virtualCam = false;
        m_scenes.clear();
        m_scene.clear();
        emit changed();
        emit lost();
        m_retry.start();
    });
    m_retry.start();
    connectNow();
}

Obs::~Obs() {
    // Closing the socket as it is destroyed reports "disconnected", by which time the members
    // that handler writes to are already gone.
    m_socket.disconnect(this);
}

void Obs::setHelp(const QString &help) {
    if (help != m_help) {
        m_help = help;
        emit changed();
    }
}

void Obs::connectNow() {
    if (m_socket.state() != QAbstractSocket::UnconnectedState) {
        return;
    }
    QJsonObject config;
    for (const QString &path : std::as_const(m_configs)) {
        QFile file(path);
        if (file.open(QIODevice::ReadOnly)) {
            config = QJsonDocument::fromJson(file.read(64 * 1024)).object();
            break;
        }
    }
    if (config.isEmpty() || !config.value("server_enabled").toBool()) {
        setHelp(QStringLiteral("In OBS: Tools, WebSocket Server Settings, Enable."));
        return;
    }
    setHelp({});
    m_password = config.value("server_password").toString();
    // Only ever this machine: the password must not travel.
    m_socket.open(QUrl(QStringLiteral("ws://127.0.0.1:%1").arg(config.value("server_port").toInt(4455))));
}

void Obs::read(const QString &text) {
    const QJsonObject packet = QJsonDocument::fromJson(text.toUtf8()).object();
    const int op = packet.value("op").toInt(-1);
    const QJsonObject data = packet.value("d").toObject();
    if (op == 0) { // Hello
        QJsonObject identify{{"rpcVersion", 1}};
        const QJsonObject challenge = data.value("authentication").toObject();
        if (!challenge.isEmpty()) {
            const QString secret = hashed(m_password + challenge.value("salt").toString());
            identify.insert("authentication", hashed(secret + challenge.value("challenge").toString()));
        }
        send(1, identify);
    } else if (op == 2 && !m_connected) { // Identified; sent again after every listenToLevels
        m_connected = true;
        m_retry.stop();
        emit changed();
        for (const char *type : {"GetSceneList", "GetRecordStatus", "GetStreamStatus", "GetReplayBufferStatus",
                                 "GetVirtualCamStatus"}) {
            request(QLatin1String(type));
        }
        emit identified();
    } else if (op == 5) { // Event
        const QString type = data.value("eventType").toString();
        answer(type, data.value("eventData").toObject());
        emit message(type, data.value("eventData").toObject(), {});
    } else if (op == 7 && data.value("requestStatus").toObject().value("result").toBool(true)) { // Response
        const QString type = data.value("requestType").toString();
        answer(type, data.value("responseData").toObject());
        emit message(type, data.value("responseData").toObject(), data.value("requestId").toString());
    } else if (op == 7) {
        emit refused(data.value("requestType").toString(),
                     data.value("requestStatus").toObject().value("comment").toString(),
                     data.value("requestId").toString());
    }
}

void Obs::answer(const QString &type, const QJsonObject &data) {
    // Statuses are asked for every second while being watched; only report what moved.
    const auto state = [this] {
        return std::make_tuple(m_scenes, m_scene, m_recording, m_streaming, m_replaying, m_replayReady,
                               m_paused, m_virtualCam);
    };
    const auto before = state();
    if (type == u"GetSceneList" || type == u"SceneListChanged") {
        m_scenes.clear();
        // OBS lists them from the bottom of its own list upwards.
        for (const QJsonValue &scene : data.value("scenes").toArray()) {
            m_scenes.prepend(scene.toObject().value("sceneName").toString());
        }
        m_scene = data.value("currentProgramSceneName").toString(m_scene);
    } else if (type == u"CurrentProgramSceneChanged") {
        m_scene = data.value("sceneName").toString();
    } else if (type == u"SceneNameChanged" || type == u"CurrentSceneCollectionChanged") {
        request(QStringLiteral("GetSceneList"));
    } else if (type == u"GetRecordStatus") {
        m_recording = data.value("outputActive").toBool();
        m_paused = data.value("outputPaused").toBool();
    } else if (type == u"RecordStateChanged") {
        // A paused recording still counts as recording, whatever "outputActive" says.
        const QString now = data.value("outputState").toString();
        m_paused = now == u"OBS_WEBSOCKET_OUTPUT_PAUSED";
        m_recording = m_paused || data.value("outputActive").toBool();
    } else if (type == u"GetVirtualCamStatus" || type == u"VirtualcamStateChanged") {
        m_virtualCam = data.value("outputActive").toBool();
    } else if (type == u"GetReplayBufferStatus") {
        // Only answered when OBS has the buffer switched on; start it if the user keeps one.
        m_replayReady = true;
        m_replaying = data.value("outputActive").toBool();
        if (!m_replaying && replaySeconds()) {
            request(QStringLiteral("StartReplayBuffer"));
        }
    } else if (type == u"ReplayBufferStateChanged") {
        m_replaying = data.value("outputActive").toBool();
        if (m_restart && data.value("outputState").toString() == u"OBS_WEBSOCKET_OUTPUT_STOPPED") {
            m_restart = false;
            request(QStringLiteral("StartReplayBuffer"));
        }
    } else if (type == u"ReplayBufferSaved") {
        m_saved.start();
    } else if (type == u"GetStreamStatus" || type == u"StreamStateChanged") {
        m_streaming = data.value("outputActive").toBool();
    }
    if (state() != before) {
        emit changed();
    }
}

int Obs::replaySeconds() const {
    return settings().value("obs/replaySeconds", 0).toInt();
}

void Obs::keepReplay(int seconds) {
    settings().setValue("obs/replaySeconds", seconds);
    emit changed();
    if (!seconds) {
        request(QStringLiteral("StopReplayBuffer"));
        return;
    }
    // Simple and advanced output keep their settings apart; set both. The size is a ceiling
    // on memory, raised so that it does not cut a long buffer short.
    for (const QString &category : {QStringLiteral("SimpleOutput"), QStringLiteral("AdvOut")}) {
        const QList<std::pair<QString, QString>> values{
            {"RecRB", "true"}, {"RecRBTime", QString::number(seconds)}, {"RecRBSize", QString::number(seconds * 6)}};
        for (const auto &[name, value] : values) {
            request(QStringLiteral("SetProfileParameter"),
                    {{"parameterCategory", category}, {"parameterName", name}, {"parameterValue", value}});
        }
    }
    if (!m_replayReady) {
        setHelp(QStringLiteral("Restart OBS once to finish turning on the replay buffer."));
    } else if (m_replaying) {
        m_restart = true;
        request(QStringLiteral("StopReplayBuffer"));
    } else {
        request(QStringLiteral("StartReplayBuffer"));
    }
}

void Obs::send(int op, const QJsonObject &data) {
    m_socket.sendTextMessage(QString::fromUtf8(
        QJsonDocument(QJsonObject{{"op", op}, {"d", data}}).toJson(QJsonDocument::Compact)));
}

void Obs::request(const QString &type, const QJsonObject &data, const QString &id) {
    if (m_connected) {
        send(6, {{"requestType", type}, {"requestId", id.isEmpty() ? type : id}, {"requestData", data}});
    }
}

void Obs::listenToLevels(bool on) {
    if (m_connected) {
        // Every ordinary kind of event, and the level meters on top when wanted.
        send(3, {{"eventSubscriptions", 4095 | (on ? 1 << 16 : 0)}});
    }
}

void Obs::setScene(const QString &name) {
    request(QStringLiteral("SetCurrentProgramScene"), {{"sceneName", name}});
}

QVariantList Obs::scenes() const {
    QVariantList list;
    for (const QString &name : m_scenes) {
        list << QVariantMap{{"name", name}, {"label", name}, {"current", name == m_scene}};
    }
    return list;
}
