#include "extras/sounds.h"

#include <QDir>
#include <QFileInfo>
#include <QSettings>
#include <QStandardPaths>

namespace {
constexpr int kAtOnce = 8;

QSettings settings() {
    return QSettings(QStringLiteral("underdeck"), QStringLiteral("underdeck"));
}
}

Sounds::Sounds(QString player, QObject *parent) : QObject(parent), m_player(std::move(player)) {
    for (const char *name : {"pw-play", "paplay"}) {
        if (m_player.isEmpty()) {
            m_player = QStandardPaths::findExecutable(QLatin1String(name));
        }
    }
    list();
}

Sounds::~Sounds() {
    stop();
}

QString Sounds::folder() const {
    return settings().value("sounds/folder").toString();
}

QVariantList Sounds::all() const {
    QVariantList names;
    for (const QString &file : m_files) {
        names << QFileInfo(file).completeBaseName();
    }
    return names;
}

void Sounds::list() {
    m_files.clear();
    if (!folder().isEmpty()) {
        const QDir dir(folder());
        for (const QString &name : dir.entryList({"*.wav", "*.ogg", "*.oga", "*.flac", "*.mp3"}, QDir::Files,
                                                 QDir::Name | QDir::IgnoreCase)) {
            m_files << dir.filePath(name);
        }
    }
    emit changed();
}

void Sounds::showFolderOf(const QString &sound) {
    settings().setValue("sounds/folder", QFileInfo(sound).absolutePath());
    list();
}

void Sounds::play(int index) {
    if (index < 0 || index >= m_files.size() || m_player.isEmpty() || m_playing.size() >= kAtOnce) {
        return;
    }
    auto *process = new QProcess(this);
    m_playing << process;
    const auto done = [this, process] {
        if (m_playing.removeOne(process)) {
            process->deleteLater();
            emit playingChanged();
        }
    };
    connect(process, &QProcess::finished, this, done);
    connect(process, &QProcess::errorOccurred, this, [done](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            done();
        }
    });
    process->start(m_player, {m_files.at(index)});
    emit playingChanged();
}

void Sounds::stop() {
    const QList<QProcess *> all = std::exchange(m_playing, {});
    for (QProcess *process : all) {
        process->disconnect(this);
        process->kill();
        process->waitForFinished(500);
        delete process;
    }
    if (!all.isEmpty()) {
        emit playingChanged();
    }
}
