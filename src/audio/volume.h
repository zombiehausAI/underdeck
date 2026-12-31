#pragma once

#include <QObject>
#include <QTimer>
#include <QVariantList>
#include <pulse/glib-mainloop.h>
#include <pulse/pulseaudio.h>

// The system's volume, mute and output device, through PipeWire's PulseAudio interface.
class Volume : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool ready READ ready NOTIFY changed)
    Q_PROPERTY(double level READ level NOTIFY changed)
    Q_PROPERTY(bool muted READ muted NOTIFY changed)
    Q_PROPERTY(QString output READ output NOTIFY changed)
    Q_PROPERTY(QVariantList outputs READ outputs NOTIFY changed)
    Q_PROPERTY(bool micReady READ micReady NOTIFY changed)
    Q_PROPERTY(bool micMuted READ micMuted NOTIFY changed)
    Q_PROPERTY(QVariantList inputs READ inputs NOTIFY changed)
    Q_PROPERTY(QString input READ input NOTIFY changed)

public:
    explicit Volume(QObject *parent = nullptr);
    ~Volume() override;

    bool ready() const { return !m_current.isEmpty(); }
    double level() const { return m_level; } // 0 to 1
    bool muted() const { return m_muted; }
    QString output() const { return m_description; }

    QVariantList outputs() const { return m_outputs; } // each: name, label, current

    bool micReady() const { return !m_source.isEmpty(); }
    bool micMuted() const { return m_micMuted; }

    QVariantList inputs() const { return m_inputs; } // microphones: name, label, current
    QString input() const { return micReady() ? m_micDescription : QString(); }
    Q_INVOKABLE void setInput(const QString &name);
    QString sourceName() const { return m_source; }

    Q_INVOKABLE void toggleMic(); // the default microphone
    Q_INVOKABLE void setLevel(double level);
    Q_INVOKABLE void toggleMute();
    Q_INVOKABLE void setOutput(const QString &name);

    QString sinkName() const { return m_current; }
    pa_context *context() const { return m_context; } // for the other parts of the audio support

signals:
    void changed();
    void serverChanged(); // connected, lost, or something there is different

private:
    static void onState(pa_context *context, void *self);
    static void onEvent(pa_context *context, pa_subscription_event_type_t, uint32_t, void *self);
    static void onSink(pa_context *context, const pa_sink_info *info, int end, void *self);
    static void onSource(pa_context *context, const pa_source_info *info, int end, void *self);
    static void onInput(pa_context *context, const pa_source_info *info, int end, void *self);
    static void onServer(pa_context *context, const pa_server_info *info, void *self);
    void connectToServer();
    void disconnectFromServer();
    void refresh();

    pa_glib_mainloop *m_loop = nullptr;
    pa_context *m_context = nullptr;
    QTimer m_retry;
    QVariantList m_outputs, m_found;
    QString m_current, m_description;
    pa_cvolume m_channels{};
    double m_level = 0;
    bool m_muted = false;
    QString m_source, m_micDescription;
    QVariantList m_inputs, m_foundInputs;
    bool m_micMuted = false;
};
