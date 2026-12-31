#include "obs/obs.h"

#include <QCryptographicHash>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSettings>
#include <QUrl>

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
    m_saved.setSingleShot(true);
    m_saved.setInterval(2500);
    connect(&m_saved, &QTimer::timeout, this, &Obs::changed);
    connect(&m_socket, &QWebSocket::textMessageReceived, this, &Obs::read);
    connect(&m_socket, &QWebSocket::disconnected, this, [this] {
        m_connected = m_recording = m_streaming = false;
        m_replaying = m_replayReady = m_restart = false;
        m_scenes.clear();
        m_scene.clear();
        emit changed();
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
    const QJsonObject message = QJsonDocument::fromJson(text.toUtf8()).object();
    const int op = message.value("op").toInt(-1);
    const QJsonObject data = message.value("d").toObject();
    if (op == 0) { // Hello
        QJsonObject identify{{"rpcVersion", 1}};
        const QJsonObject challenge = data.value("authentication").toObject();
        if (!challenge.isEmpty()) {
            const QString secret = hashed(m_password + challenge.value("salt").toString());
            identify.insert("authentication", hashed(secret + challenge.value("challenge").toString()));
        }
        m_socket.sendTextMessage(QString::fromUtf8(
            QJsonDocument(QJsonObject{{"op", 1}, {"d", identify}}).toJson(QJsonDocument::Compact)));
    } else if (op == 2) { // Identified
        m_connected = true;
        m_retry.stop();
        emit changed();
        for (const char *type : {"GetSceneList", "GetRecordStatus", "GetStreamStatus", "GetReplayBufferStatus"}) {
            request(QLatin1String(type));
        }
    } else if (op == 5) { // Event
        answer(data.value("eventType").toString(), data.value("eventData").toObject());
    } else if (op == 7 && data.value("requestStatus").toObject().value("result").toBool(true)) { // Response
        answer(data.value("requestType").toString(), data.value("responseData").toObject());
    }
}

void Obs::answer(const QString &type, const QJsonObject &data) {
    if (type == u"GetSceneList" || type == u"SceneListChanged") {
        m_scenes.clear();
        // OBS lists them from the bottom of its own list upwards.
        for (const QJsonValue &scene : data.value("scenes").toArray()) {
            m_scenes.prepend(scene.toObject().value("sceneName").toString());
        }
        m_scene = data.value("currentProgramSceneName").toString(m_scene);
    } else if (type == u"CurrentProgramSceneChanged") {
        m_scene = data.value("sceneName").toString();
    } else if (type == u"GetRecordStatus" || type == u"RecordStateChanged") {
        m_recording = data.value("outputActive").toBool();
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
    } else {
        return;
    }
    emit changed();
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

void Obs::request(const QString &type, const QJsonObject &data) {
    if (m_connected) {
        const QJsonObject body{{"requestType", type}, {"requestId", type}, {"requestData", data}};
        m_socket.sendTextMessage(QString::fromUtf8(
            QJsonDocument(QJsonObject{{"op", 6}, {"d", body}}).toJson(QJsonDocument::Compact)));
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
