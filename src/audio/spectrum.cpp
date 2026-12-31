#include "audio/spectrum.h"

#include "audio/bands.h"
#include "audio/volume.h"

#include <algorithm>

namespace {
constexpr int kRate = 44100, kWindow = 2048, kBands = 24;
constexpr double kFall = 0.07; // per frame, so a bar sinks rather than vanishes
}

Spectrum::Spectrum(Volume &volume, QObject *parent) : QObject(parent), m_volume(volume) {
    connect(&volume, &Volume::changed, this, &Spectrum::follow);
    connect(&volume, &Volume::serverChanged, this, &Spectrum::follow);
}

Spectrum::~Spectrum() {
    stop();
}

void Spectrum::watch(bool on) {
    m_watchers = std::max(0, m_watchers + (on ? 1 : -1));
    follow();
}

void Spectrum::stop() {
    if (m_stream) {
        pa_stream_set_read_callback(m_stream, nullptr, nullptr);
        pa_stream_disconnect(m_stream);
        pa_stream_unref(m_stream);
        m_stream = nullptr;
    }
    m_sink.clear();
    m_samples.clear();
}

void Spectrum::follow() {
    pa_context *context = m_volume.context();
    const bool wanted = m_watchers && m_volume.ready() && context && pa_context_get_state(context) == PA_CONTEXT_READY;
    if (wanted && m_stream && m_sink == m_volume.sinkName() && pa_stream_get_state(m_stream) != PA_STREAM_FAILED) {
        return;
    }
    stop();
    if (!wanted) {
        if (!m_levels.isEmpty()) {
            m_levels.clear();
            emit changed();
        }
        return;
    }
    m_sink = m_volume.sinkName();
    const pa_sample_spec spec{PA_SAMPLE_FLOAT32NE, kRate, 1};
    pa_proplist *properties = pa_proplist_new();
    pa_proplist_sets(properties, "stream.monitor", "true"); // not a microphone being used
    m_stream = pa_stream_new_with_proplist(context, "Visualiser", &spec, nullptr, properties);
    pa_proplist_free(properties);
    pa_stream_set_read_callback(m_stream, &Spectrum::onRead, this);
    pa_buffer_attr buffer{uint32_t(-1), uint32_t(-1), uint32_t(-1), uint32_t(-1), kRate / 30 * sizeof(float)};
    // A monitor is what an output is playing, not anything the microphone hears.
    pa_stream_connect_record(m_stream, (m_sink + ".monitor").toUtf8(), &buffer, PA_STREAM_ADJUST_LATENCY);
}

void Spectrum::onRead(pa_stream *stream, size_t, void *self) {
    auto *spectrum = static_cast<Spectrum *>(self);
    const void *data = nullptr;
    size_t bytes = 0;
    bool fresh = false;
    while (pa_stream_readable_size(stream) > 0 && pa_stream_peek(stream, &data, &bytes) == 0 && bytes) {
        if (data) {
            const auto *samples = static_cast<const float *>(data);
            spectrum->m_samples.insert(spectrum->m_samples.end(), samples, samples + bytes / sizeof(float));
            fresh = true;
        }
        pa_stream_drop(stream);
    }
    std::vector<float> &held = spectrum->m_samples;
    if (!fresh || held.size() < kWindow) {
        return;
    }
    held.erase(held.begin(), held.end() - kWindow);
    QList<double> now = bandLevels(held, kRate, kBands);
    for (qsizetype i = 0; i < now.size() && i < spectrum->m_levels.size(); ++i) {
        now[i] = std::max(now[i], spectrum->m_levels[i] - kFall);
    }
    spectrum->m_levels = now;
    emit spectrum->changed();
}
