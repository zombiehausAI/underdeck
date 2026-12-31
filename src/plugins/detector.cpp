#include "plugins/detector.h"

#include "games/programs.h"

Detector::Detector(Plugins &plugins, QString proc, QObject *parent)
    : QObject(parent), m_plugins(plugins), m_proc(std::move(proc)) {
    connect(&m_timer, &QTimer::timeout, this, &Detector::look);
    m_timer.start(3000);
}

void Detector::look() {
    QSet<QString> programs;
    bool read = false;
    QString name;
    for (QObject *object : m_plugins.all()) {
        auto *plugin = static_cast<Plugin *>(object);
        if (!plugin->enabled()) {
            continue;
        }
        if (!plugin->processes().isEmpty()) {
            if (!read) {
                programs = runningPrograms(m_proc);
                read = true;
            }
            bool found = false;
            for (const QString &process : plugin->processes()) {
                found = found || programs.contains(process);
            }
            plugin->setDetected(found);
        }
        if (name.isEmpty() && plugin->game()) {
            name = plugin->gameName();
        }
    }
    emit playing(name);
}
