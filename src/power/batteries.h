#pragma once

#include <QDBusConnection>
#include <QDBusObjectPath>
#include <QMap>
#include <QObject>
#include <QTimer>
#include <QVariantList>

// The batteries of controllers, mice, keyboards and headsets, as UPower reports them.
class Batteries : public QObject {
    Q_OBJECT
    // Each: name, level (0 to 100), rough (a word, when there is no figure), charging, low.
    Q_PROPERTY(QVariantList devices READ devices NOTIFY changed)

public:
    explicit Batteries(QDBusConnection bus = QDBusConnection::systemBus(), QObject *parent = nullptr);

    QVariantList devices() const { return m_devices; }

public slots:
    void refresh();

signals:
    void changed();

private:
    void read(const QList<QDBusObjectPath> &paths);
    void publish();

    QDBusConnection m_bus;
    QTimer m_timer;
    QMap<QString, QVariantMap> m_found; // by object path, so the order holds
    QVariantList m_devices;
    int m_waiting = 0;
};
