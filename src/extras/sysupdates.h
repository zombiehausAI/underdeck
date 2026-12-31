#pragma once

#include <QObject>
#include <QProcess>
#include <QTimer>

// How many packages a list of updates, as the given tool prints it, holds.
int countUpdates(const QString &tool, const QByteArray &output);

// Updates waiting for the system and for Flatpak. Only looks, never installs, and only
// while a tile is showing it.
class SystemUpdates : public QObject {
    Q_OBJECT
    Q_PROPERTY(int system READ system NOTIFY changed)   // -1 when not known
    Q_PROPERTY(int flatpak READ flatpak NOTIFY changed) // -1 when there is no Flatpak
    Q_PROPERTY(bool checking READ checking NOTIFY changed)

public:
    explicit SystemUpdates(QObject *parent = nullptr);
    ~SystemUpdates() override;

    int system() const { return m_system; }
    int flatpak() const { return m_flatpak; }
    bool checking() const { return m_running > 0; }
    Q_INVOKABLE void watch(bool on); // counted
    Q_INVOKABLE void check();

signals:
    void changed();

private:
    void run(const QString &tool, const QStringList &arguments, int &into);

    QTimer m_timer;
    QList<QProcess *> m_processes;
    int m_system = -1, m_flatpak = -1, m_running = 0, m_watchers = 0;
    qint64 m_checked = 0;
};
