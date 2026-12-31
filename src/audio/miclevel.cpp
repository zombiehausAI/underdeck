#include "audio/miclevel.h"

#include "audio/volume.h"

#include <algorithm>
#include <cmath>

namespace {
constexpr int kRate = 25;       // peaks a second
constexpr double kFall = 0.08;  // per peak, so the bar sinks rather than vanishes
}

MicLevel::MicLevel(Volume &volume, QObject *parent) : QObject(parent), m_volume(volume) {
    connect(&volume, &Volume::changed, this, &MicLevel::follow);
    connect(&volume, &Volume::serverChanged, this, &MicLevel::follow);
}

MicLevel::~MicLevel() {
    stop();
}

void MicLevel::watch(bool on) {
    m_watchers = std::max(0, m_watchers + (on ? 1 : -1));
    follow();
}

void MicLevel::stop() {
    if (m_stream) {
        pa_stream_set_read_callback(m_stream, nullptr, nullptr);
        pa_stream_disconnect(m_stream);
        pa_stream_unref(m_stream);
        m_stream = nullptr;
    }
    m_source.clear();
}

void MicLevel::follow() {
    pa_context *context = m_volume.context();
    const bool wanted = m_watchers && m_volume.micReady() && context && pa_context_get_state(context) == PA_CONTEXT_READY;
    if (wanted && m_stream && m_source == m_volume.sourceName() && pa_stream_get_state(m_stream) != PA_STREAM_FAILED) {
        return;
    }
    stop();
    if (!wanted) {
        if (m_level > 0) {
            m_level = 0;
            emit changed();
        }
        return;
    }
    m_source = m_volume.sourceName();
    const pa_sample_spec spec{PA_SAMPLE_FLOAT32NE, kRate, 1};
    m_stream = pa_stream_new(context, "Microphone level", &spec, nullptr);
    pa_stream_set_read_callback(m_stream, &MicLevel::onRead, this);
    pa_buffer_attr buffer{uint32_t(-1), uint32_t(-1), uint32_t(-1), uint32_t(-1), sizeof(float)};
    pa_stream_connect_record(m_stream, m_source.toUtf8(), &buffer,
                             pa_stream_flags_t(PA_STREAM_PEAK_DETECT | PA_STREAM_ADJUST_LATENCY));
}

void MicLevel::onRead(pa_stream *stream, size_t, void *self) {
    auto *mic = static_cast<MicLevel *>(self);
    const void *data = nullptr;
    size_t bytes = 0;
    while (pa_stream_readable_size(stream) > 0 && pa_stream_peek(stream, &data, &bytes) == 0 && bytes) {
        if (data) {
            const auto *samples = static_cast<const float *>(data);
            for (size_t i = 0; i < bytes / sizeof(float); ++i) {
                // The square root gives quiet speech a bar worth seeing.
                const double peak = std::sqrt(std::min(1.0, std::abs(double(samples[i]))));
                mic->m_level = std::max(peak, mic->m_level - kFall);
            }
        }
        pa_stream_drop(stream);
    }
    emit mic->changed();
}
