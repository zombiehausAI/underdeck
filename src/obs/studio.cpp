#include "obs/studio.h"

#include "obs/obs.h"

#include <QJsonArray>

namespace {
QStringList names(const QJsonValue &list, const char *key = nullptr) {
    QStringList out;
    for (const QJsonValue &item : list.toArray()) {
        out << (key ? item.toObject().value(QLatin1String(key)).toString() : item.toString());
    }
    return out;
}
}

ObsStudio::ObsStudio(Obs &obs, QObject *parent) : QObject(parent), m_obs(obs) {
    m_timer.setInterval(500);
    connect(&m_timer, &QTimer::timeout, this, &ObsStudio::tick);
    connect(&obs, &Obs::identified, this, &ObsStudio::load);
    connect(&obs, &Obs::lost, this, &ObsStudio::clear);
    connect(&obs, &Obs::message, this, &ObsStudio::read);
    // The program scene is followed by Obs itself.
    connect(&obs, &Obs::changed, this, [this] {
        if (shownScene() != m_listed) {
            listSources();
        }
    });
}

void ObsStudio::setWatching(bool watching) {
    if (watching == m_watching) {
        return;
    }
    m_watching = watching;
    emit watchingChanged();
    if (watching) {
        load();
    } else {
        m_timer.stop();
    }
}

void ObsStudio::load() {
    if (!m_watching || !m_obs.connected()) {
        return;
    }
    for (const char *type : {"GetStudioModeEnabled", "GetSceneTransitionList", "GetProfileList",
                             "GetSceneCollectionList"}) {
        m_obs.request(QLatin1String(type));
    }
    listSources();
    m_ticks = 0;
    m_timer.start();
    tick();
}

void ObsStudio::clear() {
    m_timer.stop();
    m_studio = false;
    m_picture.clear();
    m_previewPicture.clear();
    m_preview.clear();
    m_listed.clear();
    m_transitions.clear();
    m_profiles.clear();
    m_collections.clear();
    m_transition = m_profile = m_collection = QString();
    m_sources.clear();
    m_stats.clear();
    emit changed();
    emit sourcesChanged();
    emit pictureChanged();
    emit statsChanged();
}

QString ObsStudio::shownScene() const {
    return m_studio && !m_preview.isEmpty() ? m_preview : m_obs.scene();
}

void ObsStudio::listSources() {
    const QString scene = shownScene();
    if (!m_watching || scene.isEmpty()) {
        return;
    }
    m_listed = scene;
    m_obs.request(QStringLiteral("GetSceneItemList"), {{"sceneName", scene}}, "items\n" + scene);
}

void ObsStudio::tick() {
    const auto look = [this](const QString &scene, const QString &id) {
        if (!scene.isEmpty()) {
            m_obs.request(QStringLiteral("GetSourceScreenshot"),
                          {{"sourceName", scene}, {"imageFormat", "jpg"}, {"imageWidth", 640},
                           {"imageCompressionQuality", 70}}, id);
        }
    };
    look(m_obs.scene(), QStringLiteral("program"));
    if (m_studio) {
        look(m_preview, QStringLiteral("preview"));
    }
    if (m_ticks++ % 2 == 0) {
        for (const char *type : {"GetStats", "GetRecordStatus", "GetStreamStatus"}) {
            m_obs.request(QLatin1String(type));
        }
    }
}

void ObsStudio::read(const QString &type, const QJsonObject &data, const QString &id) {
    if (type == u"GetSourceScreenshot") {
        (id == u"preview" ? m_previewPicture : m_picture) = data.value("imageData").toString();
        emit pictureChanged();
    } else if (type == u"GetSceneItemList") {
        if (id != "items\n" + m_listed) {
            return; // an answer about a scene since left
        }
        m_sources.clear();
        // Bottom first, like the scenes.
        for (const QJsonValue &value : data.value("sceneItems").toArray()) {
            const QJsonObject item = value.toObject();
            m_sources.prepend(QVariantMap{{"id", item.value("sceneItemId").toInt()},
                                          {"name", item.value("sourceName").toString()},
                                          {"shown", item.value("sceneItemEnabled").toBool()}});
        }
        emit sourcesChanged();
    } else if (type == u"SceneItemEnableStateChanged" || type == u"SceneItemCreated"
               || type == u"SceneItemRemoved" || type == u"SceneItemListReindexed") {
        if (data.value("sceneName").toString() == m_listed) {
            listSources();
        }
    } else if (type == u"GetStudioModeEnabled" || type == u"StudioModeStateChanged") {
        m_studio = data.value("studioModeEnabled").toBool();
        m_preview.clear();
        m_previewPicture.clear();
        if (m_studio) {
            m_obs.request(QStringLiteral("GetCurrentPreviewScene"));
        }
        emit changed();
        emit pictureChanged();
        listSources();
    } else if (type == u"GetCurrentPreviewScene" || type == u"CurrentPreviewSceneChanged") {
        m_preview = data.value("sceneName").toString();
        emit changed();
        listSources();
    } else if (type == u"GetSceneTransitionList") {
        m_transitions = names(data.value("transitions"), "transitionName");
        m_transition = data.value("currentSceneTransitionName").toString();
        emit changed();
    } else if (type == u"CurrentSceneTransitionChanged") {
        m_transition = data.value("transitionName").toString();
        emit changed();
    } else if (type == u"GetProfileList") {
        m_profiles = names(data.value("profiles"));
        m_profile = data.value("currentProfileName").toString();
        emit changed();
    } else if (type == u"CurrentProfileChanged") {
        m_profile = data.value("profileName").toString();
        emit changed();
    } else if (type == u"GetSceneCollectionList") {
        m_collections = names(data.value("sceneCollections"));
        m_collection = data.value("currentSceneCollectionName").toString();
        emit changed();
    } else if (type == u"CurrentSceneCollectionChanged") {
        m_collection = data.value("sceneCollectionName").toString();
        m_listed.clear();
        emit changed();
        load();
    } else if (type == u"GetStats") {
        const double frames = data.value("outputTotalFrames").toDouble();
        m_stats["fps"] = data.value("activeFps").toDouble();
        m_stats["cpu"] = data.value("cpuUsage").toDouble();
        m_stats["dropped"] = frames > 0 ? 100 * data.value("outputSkippedFrames").toDouble() / frames : 0.0;
        m_stats["disk"] = data.value("availableDiskSpace").toDouble() / 1024; // OBS counts in MB
        emit statsChanged();
    } else if (type == u"GetRecordStatus" || type == u"GetStreamStatus") {
        // "01:02:03.456"; the fraction only flickers.
        m_stats[type == u"GetRecordStatus" ? "recorded" : "streamed"] =
            data.value("outputActive").toBool() ? data.value("outputTimecode").toString().section('.', 0, 0)
                                                : QString();
        emit statsChanged();
    }
}

void ObsStudio::pickScene(const QString &name) {
    if (m_studio) {
        m_obs.request(QStringLiteral("SetCurrentPreviewScene"), {{"sceneName", name}});
    } else {
        m_obs.setScene(name);
    }
}

void ObsStudio::showSource(int id, bool shown) {
    m_obs.request(QStringLiteral("SetSceneItemEnabled"),
                  {{"sceneName", m_listed}, {"sceneItemId", id}, {"sceneItemEnabled", shown}});
}

void ObsStudio::setStudioMode(bool on) {
    m_obs.request(QStringLiteral("SetStudioModeEnabled"), {{"studioModeEnabled", on}});
}

void ObsStudio::transitionNow() {
    m_obs.request(QStringLiteral("TriggerStudioModeTransition"));
}

void ObsStudio::setTransition(const QString &name) {
    m_obs.request(QStringLiteral("SetCurrentSceneTransition"), {{"transitionName", name}});
}

void ObsStudio::setProfile(const QString &name) {
    m_obs.request(QStringLiteral("SetCurrentProfile"), {{"profileName", name}});
}

void ObsStudio::setCollection(const QString &name) {
    m_obs.request(QStringLiteral("SetCurrentSceneCollection"), {{"sceneCollectionName", name}});
}

QVariantList ObsStudio::choices(const QStringList &names, const QString &current) {
    QVariantList list;
    for (const QString &name : names) {
        list << QVariantMap{{"name", name}, {"label", name}, {"current", name == current}};
    }
    return list;
}
