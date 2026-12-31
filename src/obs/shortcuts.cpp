#include "obs/shortcuts.h"

#include "obs/obs.h"

#include <QJsonArray>
#include <QRegularExpression>
#include <QSettings>

namespace {
QSettings settings() {
    return QSettings(QStringLiteral("underdeck"), QStringLiteral("underdeck"));
}

// "OBSBasic.StartVirtualCam" reads as "Start Virtual Cam". Plugins' own names are left alone.
QString label(const QString &name) {
    static const QRegularExpression prefix(QStringLiteral("^(OBSBasic|libobs|MediaSource|ReplayBuffer)\\."));
    static const QRegularExpression word(QStringLiteral("([a-z])([A-Z])"));
    QString out = name;
    return out.remove(prefix).replace(word, QStringLiteral("\\1 \\2")).replace('_', ' ').replace('.', ": ");
}
}

ObsShortcuts::ObsShortcuts(Obs &obs, QObject *parent) : QObject(parent), m_obs(obs) {
    connect(&obs, &Obs::message, this, [this](const QString &type, const QJsonObject &data) { read(type, data); });
    connect(&obs, &Obs::identified, this, &ObsShortcuts::load);
}

void ObsShortcuts::load() {
    m_obs.request(QStringLiteral("GetHotkeyList"));
}

void ObsShortcuts::read(const QString &type, const QJsonObject &data) {
    if (type != u"GetHotkeyList") {
        return;
    }
    m_hotkeys.clear();
    for (const QJsonValue &one : data.value("hotkeys").toArray()) {
        m_hotkeys << one.toString();
    }
    m_hotkeys.removeDuplicates();
    emit changed();
}

QVariantList ObsShortcuts::chosen() const {
    QVariantList out;
    for (const QString &name : settings().value("obs/hotkeys").toStringList()) {
        out << QVariantMap{{"name", name}, {"label", label(name)}};
    }
    return out;
}

QVariantList ObsShortcuts::offered() const {
    const QStringList have = settings().value("obs/hotkeys").toStringList();
    QVariantList out;
    for (const QString &name : m_hotkeys) {
        if (!have.contains(name)) {
            out << QVariantMap{{"name", name}, {"label", label(name)}};
        }
    }
    return out;
}

void ObsShortcuts::add(const QString &name) {
    QStringList have = settings().value("obs/hotkeys").toStringList();
    if (!have.contains(name)) {
        settings().setValue("obs/hotkeys", have << name);
        emit changed();
    }
}

void ObsShortcuts::remove(const QString &name) {
    QStringList have = settings().value("obs/hotkeys").toStringList();
    have.removeAll(name);
    settings().setValue("obs/hotkeys", have);
    emit changed();
}

void ObsShortcuts::trigger(const QString &name) {
    m_obs.request(QStringLiteral("TriggerHotkeyByName"), {{"hotkeyName", name}});
}

QVariantList ObsShortcuts::rules() const {
    const QVariantMap all = settings().value("obs/rules").toMap();
    QVariantList out;
    for (auto it = all.begin(); it != all.end(); ++it) {
        out << QVariantMap{{"game", it.key()}, {"scene", it.value().toString()}};
    }
    return out;
}

void ObsShortcuts::setRule(const QString &game, const QString &scene) {
    QVariantMap all = settings().value("obs/rules").toMap();
    scene.isEmpty() ? void(all.remove(game)) : void(all.insert(game, scene));
    settings().setValue("obs/rules", all);
    emit changed();
}

void ObsShortcuts::gameRunning(const QString &name) {
    if (name == m_game) {
        return; // the same game, only its minutes moved on
    }
    m_game = name;
    const QString scene = settings().value("obs/rules").toMap().value(name).toString();
    if (!scene.isEmpty() && m_obs.connected()) {
        m_obs.request(QStringLiteral("SetCurrentProgramScene"), {{"sceneName", scene}});
    }
}
