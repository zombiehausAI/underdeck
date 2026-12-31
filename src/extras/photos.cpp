#include "extras/photos.h"

#include <QDir>
#include <QFileInfo>
#include <QRandomGenerator>
#include <QSettings>

#include <algorithm>

namespace {
QSettings settings() {
    return QSettings(QStringLiteral("underdeck"), QStringLiteral("underdeck"));
}
}

Photos::Photos(QObject *parent) : QObject(parent) {
    m_timer.setInterval(30000);
    connect(&m_timer, &QTimer::timeout, this, [this] { step(1); });
    list();
}

QString Photos::folder() const {
    return settings().value("photos/folder").toString();
}

QUrl Photos::current() const {
    return m_pictures.isEmpty() ? QUrl() : QUrl::fromLocalFile(m_pictures.at(m_at));
}

void Photos::list() {
    m_pictures.clear();
    m_at = 0;
    const QDir dir(folder());
    if (!folder().isEmpty()) {
        for (const QString &name : dir.entryList({"*.jpg", "*.jpeg", "*.png", "*.webp", "*.gif"}, QDir::Files)) {
            m_pictures << dir.filePath(name);
        }
    }
    // A new order each time, so it is not always the same few.
    std::shuffle(m_pictures.begin(), m_pictures.end(), *QRandomGenerator::global());
    emit changed();
}

void Photos::showFolderOf(const QString &picture) {
    settings().setValue("photos/folder", QFileInfo(picture).absolutePath());
    list();
    const int at = m_pictures.indexOf(QFileInfo(picture).absoluteFilePath());
    if (at >= 0) {
        m_at = at; // start with the one that was tapped
        emit changed();
    }
}

void Photos::step(int by) {
    if (!m_pictures.isEmpty()) {
        const int n = int(m_pictures.size());
        m_at = ((m_at + by) % n + n) % n;
        emit changed();
    }
}

void Photos::watch(bool on) {
    m_watchers = std::max(0, m_watchers + (on ? 1 : -1));
    if (m_watchers && !m_timer.isActive()) {
        m_timer.start();
    } else if (!m_watchers) {
        m_timer.stop();
    }
}
