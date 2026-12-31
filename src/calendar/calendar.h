#pragma once

#include <QNetworkAccessManager>
#include <QObject>
#include <QTimer>
#include <QVariantList>

// The user's calendars, from the addresses their calendar service gives out (or .ics files).
class Calendar : public QObject {
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY changed)             // calendars added
    Q_PROPERTY(QVariantList events READ events NOTIFY changed)  // title, start, end, allDay
    Q_PROPERTY(QString status READ status NOTIFY changed)       // what went wrong, if anything

public:
    explicit Calendar(QObject *parent = nullptr);

    int count() const;
    QVariantList events() const { return m_events; }
    QString status() const { return m_status; }

    Q_INVOKABLE bool add(const QString &address); // false when it is not an address
    Q_INVOKABLE void removeAll();
    Q_INVOKABLE void openingWindow() { emit opening(); }
    void refresh();

signals:
    void changed();
    void opening(); // a window is about to be shown, which belongs on the main screen

private:
    QStringList addresses() const;
    void fetch(const QString &address);
    void publish();

    QNetworkAccessManager m_network;
    QTimer m_fetch, m_tidy;
    QHash<QString, QByteArray> m_files;
    QVariantList m_events;
    QString m_status;
};
