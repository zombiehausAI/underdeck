#include "obs/mixer.h"

#include "obs/obs.h"

#include <QJsonArray>

#include <cmath>

ObsMixer::ObsMixer(Obs &obs, QObject *parent) : QObject(parent), m_obs(obs) {
    connect(&obs, &Obs::identified, this, &ObsMixer::load);
    connect(&obs, &Obs::lost, this, &ObsMixer::clear);
    connect(&obs, &Obs::message, this, &ObsMixer::read);
}

void ObsMixer::setWatching(bool watching) {
    if (watching == m_watching) {
        return;
    }
    m_watching = watching;
    emit watchingChanged();
    m_obs.listenToLevels(watching);
    if (watching) {
        load();
    }
}

void ObsMixer::load() {
    if (m_watching) {
        clear();
        m_obs.listenToLevels(true);
        m_obs.request(QStringLiteral("GetInputList"));
    }
}

void ObsMixer::clear() {
    m_inputs.clear();
    m_state.clear();
    m_levels.clear();
    emit inputsChanged();
    emit stateChanged();
    emit levelsChanged();
}

// Inputs without sound refuse this, so only those with a volume get a strip.
void ObsMixer::ask(const QString &name) {
    m_obs.request(QStringLiteral("GetInputVolume"), {{"inputName", name}}, "volume\n" + name);
}

void ObsMixer::set(const QString &name, const QString &key, const QVariant &value) {
    QVariantMap one = m_state.value(name).toMap();
    one.insert(key, value);
    m_state.insert(name, one);
    emit stateChanged();
}

void ObsMixer::remove(const QString &name) {
    m_state.remove(name);
    m_levels.remove(name);
    if (m_inputs.removeOne(name)) {
        emit inputsChanged();
        emit stateChanged();
    }
}

void ObsMixer::read(const QString &type, const QJsonObject &data, const QString &id) {
    if (!m_watching) {
        return;
    }
    const QString name = data.value("inputName").toString();
    if (type == u"GetInputList") {
        for (const QJsonValue &input : data.value("inputs").toArray()) {
            ask(input.toObject().value("inputName").toString());
        }
    } else if (type == u"GetInputVolume") {
        const QString input = id.section('\n', 1);
        set(input, "volume", data.value("inputVolumeMul").toDouble());
        set(input, "db", data.value("inputVolumeDb").toDouble());
        if (!m_inputs.contains(input)) {
            m_inputs << input;
            m_inputs.sort(Qt::CaseInsensitive);
            emit inputsChanged();
        }
        m_obs.request(QStringLiteral("GetInputMute"), {{"inputName", input}}, "mute\n" + input);
    } else if (type == u"GetInputMute") {
        set(id.section('\n', 1), "muted", data.value("inputMuted").toBool());
    } else if (type == u"InputMuteStateChanged" && m_inputs.contains(name)) {
        set(name, "muted", data.value("inputMuted").toBool());
    } else if (type == u"InputVolumeChanged" && m_inputs.contains(name)) {
        set(name, "volume", data.value("inputVolumeMul").toDouble());
        set(name, "db", data.value("inputVolumeDb").toDouble());
    } else if (type == u"InputCreated") {
        ask(name);
    } else if (type == u"InputRemoved") {
        remove(name);
    } else if (type == u"InputNameChanged") {
        remove(data.value("oldInputName").toString());
        ask(name);
    } else if (type == u"InputVolumeMeters") {
        m_levels.clear();
        for (const QJsonValue &value : data.value("inputs").toArray()) {
            const QJsonObject input = value.toObject();
            double peak = 0;
            // Per channel: magnitude, peak, input peak.
            for (const QJsonValue &channel : input.value("inputLevelsMul").toArray()) {
                peak = std::max(peak, channel.toArray().at(1).toDouble());
            }
            m_levels.insert(input.value("inputName").toString(), peak > 0 ? 20 * std::log10(peak) : -100.0);
        }
        emit levelsChanged();
    }
}

void ObsMixer::setVolume(const QString &name, double volume) {
    m_obs.request(QStringLiteral("SetInputVolume"),
                  {{"inputName", name}, {"inputVolumeMul", std::clamp(volume, 0.0, 1.0)}});
}

void ObsMixer::toggleMute(const QString &name) {
    m_obs.request(QStringLiteral("ToggleInputMute"), {{"inputName", name}});
}
