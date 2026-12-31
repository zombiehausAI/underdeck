#include "extras/notes.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>

namespace {
constexpr int kMost = 10000;
}

Notes::Notes(QString file, QObject *parent) : QObject(parent), m_file(std::move(file)) {
    QFile stored(m_file);
    if (stored.open(QIODevice::ReadOnly)) {
        m_text = QString::fromUtf8(stored.read(4 * kMost)).left(kMost);
    }
}

void Notes::setText(const QString &text) {
    const QString kept = text.left(kMost);
    if (kept == m_text) {
        return;
    }
    m_text = kept;
    QDir().mkpath(QFileInfo(m_file).path());
    QSaveFile file(m_file);
    if (!file.open(QIODevice::WriteOnly) || file.write(m_text.toUtf8()) < 0 || !file.commit()) {
        qWarning("Could not save the notes to %s.", qPrintable(m_file));
    }
    emit changed();
}
