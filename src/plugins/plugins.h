#pragma once

#include "plugins/plugin.h"

#include <QTimer>

// Every plugin the user has, which of them are on, and what to do after a crash.
class Plugins : public QObject {
    Q_OBJECT
    Q_PROPERTY(QList<QObject *> all READ all NOTIFY changed)
    Q_PROPERTY(QStringList active READ active NOTIFY changed) // ids with a widget to show
    Q_PROPERTY(QString folder READ folder CONSTANT)
    Q_PROPERTY(bool safeMode READ safeMode NOTIFY changed)

public:
    // folder holds one directory per plugin; state is where the choices are kept.
    Plugins(QString folder, QString state, QString pythonPath, QObject *parent = nullptr);
    ~Plugins() override;

    QList<QObject *> all() const;
    QStringList active() const;
    QString folder() const { return m_folder; }
    bool safeMode() const { return m_safe; }

    Q_INVOKABLE QObject *find(const QString &id) const;
    Q_INVOKABLE void setEnabled(const QString &id, bool enabled);
    // Whether its pages may take the screen when its game appears.
    Q_INVOKABLE void setTakeover(const QString &id, bool takeover);
    // Adds a widget to a plugin's screen, or takes it off.
    Q_INVOKABLE void toggleWidget(const QString &id, const QString &widget);

    // Deletes a plugin's folder. What the user typed into its settings is kept, and so is
    // anything it set up elsewhere.
    Q_INVOKABLE void remove(const QString &id);

    // Stops and forgets a plugin, so that its files can be replaced.
    void unload(const QString &id);
    // Reads it from the plugins folder, noting the repository and version it came from if any.
    QObject *load(const QString &id, const QString &repo = {}, const QString &version = {});

signals:
    void changed();
    void added(Plugin *plugin);

private:
    QString marker() const { return m_state + "/plugins.starting"; }
    void save() const;
    void mark();
    Plugin *read(const QString &id);

    QString m_folder, m_state, m_pythonPath;
    QList<Plugin *> m_plugins;
    QTimer m_settled;
    bool m_safe = false;
};
