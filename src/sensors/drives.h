#pragma once

#include <QObject>
#include <QTimer>
#include <QVariantList>
#include <optional>

// The temperature of the drive a block device sits on, from sysfs under root.
std::optional<double> blockTemperature(const QString &root, const QString &device);

struct Mount {
    QString path, device, name;
    qint64 total = 0, free = 0; // bytes
};

// The filesystems worth offering: those on real drives, one for each device, and / and /home
// even when they share one. The one at first, if it is among them, leads.
QList<Mount> mountedDrives(const QString &first);
// Where the user keeps the drive they care about; / until they choose.
QString chosenDrive();

// Every filesystem on a drive, with how full it is. Read only while something shows them.
class Drives : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList rows READ rows NOTIFY changed) // title, detail, share

public:
    explicit Drives(QObject *parent = nullptr);

    QVariantList rows() const { return m_rows; }
    Q_INVOKABLE void watch(bool on); // counted
    Q_INVOKABLE void refresh() { read(); }

signals:
    void changed();

private:
    void read();

    QVariantList m_rows;
    QTimer m_timer;
    int m_watchers = 0;
};
