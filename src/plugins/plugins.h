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

signals:
    void changed();

private:
    QString marker() const { return m_state + "/plugins.starting"; }
    void save() const;
    void mark();

    QString m_folder, m_state;
    QList<Plugin *> m_plugins;
    QTimer m_settled;
    bool m_safe = false;
};
