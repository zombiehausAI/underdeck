#pragma once

#include "sensors/chips.h"
#include "sensors/system.h"

#include <QElapsedTimer>
#include <QObject>
#include <QTimer>
#include <QVariantMap>

// Samples once a second and keeps a few minutes of history in memory.
class Monitor : public QObject {
    Q_OBJECT
    Q_PROPERTY(QStringList ids READ ids NOTIFY idsChanged)
    Q_PROPERTY(QVariantMap readings READ readings NOTIFY sampled)

public:
    Monitor(const Chips &chips, QString root = {}, QObject *parent = nullptr);

    QStringList ids() const { return m_ids; }          // only what can be read
    QVariantMap readings() const { return m_readings; } // id: name, value, unit, detail, history, ceiling
    void sample();
    void setFahrenheit(bool on) { m_fahrenheit = on; }

signals:
    void idsChanged();
    void sampled();

private:
    void add(const QString &id, const QString &name, double value, const QString &unit, const QString &detail,
             bool percent);

    QString degrees(double celsius) const;

    const Chips &m_chips;
    bool m_fahrenheit = false;
    QString m_root;
    QTimer m_timer;
    QElapsedTimer m_since;
    QStringList m_ids, m_next;
    QVariantMap m_readings;
    QHash<QString, QVariantList> m_history;
    std::optional<CpuTimes> m_cpu;
    std::optional<Traffic> m_network, m_disks;
};
