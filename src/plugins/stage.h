#pragma once

#include "plugins/plugins.h"

// Which plugin, if any, has the screen, which of its pages shows, and every plugin's alerts.
class Stage : public QObject {
    Q_OBJECT
    Q_PROPERTY(QObject *plugin READ plugin NOTIFY changed) // null: the dashboard
    Q_PROPERTY(QString page READ page NOTIFY changed)
    Q_PROPERTY(QList<QObject *> offered READ offered NOTIFY changed) // enabled ones with pages
    Q_PROPERTY(QVariantList alerts READ alerts NOTIFY alertsChanged)

public:
    explicit Stage(Plugins &plugins, QObject *parent = nullptr);

    QObject *plugin() const { return m_current; }
    QString page() const;
    QList<QObject *> offered() const;
    QVariantList alerts() const;

    // Show a plugin's pages whether or not its game is there.
    Q_INVOKABLE void open(const QString &id);
    // Back to the dashboard, and stay there until the game has gone and returned.
    Q_INVOKABLE void close();
    // Keep this page until the plugin asks for another.
    Q_INVOKABLE void select(const QString &page);
    Q_INVOKABLE void dismiss(const QString &plugin, const QString &alert);
    // A tile or widget wants something opened over the screen.
    Q_INVOKABLE void ask(const QString &what) { emit asked(what); }

signals:
    void changed();
    void alertsChanged();
    void asked(const QString &what);

private:
    void update();
    void watch(Plugin *plugin);

    Plugins &m_plugins;
    Plugin *m_current = nullptr;
    QString m_opened, m_tapped;
    QStringList m_dismissed;
};
