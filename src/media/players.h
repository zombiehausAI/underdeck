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

public:
    explicit Players(QDBusConnection bus = QDBusConnection::sessionBus(), QObject *parent = nullptr);

    Player *current() const { return m_index < 0 ? nullptr : m_entries.at(m_index).player; }
    int index() const { return m_index; }
    QStringList names() const;
    Q_INVOKABLE void pick(int index);

signals:
    void currentChanged();
    void namesChanged();
    void trackChanged(); // the current player, or what it is playing, may differ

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
};
