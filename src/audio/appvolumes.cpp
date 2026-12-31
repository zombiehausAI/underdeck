#include "audio/appvolumes.h"

#include "audio/volume.h"

#include <algorithm>

namespace {
void release(pa_operation *operation) {
    if (operation) {
        pa_operation_unref(operation);
    }
}
}

AppVolumes::AppVolumes(Volume &volume, QObject *parent) : QObject(parent), m_volume(volume) {
    connect(&volume, &Volume::serverChanged, this, &AppVolumes::refresh);
    refresh();
}

AppVolumes::~AppVolumes() {
    if (m_listing) {
        pa_operation_cancel(m_listing); // its answer must not arrive after this is gone
        pa_operation_unref(m_listing);
    }
}

void AppVolumes::refresh() {
    pa_context *context = m_volume.context();
    if (m_listing && pa_operation_get_state(m_listing) == PA_OPERATION_RUNNING) {
        m_again = true;
        return;
    }
    release(m_listing);
    m_listing = nullptr;
    m_found.clear();
    if (!context || pa_context_get_state(context) != PA_CONTEXT_READY) {
        m_streams.clear();
        publish();
        return;
    }
    m_listing = pa_context_get_sink_input_info_list(context, &AppVolumes::onStream, this);
}

void AppVolumes::onStream(pa_context *, const pa_sink_input_info *info, int end, void *self) {
    auto *apps = static_cast<AppVolumes *>(self);
    if (end || !info) {
        apps->m_streams = apps->m_found;
        apps->publish();
        release(apps->m_listing);
        apps->m_listing = nullptr;
        if (apps->m_again) {
            apps->m_again = false;
            apps->refresh();
        }
        return;
    }
    const char *app = pa_proplist_gets(info->proplist, PA_PROP_APPLICATION_NAME);
    const char *role = pa_proplist_gets(info->proplist, PA_PROP_MEDIA_ROLE);
    // The clicks and pings of the desktop come and go too fast to adjust.
    if (!info->has_volume || !info->volume_writable || (role && qstrcmp(role, "event") == 0)) {
        return;
    }
    apps->m_found.append({info->index, programName(QString::fromUtf8(app ? app : info->name)),
                          double(pa_cvolume_max(&info->volume)) / PA_VOLUME_NORM, info->mute != 0,
                          info->volume.channels});
}

void AppVolumes::publish() {
    const QStringList names = programNames(m_streams);
    const QVariantMap state = programStates(m_streams);
    // State first, so that a new strip finds its own when it appears.
    const bool moved = state != m_state, listed = names != m_names;
    m_state = state;
    m_names = names;
    if (moved) {
        emit stateChanged();
    }
    if (listed) {
        emit namesChanged();
    }
}

void AppVolumes::setLevel(const QString &name, double level) {
    for (Stream &stream : m_streams) {
        if (stream.app != name) {
            continue;
        }
        stream.level = std::clamp(level, 0.0, 1.0);
        pa_cvolume volume;
        pa_cvolume_set(&volume, stream.channels, pa_volume_t(stream.level * PA_VOLUME_NORM));
        release(pa_context_set_sink_input_volume(m_volume.context(), stream.index, &volume, nullptr, nullptr));
        if (stream.muted) {
            stream.muted = false;
            release(pa_context_set_sink_input_mute(m_volume.context(), stream.index, 0, nullptr, nullptr));
        }
    }
    publish();
}

void AppVolumes::toggleMute(const QString &name) {
    const bool mute = !m_state.value(name).toMap().value("muted").toBool();
    for (Stream &stream : m_streams) {
        if (stream.app == name) {
            stream.muted = mute;
            release(pa_context_set_sink_input_mute(m_volume.context(), stream.index, mute, nullptr, nullptr));
        }
    }
    publish();
}
