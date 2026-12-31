#include "audio/volume.h"

#include <algorithm>

namespace {
void release(pa_operation *operation) {
    if (operation) {
        pa_operation_unref(operation);
    }
}
}

Volume::Volume(QObject *parent) : QObject(parent), m_loop(pa_glib_mainloop_new(nullptr)) {
    // The sound server may restart; try again rather than losing the controls for good.
    m_retry.setSingleShot(true);
    m_retry.setInterval(3000);
    connect(&m_retry, &QTimer::timeout, this, &Volume::connectToServer);
    connectToServer();
}

Volume::~Volume() {
    disconnectFromServer();
    pa_glib_mainloop_free(m_loop);
}

void Volume::connectToServer() {
    disconnectFromServer();
    m_context = pa_context_new(pa_glib_mainloop_get_api(m_loop), "Underdeck");
    pa_context_set_state_callback(m_context, &Volume::onState, this);
    if (pa_context_connect(m_context, nullptr, PA_CONTEXT_NOFLAGS, nullptr) < 0) {
        m_retry.start();
    }
}

void Volume::disconnectFromServer() {
    if (m_context) {
        pa_context_set_state_callback(m_context, nullptr, nullptr);
        pa_context_disconnect(m_context);
        pa_context_unref(m_context);
        m_context = nullptr;
    }
}

void Volume::onState(pa_context *context, void *self) {
    auto *volume = static_cast<Volume *>(self);
    const pa_context_state_t state = pa_context_get_state(context);
    if (state == PA_CONTEXT_READY) {
        pa_context_set_subscribe_callback(context, &Volume::onEvent, self);
        release(pa_context_subscribe(context,
            pa_subscription_mask_t(PA_SUBSCRIPTION_MASK_SINK | PA_SUBSCRIPTION_MASK_SOURCE | PA_SUBSCRIPTION_MASK_SERVER
                | PA_SUBSCRIPTION_MASK_SINK_INPUT), nullptr, nullptr));
        volume->refresh();
        emit volume->serverChanged();
    } else if (state == PA_CONTEXT_FAILED || state == PA_CONTEXT_TERMINATED) {
        volume->m_current.clear();
        volume->m_source.clear();
        volume->m_inputs.clear();
        emit volume->changed();
        emit volume->serverChanged();
        volume->m_retry.start();
    }
}

void Volume::onEvent(pa_context *, pa_subscription_event_type_t, uint32_t, void *self) {
    auto *volume = static_cast<Volume *>(self);
    volume->refresh();
    emit volume->serverChanged();
}

void Volume::refresh() {
    release(pa_context_get_server_info(m_context, &Volume::onServer, this));
}

void Volume::onServer(pa_context *context, const pa_server_info *info, void *self) {
    auto *volume = static_cast<Volume *>(self);
    if (!info) {
        return;
    }
    volume->m_current = QString::fromUtf8(info->default_sink_name);
    volume->m_found.clear();
    release(pa_context_get_sink_info_list(context, &Volume::onSink, self));
    volume->m_foundInputs.clear();
    release(pa_context_get_source_info_list(context, &Volume::onInput, self));
    // Without a microphone the default source is an output's monitor, which is not one.
    const QString source = QString::fromUtf8(info->default_source_name);
    if (source.isEmpty() || source.endsWith(QLatin1String(".monitor"))) {
        volume->m_source.clear();
    } else {
        release(pa_context_get_source_info_by_name(context, source.toUtf8(), &Volume::onSource, self));
    }
}

void Volume::onSink(pa_context *, const pa_sink_info *info, int end, void *self) {
    auto *volume = static_cast<Volume *>(self);
    if (end || !info) {
        volume->m_outputs = volume->m_found;
        emit volume->changed();
        return;
    }
    const QString name = QString::fromUtf8(info->name);
    volume->m_found.append(QVariantMap{{QStringLiteral("name"), name},
                                       {QStringLiteral("label"), QString::fromUtf8(info->description)},
                                       {QStringLiteral("current"), name == volume->m_current}});
    if (name == volume->m_current) {
        volume->m_description = QString::fromUtf8(info->description);
        volume->m_channels = info->volume;
        volume->m_level = double(pa_cvolume_max(&info->volume)) / PA_VOLUME_NORM;
        volume->m_muted = info->mute;
    }
}

void Volume::onSource(pa_context *, const pa_source_info *info, int end, void *self) {
    auto *volume = static_cast<Volume *>(self);
    if (end || !info) {
        return;
    }
    volume->m_source = QString::fromUtf8(info->name);
    volume->m_micMuted = info->mute;
    volume->m_micDescription = QString::fromUtf8(info->description);
    emit volume->changed();
}

void Volume::onInput(pa_context *, const pa_source_info *info, int end, void *self) {
    auto *volume = static_cast<Volume *>(self);
    if (end || !info) {
        volume->m_inputs = volume->m_foundInputs;
        emit volume->changed();
        return;
    }
    if (info->monitor_of_sink != PA_INVALID_INDEX) {
        return; // what an output plays, not a microphone
    }
    const QString name = QString::fromUtf8(info->name);
    volume->m_foundInputs.append(QVariantMap{{QStringLiteral("name"), name},
                                             {QStringLiteral("label"), QString::fromUtf8(info->description)},
                                             {QStringLiteral("current"), name == volume->m_source}});
}

void Volume::setInput(const QString &name) {
    if (m_context && name != m_source) {
        release(pa_context_set_default_source(m_context, name.toUtf8(), nullptr, nullptr));
    }
}

void Volume::toggleMic() {
    if (!micReady()) {
        return;
    }
    m_micMuted = !m_micMuted;
    release(pa_context_set_source_mute_by_name(m_context, m_source.toUtf8(), m_micMuted, nullptr, nullptr));
    emit changed();
}

void Volume::setLevel(double level) {
    if (!ready()) {
        return;
    }
    // Scaling keeps the balance between channels. Never above 100 %.
    m_level = std::clamp(level, 0.0, 1.0);
    pa_cvolume_scale(&m_channels, pa_volume_t(m_level * PA_VOLUME_NORM));
    release(pa_context_set_sink_volume_by_name(m_context, m_current.toUtf8(), &m_channels, nullptr, nullptr));
    if (m_muted) {
        toggleMute();
    }
    emit changed();
}

void Volume::toggleMute() {
    if (!ready()) {
        return;
    }
    m_muted = !m_muted;
    release(pa_context_set_sink_mute_by_name(m_context, m_current.toUtf8(), m_muted, nullptr, nullptr));
    emit changed();
}

void Volume::setOutput(const QString &name) {
    if (ready() && name != m_current) {
        release(pa_context_set_default_sink(m_context, name.toUtf8(), nullptr, nullptr));
    }
}
