#pragma once

#include <QObject>
#include <pulse/pulseaudio.h>

class Volume;

// How loud the microphone is. Listens only while something shows it, since the desktop
// marks the microphone as in use for as long.
class MicLevel : public QObject {
    Q_OBJECT
    Q_PROPERTY(double level READ level NOTIFY changed) // 0 to 1

public:
    explicit MicLevel(Volume &volume, QObject *parent = nullptr);
    ~MicLevel() override;

    double level() const { return m_level; }
    Q_INVOKABLE void watch(bool on); // counted

signals:
    void changed();

private:
    static void onRead(pa_stream *stream, size_t bytes, void *self);
    void follow(); // listens to the current microphone, or stops
    void stop();

    Volume &m_volume;
    pa_stream *m_stream = nullptr;
    QString m_source;
    double m_level = 0;
    int m_watchers = 0;
};
