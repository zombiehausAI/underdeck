#pragma once

#include <QDBusConnection>
#include <QObject>
#include <QVariantMap>

// One MPRIS player on the session bus. Every call is asynchronous, so a player that hangs
// cannot freeze the dashboard.
class Player : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString name READ name NOTIFY changed)
    Q_PROPERTY(QString title READ title NOTIFY changed)
    Q_PROPERTY(QString artist READ artist NOTIFY changed)
    Q_PROPERTY(bool playing READ playing NOTIFY changed)
    Q_PROPERTY(bool canPrevious READ canPrevious NOTIFY changed)
    Q_PROPERTY(bool canNext READ canNext NOTIFY changed)
    Q_PROPERTY(bool canSeek READ canSeek NOTIFY changed)
    Q_PROPERTY(qint64 length READ length NOTIFY changed)
    Q_PROPERTY(qint64 position READ position NOTIFY positionChanged)
    Q_PROPERTY(double volume READ volume NOTIFY changed) // below 0 when the player has none

public:
    Player(QDBusConnection bus, QString service, QObject *parent = nullptr);

    QString service() const { return m_service; }
    QString name() const { return m_name; }
    QString title() const { return m_title; }
    QString artist() const { return m_artist; }
    QString artUrl() const { return m_artUrl; }
    bool playing() const { return m_status == QLatin1String("Playing"); }
    bool canPrevious() const { return m_canPrevious; }
    bool canNext() const { return m_canNext; }
    bool canSeek() const { return m_canSeek && m_length > 0; }
    qint64 length() const { return m_length; }     // milliseconds
    qint64 position() const { return m_position; } // milliseconds

    Q_INVOKABLE void playPause() { call(QStringLiteral("PlayPause")); }
    Q_INVOKABLE void next() { call(QStringLiteral("Next")); }
    Q_INVOKABLE void previous() { call(QStringLiteral("Previous")); }
    Q_INVOKABLE void seek(qint64 milliseconds);
    double volume() const { return m_volume; }
    Q_INVOKABLE void setVolume(double volume);
    void pollPosition();

signals:
    void changed();
    void positionChanged();
    void startedPlaying();

private slots:
    void onPropertiesChanged(const QString &interface, const QVariantMap &values, const QStringList &invalidated);
    void onSeeked(qlonglong microseconds);

private:
    void call(const QString &method, const QVariantList &arguments = {});
    void fetch(const QString &interface);
    void apply(const QVariantMap &values);
    void applyMetadata(const QVariantMap &metadata);
    void setPosition(qint64 milliseconds);

    QDBusConnection m_bus;
    QString m_service, m_name, m_title, m_artist, m_artUrl, m_trackId, m_status;
    qint64 m_length = 0;
    qint64 m_position = 0;
    double m_volume = -1;
    bool m_canPrevious = false;
    bool m_canNext = false;
    bool m_canSeek = false;
};
