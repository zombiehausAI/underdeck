#include "media/players.h"

#include <QDBusConnectionInterface>
#include <QRegularExpression>

namespace {
// playerctld only repeats another player, so it would show up twice.
bool isPlayer(const QString &service) {
    return service.startsWith(QLatin1String("org.mpris.MediaPlayer2."))
        && service != QLatin1String("org.mpris.MediaPlayer2.playerctld");
}

// Browsers add ".instance1234" to their bus name.
QString lockKeyOf(const QString &service) {
    static const QRegularExpression instance(QStringLiteral("\\.instance[_0-9]+$"));
    return QString(service).remove(instance);
}
}

Players::Players(QDBusConnection bus, QObject *parent) : QObject(parent), m_bus(std::move(bus)) {
    if (!m_bus.isConnected()) {
        qWarning("No session bus: media controls are unavailable.");
        return;
    }
    m_bus.connect(QStringLiteral("org.freedesktop.DBus"), QStringLiteral("/org/freedesktop/DBus"),
                  QStringLiteral("org.freedesktop.DBus"), QStringLiteral("NameOwnerChanged"), this,
                  SLOT(onOwnerChanged(QString, QString, QString)));
    const QStringList services = m_bus.interface()->registeredServiceNames().value();
    for (const QString &service : services) {
        if (isPlayer(service)) {
            add(service);
        }
    }
    m_poll.setInterval(500);
    connect(&m_poll, &QTimer::timeout, this, [this] {
        if (current() && current()->playing()) {
            current()->pollPosition();
        }
    });
    m_poll.start();
}

QStringList Players::names() const {
    QStringList result;
    for (const Entry &entry : m_entries) {
        result.append(entry.player->name());
    }
    return result;
}

void Players::pick(int index) {
    m_picked = index;
    // With a lock held, picking another player moves the lock to it.
    if (locked() && index >= 0 && index < m_entries.size()) {
        const Player *player = m_entries.at(index).player;
        m_index = index;
        setLock(lockKeyOf(player->service()), player->name());
        return;
    }
    choose();
}

void Players::toggleLock() {
    if (locked()) {
        m_picked = m_index; // stay here until something else starts
        setLock({}, {});
    } else if (current()) {
        setLock(lockKeyOf(current()->service()), current()->name());
    }
}

void Players::setLock(const QString &key, const QString &name) {
    m_lockKey = key;
    m_lockName = name;
    emit lockChanged();
    choose();
}

bool Players::waiting() const {
    return locked() && (!current() || lockKeyOf(current()->service()) != m_lockKey);
}

void Players::onOwnerChanged(const QString &service, const QString &oldOwner, const QString &newOwner) {
    if (!isPlayer(service)) {
        return;
    }
    if (!oldOwner.isEmpty()) {
        remove(service);
    }
    if (!newOwner.isEmpty()) {
        add(service);
    }
}

void Players::add(const QString &service) {
    auto *player = new Player(m_bus, service, this);
    m_entries.append({player, 0});
    connect(player, &Player::changed, this, [this] {
        emit namesChanged();
        choose();
    });
    // Something new starting to play takes over from the user's earlier choice.
    connect(player, &Player::startedPlaying, this, [this, player] {
        for (Entry &entry : m_entries) {
            if (entry.player == player) {
                entry.started = ++m_clock;
            }
        }
        m_picked = -1;
        choose();
    });
    emit namesChanged();
    choose();
}

void Players::remove(const QString &service) {
    for (int i = 0; i < m_entries.size(); ++i) {
        if (m_entries.at(i).player->service() != service) {
            continue;
        }
        m_entries.takeAt(i).player->deleteLater();
        m_picked = m_picked == i ? -1 : m_picked - (m_picked > i ? 1 : 0);
        m_index = m_index == i ? -1 : m_index - (m_index > i ? 1 : 0);
        emit namesChanged();
        choose();
        return;
    }
}

void Players::choose() {
    QList<PlayerState> states, held;
    QList<int> heldAt; // where each of the locked program's players is in the whole list
    for (int i = 0; i < m_entries.size(); ++i) {
        const Entry &entry = m_entries.at(i);
        states.append({entry.player->playing(), entry.started, !entry.player->title().isEmpty()});
        if (lockKeyOf(entry.player->service()) == m_lockKey) {
            held.append(states.last());
            heldAt.append(i);
        }
    }
    // While the locked player is away, the others are followed as usual.
    m_index = held.isEmpty() ? choosePlayer(states, m_index, m_picked)
                             : heldAt.at(choosePlayer(held, heldAt.indexOf(m_index), -1));
    if (current() != m_shown) {
        m_shown = current();
        if (m_shown) {
            m_shown->pollPosition();
        }
    }
    emit currentChanged();
    emit trackChanged();
}
