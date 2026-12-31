#pragma once

#include <QJsonObject>
#include <QObject>
#include <QTimer>
#include <QVariantList>
#include <QWebSocket>

// OBS Studio, through the WebSocket server built into it. The port and password are read
// from OBS's own settings, so there is nothing to type.
class Obs : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool connected READ connected NOTIFY changed)
    Q_PROPERTY(bool recording READ recording NOTIFY changed)
    Q_PROPERTY(bool streaming READ streaming NOTIFY changed)
    Q_PROPERTY(QString scene READ scene NOTIFY changed)
    Q_PROPERTY(QVariantList scenes READ scenes NOTIFY changed) // each: name, label, current
    Q_PROPERTY(QString help READ help NOTIFY changed)          // what stands in the way, if anything
    Q_PROPERTY(bool replaying READ replaying NOTIFY changed)   // the replay buffer is running
    Q_PROPERTY(int replaySeconds READ replaySeconds NOTIFY changed) // what it was asked to keep
    Q_PROPERTY(bool saved READ saved NOTIFY changed)           // a clip was just written
    Q_PROPERTY(bool paused READ paused NOTIFY changed)         // recording, but paused
    Q_PROPERTY(bool virtualCam READ virtualCam NOTIFY changed)

public:
    // configs are the places OBS may keep its WebSocket settings; the first that exists counts.
    explicit Obs(QStringList configs, QObject *parent = nullptr);
    ~Obs() override;

    bool connected() const { return m_connected; }
    bool recording() const { return m_recording; }
    bool streaming() const { return m_streaming; }
    QString scene() const { return m_scene; }
    QVariantList scenes() const;
    QString help() const { return m_help; }
    bool replaying() const { return m_replaying; }
    int replaySeconds() const;
    bool saved() const { return m_saved.isActive(); }
    bool paused() const { return m_paused; }
    bool virtualCam() const { return m_virtualCam; }

    // Keeps the last so many seconds, now and whenever OBS is started again. 0 turns it off.
    Q_INVOKABLE void keepReplay(int seconds);
    Q_INVOKABLE void saveClip() { request(QStringLiteral("SaveReplayBuffer")); }

    Q_INVOKABLE void toggleRecord() { request(QStringLiteral("ToggleRecord")); }
    Q_INVOKABLE void toggleStream() { request(QStringLiteral("ToggleStream")); }
    Q_INVOKABLE void togglePause() { request(QStringLiteral("ToggleRecordPause")); }
    Q_INVOKABLE void toggleVirtualCam() { request(QStringLiteral("ToggleVirtualCam")); }
    Q_INVOKABLE void setScene(const QString &name);

    void connectNow(); // otherwise tried every few seconds

    // For the other parts of the OBS support. The id comes back with the answer.
    void request(const QString &type, const QJsonObject &data = {}, const QString &id = {});
    // Audio levels arrive twenty times a second, so only ask while they are on screen.
    void listenToLevels(bool on);

signals:
    void changed();
    void identified();
    void lost();
    // Successful answers carry their request's id; events carry none.
    void message(const QString &type, const QJsonObject &data, const QString &id);
    void refused(const QString &type, const QString &why, const QString &id);

private:
    void read(const QString &text);
    void send(int op, const QJsonObject &data);
    void answer(const QString &type, const QJsonObject &data);
    void setHelp(const QString &help);

    QStringList m_configs;
    QWebSocket m_socket;
    QTimer m_retry, m_saved;
    QString m_password, m_scene, m_help;
    QStringList m_scenes;
    bool m_connected = false, m_recording = false, m_streaming = false;
    bool m_replaying = false, m_paused = false, m_virtualCam = false;
    bool m_replayReady = false; // OBS has its replay buffer switched on in its settings
    bool m_restart = false;     // start the buffer again once it has stopped, at its new length
};
