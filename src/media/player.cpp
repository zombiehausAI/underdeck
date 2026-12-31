#include "media/player.h"

#include <QDBusArgument>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>

namespace {
const QString kPath = QStringLiteral("/org/mpris/MediaPlayer2");
const QString kRoot = QStringLiteral("org.mpris.MediaPlayer2");
const QString kPlayer = QStringLiteral("org.mpris.MediaPlayer2.Player");
const QString kProperties = QStringLiteral("org.freedesktop.DBus.Properties");

template <typename Handler>
void whenDone(const QDBusPendingCall &call, QObject *context, Handler handler) {
    auto *watcher = new QDBusPendingCallWatcher(call, context);
    QObject::connect(watcher, &QDBusPendingCallWatcher::finished, context, [handler](QDBusPendingCallWatcher *done) {
        handler(done);
        done->deleteLater();
    });
}
}

Player::Player(QDBusConnection bus, QString service, QObject *parent)
    : QObject(parent), m_bus(std::move(bus)), m_service(std::move(service)) {
    // Until the player says what it is called, use the end of its bus name.
    m_name = m_service.section(QLatin1Char('.'), 3, 3);
    m_bus.connect(m_service, kPath, kProperties, QStringLiteral("PropertiesChanged"), this,
                  SLOT(onPropertiesChanged(QString, QVariantMap, QStringList)));
    m_bus.connect(m_service, kPath, kPlayer, QStringLiteral("Seeked"), this, SLOT(onSeeked(qlonglong)));
    fetch(kRoot);
    fetch(kPlayer);
}

void Player::seek(qint64 milliseconds) {
    if (!canSeek() || m_trackId.isEmpty()) {
        return;
    }
    const qint64 target = qBound<qint64>(0, milliseconds, m_length);
    call(QStringLiteral("SetPosition"), {QVariant::fromValue(QDBusObjectPath(m_trackId)), qlonglong(target * 1000)});
    setPosition(target);
}

void Player::setVolume(double volume) {
    if (m_volume < 0) {
        return;
    }
    m_volume = std::clamp(volume, 0.0, 1.0);
    QDBusMessage message = QDBusMessage::createMethodCall(m_service, kPath, kProperties, QStringLiteral("Set"));
    message << kPlayer << QStringLiteral("Volume") << QVariant::fromValue(QDBusVariant(m_volume));
    m_bus.asyncCall(message);
    emit changed();
}

void Player::call(const QString &method, const QVariantList &arguments) {
    QDBusMessage message = QDBusMessage::createMethodCall(m_service, kPath, kPlayer, method);
    message.setArguments(arguments);
    m_bus.asyncCall(message);
}

void Player::fetch(const QString &interface) {
    QDBusMessage message = QDBusMessage::createMethodCall(m_service, kPath, kProperties, QStringLiteral("GetAll"));
    message << interface;
    whenDone(m_bus.asyncCall(message), this, [this](QDBusPendingCallWatcher *done) {
        const QDBusPendingReply<QVariantMap> reply = *done;
        if (!reply.isError()) {
            apply(reply.value());
        }
    });
}

void Player::pollPosition() {
    QDBusMessage message = QDBusMessage::createMethodCall(m_service, kPath, kProperties, QStringLiteral("Get"));
    message << kPlayer << QStringLiteral("Position");
    whenDone(m_bus.asyncCall(message), this, [this](QDBusPendingCallWatcher *done) {
        const QDBusPendingReply<QDBusVariant> reply = *done;
        if (!reply.isError()) {
            setPosition(reply.value().variant().toLongLong() / 1000);
        }
    });
}

void Player::onPropertiesChanged(const QString &interface, const QVariantMap &values, const QStringList &invalidated) {
    apply(values);
    if (!invalidated.isEmpty()) {
        fetch(interface);
    }
}

void Player::onSeeked(qlonglong microseconds) {
    setPosition(microseconds / 1000);
}

void Player::apply(const QVariantMap &values) {
    const bool wasPlaying = playing();
    const auto text = [&](const char *key, QString &target) {
        if (values.contains(QLatin1String(key))) {
            target = values.value(QLatin1String(key)).toString();
        }
    };
    const auto flag = [&](const char *key, bool &target) {
        if (values.contains(QLatin1String(key))) {
            target = values.value(QLatin1String(key)).toBool();
        }
    };
    text("Identity", m_name);
    if (values.contains(QStringLiteral("Volume"))) {
        m_volume = values.value(QStringLiteral("Volume")).toDouble();
    }
    text("PlaybackStatus", m_status);
    flag("CanGoPrevious", m_canPrevious);
    flag("CanGoNext", m_canNext);
    flag("CanSeek", m_canSeek);
    if (values.contains(QStringLiteral("Metadata"))) {
        applyMetadata(qdbus_cast<QVariantMap>(values.value(QStringLiteral("Metadata"))));
    }
    if (values.contains(QStringLiteral("Position"))) {
        setPosition(values.value(QStringLiteral("Position")).toLongLong() / 1000);
    }
    emit changed();
    if (!wasPlaying && playing()) {
        emit startedPlaying();
    }
}

void Player::applyMetadata(const QVariantMap &metadata) {
    const QVariant id = metadata.value(QStringLiteral("mpris:trackid"));
    const QString trackId = id.canConvert<QDBusObjectPath>() && id.metaType() == QMetaType::fromType<QDBusObjectPath>()
        ? id.value<QDBusObjectPath>().path()
        : id.toString();
    const QString title = metadata.value(QStringLiteral("xesam:title")).toString();
    if (trackId != m_trackId || title != m_title) {
        setPosition(0);
    }
    m_trackId = trackId;
    m_title = title;
    m_artist = qdbus_cast<QStringList>(metadata.value(QStringLiteral("xesam:artist"))).join(QStringLiteral(", "));
    m_artUrl = metadata.value(QStringLiteral("mpris:artUrl")).toString();
    m_length = metadata.value(QStringLiteral("mpris:length")).toLongLong() / 1000;
}

void Player::setPosition(qint64 milliseconds) {
    if (milliseconds != m_position) {
        m_position = milliseconds;
        emit positionChanged();
    }
}
