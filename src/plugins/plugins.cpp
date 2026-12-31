#include "plugins/plugins.h"

#include <QDir>
#include <QSettings>

Plugins::Plugins(QString folder, QString state, QString pythonPath, QObject *parent)
    : QObject(parent), m_folder(std::move(folder)), m_state(std::move(state)) {
    QDir().mkpath(m_folder);
    QDir().mkpath(m_state);
    const QDir directory(m_folder);
    for (const QString &name : directory.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        if (Plugin *plugin = Plugin::read(directory.filePath(name), pythonPath, this)) {
            m_plugins << plugin;
        }
    }
    // A widget that crashes takes the app with it. If the last start did not survive, start
    // with everything off.
    m_safe = QFile::exists(marker());
    m_settled.setSingleShot(true);
    m_settled.setInterval(10000);
    connect(&m_settled, &QTimer::timeout, this, [this] { QFile::remove(marker()); });

    const QSettings settings(m_state + "/plugins.conf", QSettings::IniFormat);
    const QStringList enabled = settings.value("enabled").toStringList();
    if (m_safe) {
        qWarning("The last start failed with plugins on; they are off this time.");
        QFile::remove(marker());
        save();
        return;
    }
    for (Plugin *plugin : std::as_const(m_plugins)) {
        connect(plugin, &Plugin::stateChanged, this, &Plugins::changed);
        if (enabled.contains(plugin->id())) {
            mark();
            plugin->setEnabled(true);
        }
    }
}

Plugins::~Plugins() {
    QFile::remove(marker()); // leaving normally is not a crash
}

QList<QObject *> Plugins::all() const {
    return {m_plugins.begin(), m_plugins.end()};
}

QStringList Plugins::active() const {
    QStringList ids;
    for (const Plugin *plugin : m_plugins) {
        if (plugin->enabled() && !plugin->widget().isEmpty()) {
            ids << plugin->id();
        }
    }
    return ids;
}

QObject *Plugins::find(const QString &id) const {
    for (Plugin *plugin : m_plugins) {
        if (plugin->id() == id) {
            return plugin;
        }
    }
    return nullptr;
}

void Plugins::setEnabled(const QString &id, bool enabled) {
    if (auto *plugin = static_cast<Plugin *>(find(id))) {
        connect(plugin, &Plugin::stateChanged, this, &Plugins::changed, Qt::UniqueConnection);
        if (enabled) {
            mark();
        }
        plugin->setEnabled(enabled);
        save();
        emit changed();
    }
}

void Plugins::save() const {
    QStringList enabled;
    for (const Plugin *plugin : m_plugins) {
        if (plugin->enabled()) {
            enabled << plugin->id();
        }
    }
    QSettings(m_state + "/plugins.conf", QSettings::IniFormat).setValue("enabled", enabled);
}

void Plugins::mark() {
    QFile file(marker());
    if (file.open(QIODevice::WriteOnly)) {
        m_settled.start();
    }
}
