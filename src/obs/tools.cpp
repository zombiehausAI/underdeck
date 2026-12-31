#include "obs/tools.h"

#include "obs/obs.h"

#include <QDateTime>
#include <QJsonArray>
#include <QStandardPaths>

namespace {
const QString kMonitor[] = {QStringLiteral("OBS_MONITORING_TYPE_NONE"),
                            QStringLiteral("OBS_MONITORING_TYPE_MONITOR_ONLY"),
                            QStringLiteral("OBS_MONITORING_TYPE_MONITOR_AND_OUTPUT")};
// What was asked, so that an answer can be told from those meant for the other parts.
const QString kTag = QStringLiteral("tool\n");
}

ObsTools::ObsTools(Obs &obs, QObject *parent) : QObject(parent), m_obs(obs) {
    // Several things changing at once are read once.
    m_again.setSingleShot(true);
    m_again.setInterval(400);
    connect(&m_again, &QTimer::timeout, this, &ObsTools::load);
    m_note.setSingleShot(true);
    m_note.setInterval(4000);
    connect(&m_note, &QTimer::timeout, this, &ObsTools::noteChanged);
    connect(&obs, &Obs::identified, this, &ObsTools::load);
    connect(&obs, &Obs::lost, this, &ObsTools::clear);
    connect(&obs, &Obs::message, this, &ObsTools::read);
    connect(&obs, &Obs::refused, this, [this](const QString &, const QString &why, const QString &id) {
        // Asking a picture how loud it is gets a "no" that nobody needs to hear.
        if (id == QLatin1String("do")) {
            tell(why.isEmpty() ? QStringLiteral("OBS could not do that") : why);
        }
    });
}

void ObsTools::setWatching(bool watching) {
    if (watching != m_watching) {
        m_watching = watching;
        emit watchingChanged();
        load();
    }
}

void ObsTools::load() {
    if (m_watching && m_obs.connected()) {
        for (const char *type : {"GetInputList", "GetSceneList", "GetCurrentSceneTransition"}) {
            m_obs.request(QLatin1String(type), {}, kTag);
        }
    }
}

void ObsTools::clear() {
    m_again.stop();
    m_names.clear();
    m_browsers.clear();
    m_sources.clear();
    m_transitionTime = 0;
    emit changed();
}

void ObsTools::ask(const char *type, const QString &source) {
    const bool filters = qstrcmp(type, "GetSourceFilterList") == 0;
    m_obs.request(QLatin1String(type), {{filters ? "sourceName" : "inputName", source}}, kTag + source);
}

void ObsTools::read(const QString &type, const QJsonObject &data, const QString &id) {
    if (id.isEmpty()) { // an event
        if (type.startsWith(u"SourceFilter") || type == u"InputCreated" || type == u"InputRemoved"
            || type == u"InputNameChanged" || type.startsWith(u"MediaInput") || type == u"SceneNameChanged"
            || type == u"InputAudioMonitorTypeChanged" || type == u"InputAudioSyncOffsetChanged"
            || type == u"InputSettingsChanged" || type == u"CurrentSceneTransitionDurationChanged"
            || type == u"CurrentSceneTransitionChanged") {
            m_again.start();
        }
        return;
    }
    if (!id.startsWith(kTag)) {
        return;
    }
    const QString source = id.mid(kTag.size());
    if (type == u"GetInputList") {
        m_browsers.clear();
        for (const QJsonValue &one : data.value("inputs").toArray()) {
            const QString name = one.toObject().value("inputName").toString();
            const QString kind = one.toObject().value("unversionedInputKind").toString();
            if (!m_names.contains(name)) {
                m_names << name;
            }
            m_sources[name].kind = kind;
            ask("GetSourceFilterList", name);
            ask("GetInputAudioMonitorType", name);
            if (kind == u"ffmpeg_source" || kind == u"vlc_source") {
                ask("GetMediaInputStatus", name);
            } else if (kind.startsWith(u"text_")) {
                ask("GetInputSettings", name);
            } else if (kind == u"browser_source") {
                m_browsers << name;
            }
        }
    } else if (type == u"GetSceneList") {
        for (const QJsonValue &one : data.value("scenes").toArray()) {
            const QString name = one.toObject().value("sceneName").toString();
            if (!m_names.contains(name)) {
                m_names << name;
            }
            m_sources[name].kind = QStringLiteral("scene");
            ask("GetSourceFilterList", name);
        }
    } else if (type == u"GetSourceFilterList") {
        Source &into = m_sources[source];
        into.filterNames.clear();
        into.filterOn.clear();
        for (const QJsonValue &one : data.value("filters").toArray()) {
            const QString name = one.toObject().value("filterName").toString();
            into.filterNames << name;
            into.filterOn.insert(name, one.toObject().value("filterEnabled").toBool());
        }
    } else if (type == u"GetInputAudioMonitorType") {
        const auto found = std::find(std::begin(kMonitor), std::end(kMonitor), data.value("monitorType").toString());
        m_sources[source].monitor = found == std::end(kMonitor) ? 0 : int(found - std::begin(kMonitor));
        ask("GetInputAudioSyncOffset", source);
    } else if (type == u"GetInputAudioSyncOffset") {
        m_sources[source].offset = data.value("inputAudioSyncOffset").toInt();
    } else if (type == u"GetMediaInputStatus") {
        m_sources[source].playing = data.value("mediaState").toString() == u"OBS_MEDIA_STATE_PLAYING";
    } else if (type == u"GetInputSettings") {
        m_sources[source].text = data.value("inputSettings").toObject().value("text").toString();
    } else if (type == u"GetCurrentSceneTransition") {
        m_transitionTime = data.value("transitionDuration").toInt();
    }
    emit changed();
}

QVariantList ObsTools::filters() const {
    QVariantList out;
    for (const QString &name : m_names) {
        const Source source = m_sources.value(name);
        for (const QString &filter : source.filterNames) {
            out << QVariantMap{{"source", name}, {"name", filter}, {"on", source.filterOn.value(filter)}};
        }
    }
    return out;
}

QVariantList ObsTools::media() const {
    QVariantList out;
    for (const QString &name : m_names) {
        const Source source = m_sources.value(name);
        if (source.kind == u"ffmpeg_source" || source.kind == u"vlc_source") {
            out << QVariantMap{{"name", name}, {"playing", source.playing}};
        }
    }
    return out;
}

QVariantList ObsTools::texts() const {
    QVariantList out;
    for (const QString &name : m_names) {
        if (m_sources.value(name).kind.startsWith(u"text_")) {
            out << QVariantMap{{"name", name}, {"text", m_sources.value(name).text}};
        }
    }
    return out;
}

QVariantList ObsTools::sounds() const {
    QVariantList out;
    for (const QString &name : m_names) {
        const Source source = m_sources.value(name);
        if (source.monitor >= 0) {
            out << QVariantMap{{"name", name}, {"monitor", source.monitor}, {"offset", source.offset}};
        }
    }
    return out;
}

void ObsTools::tell(const QString &text) {
    m_noteText = text;
    m_note.start();
    emit noteChanged();
}

void ObsTools::setFilter(const QString &source, const QString &name, bool on) {
    m_obs.request("SetSourceFilterEnabled",
                  {{"sourceName", source}, {"filterName", name}, {"filterEnabled", on}}, "do");
}

void ObsTools::control(const QString &name, const QString &what) {
    m_obs.request("TriggerMediaInputAction",
                  {{"inputName", name}, {"mediaAction", "OBS_WEBSOCKET_MEDIA_INPUT_ACTION_" + what}}, "do");
}

void ObsTools::setText(const QString &name, const QString &text) {
    m_obs.request("SetInputSettings", {{"inputName", name}, {"inputSettings", QJsonObject{{"text", text}}}}, "do");
    m_again.start();
}

void ObsTools::reload(const QString &name) {
    m_obs.request("PressInputPropertiesButton", {{"inputName", name}, {"propertyName", "refreshnocache"}}, "do");
    tell(QStringLiteral("Reloading %1").arg(name));
}

void ObsTools::screenshot() {
    const QString file = QStringLiteral("%1/obs-%2.png")
        .arg(QStandardPaths::writableLocation(QStandardPaths::PicturesLocation),
             QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss"));
    m_obs.request("SaveSourceScreenshot",
                  {{"sourceName", m_obs.scene()}, {"imageFormat", "png"}, {"imageFilePath", file}}, "do");
    tell(QStringLiteral("Screenshot saved in Pictures"));
}

void ObsTools::splitRecording() {
    m_obs.request("SplitRecordFile", {}, "do");
}

void ObsTools::chapter(const QString &name) {
    m_obs.request("CreateRecordChapter", name.isEmpty() ? QJsonObject() : QJsonObject{{"chapterName", name}}, "do");
}

void ObsTools::setMonitor(const QString &name, int kind) {
    if (kind >= 0 && kind < 3) {
        m_obs.request("SetInputAudioMonitorType", {{"inputName", name}, {"monitorType", kMonitor[kind]}}, "do");
    }
}

void ObsTools::setOffset(const QString &name, int milliseconds) {
    // As far as OBS lets it be set.
    m_obs.request("SetInputAudioSyncOffset",
                  {{"inputName", name}, {"inputAudioSyncOffset", qBound(-950, milliseconds, 20000)}}, "do");
}

void ObsTools::setTransitionTime(int milliseconds) {
    m_obs.request("SetCurrentSceneTransitionDuration", {{"transitionDuration", milliseconds}}, "do");
}

void ObsTools::fade(double position, bool released) {
    m_obs.request("SetTBarPosition", {{"position", qBound(0.0, position, 1.0)}, {"release", released}});
}
