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
    Q_PROPERTY(bool gameMode READ gameMode NOTIFY gameModeChanged)     // only asked while playing

public:
    explicit Games(QString steamDirectory, QObject *parent = nullptr, QString proc = QStringLiteral("/proc"));

    QVariantMap running() const { return m_running; }
    QVariantList recent() const { return m_recent; }
    bool gameMode() const { return m_gameMode; }
    QString runningApp() const { return m_id; } // Steam's app id, or empty
    Q_INVOKABLE void refresh(); // reads the library again
    Q_INVOKABLE void launch(const QString &id);
    // The games in the application menu, to name a Wine or Proton game by.
    void setKnown(const QStringList &names) { m_known = names; }
    // A game Steam did not start, found by a plugin; empty when it has gone.
    void setOther(const QString &name);

signals:
    void launching(); // just before a program is started
    void runningChanged();
    void libraryChanged();
    void gameModeChanged();

private:
    void look();
    void setGameMode(bool on);

    QString m_steam, m_proc, m_id, m_other, m_playing; // m_playing: what the minutes count
    QStringList m_known;
    QList<SteamGame> m_games;
    QVariantMap m_running;
    QVariantList m_recent;
    QDateTime m_since;
    QTimer m_timer;
    bool m_gameMode = false;
};
