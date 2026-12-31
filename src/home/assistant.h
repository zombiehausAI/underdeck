#pragma once

#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QObject>
#include <QTimer>
#include <QUrl>
#include <QVariantList>

// The lights and switches of a Home Assistant server the user names. Nothing is sent until
// they give its address and a token.
class HomeAssistant : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool connected READ connected NOTIFY changed)     // an address and token are stored
    Q_PROPERTY(QVariantList chosen READ chosen NOTIFY changed)   // id, name, on
    Q_PROPERTY(QVariantList choices READ choices NOTIFY changed) // name (the id), label, current
    Q_PROPERTY(QString status READ status NOTIFY changed)        // why there is nothing, or empty

public:
    explicit HomeAssistant(QObject *parent = nullptr);

    bool connected() const;
    QVariantList chosen() const;
    QVariantList choices() const;
    QString status() const { return m_status; }

    // Returns what is wrong with them, or empty once they are stored.
    Q_INVOKABLE QString connectTo(const QString &address, const QString &token);
    Q_INVOKABLE void forget();
    Q_INVOKABLE void toggle(const QString &id); // puts a device on the tile, or takes it off
    Q_INVOKABLE void press(const QString &id);  // switches it
    Q_INVOKABLE void watch(bool on);            // states are only asked for while shown
    void refresh();

signals:
    void changed();

private:
    struct Entity {
        QString id, name;
        bool on = false;
    };
    QNetworkRequest request(const QString &path) const;
    void read(const QByteArray &json);

    QNetworkAccessManager m_network;
    QTimer m_timer;
    QList<Entity> m_entities;
    QString m_status;
    int m_watchers = 0;
    bool m_asking = false;
};
