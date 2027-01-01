#pragma once

#include "plugins/plugins.h"

#include <QNetworkAccessManager>
#include <QTimer>
#include <QVariantMap>

// Looks for newer releases of the plugins that came from GitHub. It only looks: installing one
// still goes through the Installer, which shows what it found and asks.
class PluginChecker : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantMap available READ available NOTIFY changed) // plugin id -> newer version
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)

public:
    explicit PluginChecker(Plugins &plugins, QObject *parent = nullptr);

    QVariantMap available() const;
    QString status() const { return m_status; }
    bool busy() const { return m_waiting > 0; }

    // Looks now and once a day from then on, or stops doing so.
    void setAutomatic(bool on);
    Q_INVOKABLE void check();

signals:
    void changed();

private:
    void finished();

    Plugins &m_plugins;
    QNetworkAccessManager m_network;
    QTimer m_daily;
    QHash<QString, QString> m_latest; // plugin id -> version of its latest release
    QString m_status;
    int m_waiting = 0;
    bool m_failed = false;
};
