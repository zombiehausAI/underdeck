#pragma once

#include "sensors/chips.h"
#include "sensors/gpu.h"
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
    Q_PROPERTY(QVariantList fans READ fans NOTIFY sampled)   // key, name, rpm
    Q_PROPERTY(QVariantList cards READ cards NOTIFY sampled) // key, label, current: graphics cards
    Q_PROPERTY(QVariantList disks READ disks NOTIFY sampled) // key, label, current: for the Disk card

public:
    Monitor(const Chips &chips, QString root = {}, QObject *parent = nullptr);

    QStringList ids() const { return m_ids; }          // only what can be read
    QVariantMap readings() const { return m_readings; } // id: name, value, unit, detail, history, ceiling
    QVariantList fans() const { return m_fans; }
    QVariantList cards() const { return m_cards; }
    QVariantList disks() const { return m_drives; }
    Q_INVOKABLE void chooseDisk(const QString &mount);
    // The user's own name for a fan; empty gives it back its old one.
    Q_INVOKABLE void renameFan(const QString &key, const QString &name);
    Q_INVOKABLE void chooseCard(const QString &key);
    void sample();
    void setFahrenheit(bool on) { m_fahrenheit = on; }

signals:
    void idsChanged();
    void sampled();

private:
    void add(const QString &id, const QString &name, double value, const QString &unit, const QString &detail,
             bool percent);

    QString degrees(double celsius) const;
    std::optional<Gpu> graphics();
    void sampleFans();
    void sampleDisk(double seconds);

    const Chips &m_chips;
    bool m_fahrenheit = false;
    QString m_root;
    QTimer m_timer;
    QElapsedTimer m_since;
    QStringList m_ids, m_next;
    QVariantMap m_readings;
    QVariantList m_fans, m_cards, m_drives;
    QHash<QString, QVariantList> m_history;
    std::optional<CpuTimes> m_cpu;
    std::optional<Traffic> m_network, m_disks;
};
