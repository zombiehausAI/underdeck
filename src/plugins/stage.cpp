#include "plugins/stage.h"

Stage::Stage(Plugins &plugins, QObject *parent) : QObject(parent), m_plugins(plugins) {
    for (QObject *object : plugins.all()) {
        watch(static_cast<Plugin *>(object));
    }
    connect(&plugins, &Plugins::added, this, &Stage::watch);
    connect(&plugins, &Plugins::changed, this, &Stage::update);
    update();
}

void Stage::watch(Plugin *plugin) {
    connect(plugin, &Plugin::stateChanged, this, &Stage::update);
    connect(plugin, &Plugin::gameChanged, this, &Stage::update);
    connect(plugin, &Plugin::pageChanged, this, [this, plugin] {
        if (plugin == m_current) {
            m_tapped.clear();
            emit changed();
        }
    });
    connect(plugin->alerts(), &Alerts::changed, this, &Stage::alertsChanged);
}

void Stage::update() {
    Plugin *next = nullptr;
    for (QObject *object : offered()) {
        auto *plugin = static_cast<Plugin *>(object);
        if (!plugin->game()) {
            m_dismissed.removeAll(plugin->id());
        }
        if (plugin->id() == m_opened) {
            next = plugin;
        } else if (!next && m_opened.isEmpty() && plugin->game() && plugin->takeover()
                   && !m_dismissed.contains(plugin->id())) {
            next = plugin;
        }
    }
    if (next != m_current) {
        m_current = next;
        m_tapped.clear();
    }
    emit changed();
}

QString Stage::page() const {
    if (!m_current) {
        return {};
    }
    for (const QString &wanted : {m_tapped, m_current->page()}) {
        if (m_current->hasPage(wanted)) {
            return wanted;
        }
    }
    return m_current->pages().value(0).toMap().value("id").toString();
}

QList<QObject *> Stage::offered() const {
    QList<QObject *> offered;
    for (QObject *object : m_plugins.all()) {
        const auto *plugin = static_cast<Plugin *>(object);
        if (plugin->enabled() && !plugin->pages().isEmpty()) {
            offered << object;
        }
    }
    return offered;
}

QVariantList Stage::alerts() const {
    QVariantList all;
    for (QObject *object : m_plugins.all()) {
        const auto *plugin = static_cast<Plugin *>(object);
        for (const QVariant &entry : plugin->alerts()->list()) {
            QVariantMap alert = entry.toMap();
            alert.insert("plugin", plugin->id());
            all << alert;
        }
    }
    return all;
}

void Stage::open(const QString &id) {
    m_opened = id;
    m_dismissed.removeAll(id);
    update();
}

void Stage::close() {
    if (m_current && m_current->game()) {
        m_dismissed << m_current->id();
    }
    m_opened.clear();
    update();
}

void Stage::select(const QString &page) {
    m_tapped = page;
    emit changed();
}

void Stage::dismiss(const QString &plugin, const QString &alert) {
    if (auto *found = static_cast<Plugin *>(m_plugins.find(plugin))) {
        found->alerts()->remove(alert);
    }
}
