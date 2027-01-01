#include "plugins/plugins.h"

#include <QDir>
#include <QFileInfo>
#include <QSettings>

Plugins::Plugins(QString folder, QString state, QString pythonPath, QObject *parent)
    : QObject(parent), m_folder(std::move(folder)), m_state(std::move(state)), m_pythonPath(std::move(pythonPath)) {
    QDir().mkpath(m_folder);
    QDir().mkpath(m_state);
    QDir().mkpath(m_state + "/plugin-settings");
    const QDir directory(m_folder);
    for (const QString &name : directory.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        if (Plugin *plugin = read(name)) {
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

Plugin *Plugins::read(const QString &id) {
    Plugin *plugin = Plugin::read(m_folder + "/" + id, m_pythonPath, this);
    if (!plugin) {
        return nullptr;
    }
    plugin->setStore(m_state + "/plugin-settings/" + plugin->id() + ".json");
    const QSettings settings(m_state + "/plugins.conf", QSettings::IniFormat);
    plugin->setTakeover(!settings.value("manual").toStringList().contains(plugin->id()));
    const QString key = "widgets/" + plugin->id();
    if (settings.contains(key)) {
        plugin->setWidgets(settings.value(key).toStringList());
    }
    return plugin;
}

void Plugins::unload(const QString &id) {
    if (auto *plugin = static_cast<Plugin *>(find(id))) {
        m_plugins.removeOne(plugin);
        plugin->disconnect(this);
        plugin->setEnabled(false);
        emit changed(); // before it goes, so that nothing is left showing it
        plugin->deleteLater();
    }
}

void Plugins::remove(const QString &id) {
    if (!find(id)) {
        return; // only ever a folder this app read as a plugin
    }
    unload(id);
    // A link to a folder being worked on is removed, not what it points to.
    const QString path = m_folder + "/" + id;
    QFileInfo(path).isSymLink() ? QFile::remove(path) : QDir(path).removeRecursively();
    save();
    QSettings(m_state + "/plugins.conf", QSettings::IniFormat).remove("widgets/" + id);
    emit changed();
}

QObject *Plugins::load(const QString &id, const QString &repo, const QString &version) {
    if (!repo.isEmpty()) {
        QFile source(m_folder + "/" + id + "/.source");
        if (source.open(QIODevice::WriteOnly)) {
            source.write(repo.toUtf8() + '\n' + version.toUtf8() + '\n');
        }
    }
    Plugin *plugin = find(id) ? nullptr : read(id);
    if (plugin) {
        m_plugins << plugin;
        connect(plugin, &Plugin::stateChanged, this, &Plugins::changed);
        emit added(plugin);
        emit changed();
    }
    return plugin;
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

void Plugins::setTakeover(const QString &id, bool takeover) {
    if (auto *plugin = static_cast<Plugin *>(find(id))) {
        plugin->setTakeover(takeover);
        save();
        emit changed();
    }
}

void Plugins::toggleWidget(const QString &id, const QString &widget) {
    if (auto *plugin = static_cast<Plugin *>(find(id))) {
        QStringList widgets = plugin->widgets();
        if (!widgets.removeOne(widget)) {
            widgets << widget;
        }
        plugin->setWidgets(widgets);
        // Only a choice is written down, so an untouched plugin keeps its own suggestion.
        QSettings(m_state + "/plugins.conf", QSettings::IniFormat).setValue("widgets/" + id, widgets);
        emit changed();
    }
}

void Plugins::save() const {
    QStringList enabled, manual;
    for (const Plugin *plugin : m_plugins) {
        if (plugin->enabled()) {
            enabled << plugin->id();
        }
        if (!plugin->takeover()) {
            manual << plugin->id();
        }
    }
    QSettings settings(m_state + "/plugins.conf", QSettings::IniFormat);
    settings.setValue("enabled", enabled);
    settings.setValue("manual", manual);
}

void Plugins::mark() {
    QFile file(marker());
    if (file.open(QIODevice::WriteOnly)) {
        m_settled.start();
    }
}
