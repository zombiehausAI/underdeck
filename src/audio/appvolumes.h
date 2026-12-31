#pragma once

#include "audio/streams.h"

#include <QObject>
#include <pulse/pulseaudio.h>

class Volume;

// A volume for every program that is making sound. A program with several streams, such as a
// browser, has one fader that moves them all.
class AppVolumes : public QObject {
    Q_OBJECT
    Q_PROPERTY(QStringList names READ names NOTIFY namesChanged)
    Q_PROPERTY(QVariantMap state READ state NOTIFY stateChanged) // name: level, muted

public:
    explicit AppVolumes(Volume &volume, QObject *parent = nullptr);
    ~AppVolumes() override;

    QStringList names() const { return m_names; }
    QVariantMap state() const { return m_state; }

    Q_INVOKABLE void setLevel(const QString &name, double level); // 0 to 1
    Q_INVOKABLE void toggleMute(const QString &name);

signals:
    void namesChanged();
    void stateChanged();

private:
    static void onStream(pa_context *context, const pa_sink_input_info *info, int end, void *self);
    void refresh();
    void publish();

    Volume &m_volume;
    QList<Stream> m_streams, m_found;
    pa_operation *m_listing = nullptr;
    bool m_again = false; // something changed while a list was on its way
    QStringList m_names;
    QVariantMap m_state;
};
