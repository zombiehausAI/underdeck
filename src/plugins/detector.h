#pragma once

#include "plugins/plugins.h"

#include <QTimer>

// Watches for the programs that enabled plugins name as their game, and says which plugin
// game is being played, for the games card and the OBS scene rules.
class Detector : public QObject {
    Q_OBJECT

public:
    explicit Detector(Plugins &plugins, QString proc = QStringLiteral("/proc"), QObject *parent = nullptr);

    void look();

signals:
    void playing(const QString &name); // empty when no plugin's game is there

private:
    Plugins &m_plugins;
    QString m_proc;
    QTimer m_timer;
};
