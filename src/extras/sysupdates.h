#pragma once

#include <QObject>
#include <QProcess>
#include <QStringList>
#include <QTimer>

#include <functional>

// How many packages a list of updates, as the given tool prints it, holds.
// The program to open for installing updates and what to tell it, from those that are
// installed; empty when there is none.
QStringList updateWindow(const std::function<bool(const QString &)> &has);

int countUpdates(const QString &tool, const QByteArray &output);

// What arch-check-updates last found besides repository packages, which are counted here:
// its lines from the pending file, without the advice after the colon. Nothing when the
// system has been upgraded (by the pacman log) since it wrote them.
QStringList pendingNotes(const QString &file, const QString &pacmanLog);

// Updates waiting for the system and for Flatpak. Only looks, never installs, and only
// while a tile is showing it.
class SystemUpdates : public QObject {
    Q_OBJECT
    Q_PROPERTY(int system READ system NOTIFY changed)   // -1 when not known
    Q_PROPERTY(int flatpak READ flatpak NOTIFY changed) // -1 when there is no Flatpak
    Q_PROPERTY(bool checking READ checking NOTIFY changed)
    Q_PROPERTY(QString installer READ installer CONSTANT) // what can install them, or empty
    Q_PROPERTY(QStringList notes READ notes NOTIFY changed) // from arch-check-updates, when installed

public:
    explicit SystemUpdates(QObject *parent = nullptr);
    ~SystemUpdates() override;

    int system() const { return m_system; }
    int flatpak() const { return m_flatpak; }
    bool checking() const { return m_running > 0; }
    QStringList notes() const { return m_notes; }
    Q_INVOKABLE void watch(bool on); // counted
    Q_INVOKABLE void check();
    QString installer() const;
    // Opens Arch Control on its updates, or KDE's Discover. Installs nothing itself.
    Q_INVOKABLE void openInstaller();

signals:
    void changed();
    void opening(); // just before a window is started

private:
    void readNotes();
    void run(const QString &tool, const QStringList &arguments, int &into);

    QTimer m_timer, m_reread;
    QStringList m_notes;
    QList<QProcess *> m_processes;
    int m_system = -1, m_flatpak = -1, m_running = 0, m_watchers = 0;
    qint64 m_checked = 0;
};
