#include "extras/pads.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QRegularExpression>
#include <QSaveFile>
#include <QUrl>

#include <algorithm>

namespace {
constexpr int kGap = 400; // between two steps, so what the first opens has a start

QVariantMap button(const QVariantMap &given) {
    QVariantList steps;
    for (const QVariant &one : given.value("steps").toList()) {
        const QVariantMap step = Pads::step(one.toMap());
        if (!step.isEmpty() && steps.size() < Pads::kSteps) {
            steps << step;
        }
    }
    if (steps.isEmpty()) {
        return {};
    }
    static const QRegularExpression colour(QStringLiteral("^#[0-9a-fA-F]{6}$"));
    const QString chosen = given.value("colour").toString();
    return {{"name", given.value("name").toString().simplified().left(30)},
            {"icon", given.value("icon").toString().left(30)},
            {"colour", colour.match(chosen).hasMatch() ? chosen : QString()},
            {"steps", steps}};
}
}

QVariantMap Pads::step(const QVariantMap &given) {
    const QString type = given.value("type").toString();
    QString value = given.value("value").toString().trimmed().left(1000);
    if (type == "wait") {
        const int seconds = value.toInt();
        if (seconds < 1 || seconds > 60) {
            return {};
        }
        value = QString::number(seconds);
    } else if (type == "url") {
        // An address without a scheme is a web page.
        static const QRegularExpression scheme(QStringLiteral("^[A-Za-z][A-Za-z0-9+.-]+:(?!\\d)"));
        if (!value.isEmpty() && !scheme.match(value).hasMatch()) {
            value.prepend("https://");
        }
        if (value.startsWith("https://") && QUrl(value).host().isEmpty()) {
            return {};
        }
    } else if (type != "app" && type != "command") {
        return {};
    }
    return value.isEmpty() ? QVariantMap() : QVariantMap{{"type", type}, {"value", value}};
}

Pads::Pads(QString file, QObject *parent) : QObject(parent), m_file(std::move(file)) {
    m_gap.setSingleShot(true);
    connect(&m_gap, &QTimer::timeout, this, &Pads::next);
    QFile stored(m_file);
    if (!stored.open(QIODevice::ReadOnly)) {
        return;
    }
    const QJsonArray pads = QJsonDocument::fromJson(stored.read(1024 * 1024)).array();
    for (int pad = 0; pad < kPads; ++pad) {
        for (const QVariant &one : pads.at(pad).toArray().toVariantList()) {
            const QVariantMap kept = button(one.toMap());
            if (!kept.isEmpty() && m_pads[pad].size() < kButtons) {
                m_pads[pad] << kept;
            }
        }
    }
}

QVariantList Pads::all() const {
    QVariantList all;
    for (const QList<QVariantMap> &pad : m_pads) {
        all << QVariant(QVariantList(pad.begin(), pad.end()));
    }
    return all;
}

bool Pads::there(int pad, int index) const {
    return pad >= 0 && pad < kPads && index >= 0 && index < m_pads[pad].size();
}

bool Pads::save(int pad, int index, const QVariantMap &given) {
    const QVariantMap kept = button(given);
    if (kept.isEmpty() || pad < 0 || pad >= kPads) {
        return false;
    }
    if (there(pad, index)) {
        m_pads[pad][index] = kept;
    } else if (index < 0 && m_pads[pad].size() < kButtons) {
        m_pads[pad] << kept;
    } else {
        return false;
    }
    store();
    return true;
}

void Pads::remove(int pad, int index) {
    if (there(pad, index)) {
        m_pads[pad].removeAt(index);
        store();
    }
}

void Pads::move(int pad, int index, int by) {
    if (there(pad, index) && there(pad, index + by)) {
        m_pads[pad].move(index, index + by);
        store();
    }
}

void Pads::press(int pad, int index) {
    // One button at a time: a second tap while steps remain is ignored.
    if (!there(pad, index) || !m_queue.isEmpty() || m_gap.isActive()) {
        return;
    }
    m_queue = m_pads[pad][index].value("steps").toList();
    next();
}

void Pads::next() {
    if (m_queue.isEmpty()) {
        return;
    }
    const QVariantMap step = m_queue.takeFirst().toMap();
    const QString type = step.value("type").toString(), value = step.value("value").toString();
    if (type == "app") {
        emit openApp(value);
    } else if (type == "url") {
        emit run(QStringLiteral("xdg-open"), {value});
    } else if (type == "command") {
        emit run(QStringLiteral("/bin/sh"), {QStringLiteral("-c"), value});
    }
    if (!m_queue.isEmpty()) {
        m_gap.start(type == "wait" ? value.toInt() * 1000 : kGap);
    }
}

void Pads::store() {
    QJsonArray pads;
    for (const QList<QVariantMap> &pad : m_pads) {
        pads << QJsonArray::fromVariantList(QVariantList(pad.begin(), pad.end()));
    }
    QDir().mkpath(QFileInfo(m_file).path());
    QSaveFile file(m_file);
    // A command may hold something private, so only the user can read it.
    if (!file.open(QIODevice::WriteOnly) || !file.setPermissions(QFile::ReadOwner | QFile::WriteOwner)
        || file.write(QJsonDocument(pads).toJson()) < 0 || !file.commit()) {
        qWarning("Could not save the shortcuts to %s.", qPrintable(m_file));
    }
    emit changed();
}
