#pragma once

#include "media/player.h"
#include "media/selection.h"

#include <QList>
#include <QTimer>

// Finds the players on the bus, follows them as they come and go, and picks which to show.
class Players : public QObject {
    Q_OBJECT
    Q_PROPERTY(Player *current READ current NOTIFY currentChanged)
    Q_PROPERTY(QStringList names READ names NOTIFY namesChanged)
    Q_PROPERTY(int index READ index NOTIFY currentChanged)
    Q_PROPERTY(bool locked READ locked NOTIFY lockChanged)
    Q_PROPERTY(QString lockedName READ lockedName NOTIFY lockChanged)
    Q_PROPERTY(bool waiting READ waiting NOTIFY currentChanged) // the locked player is not there

public:
    explicit Players(QDBusConnection bus = QDBusConnection::sessionBus(), QObject *parent = nullptr);

    Player *current() const { return m_index < 0 ? nullptr : m_entries.at(m_index).player; }
    int index() const { return m_index; }
    QStringList names() const;
    Q_INVOKABLE void pick(int index);

    // A locked player stays shown whatever else starts. It is known by its bus name without
    // the part that differs each run, so the lock holds when the program is started again.
    bool locked() const { return !m_lockKey.isEmpty(); }
    QString lockKey() const { return m_lockKey; }
    QString lockedName() const { return m_lockName; }
    bool waiting() const;
    Q_INVOKABLE void toggleLock(); // locks the shown player, or lets go
    void setLock(const QString &key, const QString &name);

signals:
    void currentChanged();
    void namesChanged();
    void trackChanged(); // the current player, or what it is playing, may differ
    void lockChanged();

private slots:
    void onOwnerChanged(const QString &service, const QString &oldOwner, const QString &newOwner);

private:
    struct Entry {
        Player *player;
        quint64 started;
    };
    void add(const QString &service);
    void remove(const QString &service);
    void choose();

    QDBusConnection m_bus;
    QList<Entry> m_entries;
    QTimer m_poll;
    Player *m_shown = nullptr;
    int m_index = -1;
    int m_picked = -1;
    quint64 m_clock = 0;
    QString m_lockKey, m_lockName;
};
