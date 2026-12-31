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

    // Keeps the last so many seconds, now and whenever OBS is started again. 0 turns it off.
    Q_INVOKABLE void keepReplay(int seconds);
    Q_INVOKABLE void saveClip() { request(QStringLiteral("SaveReplayBuffer")); }

    Q_INVOKABLE void toggleRecord() { request(QStringLiteral("ToggleRecord")); }
    Q_INVOKABLE void toggleStream() { request(QStringLiteral("ToggleStream")); }
    Q_INVOKABLE void setScene(const QString &name);

    void connectNow(); // otherwise tried every few seconds

signals:
    void changed();

private:
    void read(const QString &text);
    void request(const QString &type, const QJsonObject &data = {});
    void answer(const QString &type, const QJsonObject &data);
    void setHelp(const QString &help);

    QStringList m_configs;
    QWebSocket m_socket;
    QTimer m_retry, m_saved;
    QString m_password, m_scene, m_help;
    QStringList m_scenes;
    bool m_connected = false, m_recording = false, m_streaming = false;
    bool m_replaying = false;
    bool m_replayReady = false; // OBS has its replay buffer switched on in its settings
    bool m_restart = false;     // start the buffer again once it has stopped, at its new length
};
