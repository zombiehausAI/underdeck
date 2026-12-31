#include "games/games.h"

#include "games/gamemode.h"

#include <QProcess>
#include <QRegularExpression>

Games::Games(QString steamDirectory, QObject *parent) : QObject(parent), m_steam(std::move(steamDirectory)) {
    refresh();
    connect(&m_timer, &QTimer::timeout, this, &Games::look);
    m_timer.start(5000);
    look();
}

void Games::refresh() {
    m_games = installedGames(m_steam);
    m_recent.clear();
    for (const SteamGame &game : std::as_const(m_games).mid(0, 24)) {
        m_recent << QVariantMap{{"id", game.id}, {"name", game.name}, {"art", game.art}};
    }
    emit libraryChanged();
}

void Games::look() {
    const QString id = runningId();
    if (id != m_id) {
        m_id = id;
        m_since = QDateTime::currentDateTime();
    }
    QVariantMap running;
    for (const SteamGame &game : std::as_const(m_games)) {
        if (game.id == id) {
            running = {{"name", game.name}, {"art", game.art},
                       {"minutes", m_since.secsTo(QDateTime::currentDateTime()) / 60}};
        }
    }
    if (running != m_running) {
        m_running = running;
        emit runningChanged();
    }
    if (m_running.isEmpty()) {
        setGameMode(false);
    } else {
        askGameMode(QDBusConnection::sessionBus(), this, [this](int clients) { setGameMode(clients > 0); });
    }
}

void Games::setGameMode(bool on) {
    if (on != m_gameMode) {
        m_gameMode = on;
        emit gameModeChanged();
    }
}

void Games::launch(const QString &id) {
    static const QRegularExpression digits(QStringLiteral("^\\d+$"));
    if (digits.match(id).hasMatch()) {
        emit launching();
        QProcess::startDetached(QStringLiteral("xdg-open"), {"steam://rungameid/" + id});
    }
}
