#include "games/games.h"

#include "games/gamemode.h"
#include "games/wine.h"

#include <QProcess>
#include <QRegularExpression>

Games::Games(QString steamDirectory, QObject *parent, QString proc)
    : QObject(parent), m_steam(std::move(steamDirectory)), m_proc(std::move(proc)) {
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
    m_id = runningId(m_proc);
    QVariantMap running;
    for (const SteamGame &game : std::as_const(m_games)) {
        if (game.id == m_id) {
            running = {{"name", game.name}, {"art", game.art}};
        }
    }
    if (running.isEmpty()) {
        // A plugin knows its game best; failing that, a Windows game is recognised by itself.
        const QString other = m_other.isEmpty() ? wineGame(m_known, m_proc) : m_other;
        if (!other.isEmpty()) {
            running = {{"name", other}, {"art", QString()}};
        }
    }
    const QString playing = running.value("name").toString();
    if (playing != m_playing) {
        m_playing = playing;
        m_since = QDateTime::currentDateTime();
    }
    if (!running.isEmpty()) {
        running.insert("minutes", m_since.secsTo(QDateTime::currentDateTime()) / 60);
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

void Games::setOther(const QString &name) {
    if (name != m_other) {
        m_other = name;
        look();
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
