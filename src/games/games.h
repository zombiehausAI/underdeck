#pragma once

#include "games/steam.h"

#include <QDateTime>
#include <QObject>
#include <QTimer>
#include <QVariantMap>

// What is being played, and what can be started.
class Games : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantMap running READ running NOTIFY runningChanged) // name, art, minutes; empty when none
    Q_PROPERTY(QVariantList recent READ recent NOTIFY libraryChanged)  // id, name, art

public:
    explicit Games(QString steamDirectory, QObject *parent = nullptr);

    QVariantMap running() const { return m_running; }
    QVariantList recent() const { return m_recent; }
    Q_INVOKABLE void refresh(); // reads the library again
    Q_INVOKABLE void launch(const QString &id);

signals:
    void launching(); // just before a program is started
    void runningChanged();
    void libraryChanged();

private:
    void look();

    QString m_steam, m_id;
    QList<SteamGame> m_games;
    QVariantMap m_running;
    QVariantList m_recent;
    QDateTime m_since;
    QTimer m_timer;
};
