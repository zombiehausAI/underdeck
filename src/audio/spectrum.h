#pragma once

#include <QList>
#include <QObject>
#include <pulse/pulseaudio.h>
#include <vector>

class Volume;

// The music as moving levels and a waveform, taken from what is going to the speakers. Listens only while a
// tile is showing it.
class Spectrum : public QObject {
    Q_OBJECT
    Q_PROPERTY(QList<double> levels READ levels NOTIFY changed) // low to high, 0 to 1
    Q_PROPERTY(QList<double> wave READ wave NOTIFY changed)     // -1 to 1, along time

public:
    explicit Spectrum(Volume &volume, QObject *parent = nullptr);
    ~Spectrum() override;

    QList<double> levels() const { return m_levels; }
    QList<double> wave() const { return m_wave; }
    Q_INVOKABLE void watch(bool on); // counted, so that tiles can come and go

signals:
    void changed();

private:
    static void onRead(pa_stream *stream, size_t bytes, void *self);
    void follow(); // listens to the current output, or stops
    void stop();

    Volume &m_volume;
    pa_stream *m_stream = nullptr;
    QString m_sink;
    std::vector<float> m_samples;
    QList<double> m_levels, m_wave;
    int m_watchers = 0;
};
