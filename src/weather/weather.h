#pragma once

#include "weather/forecast.h"

#include <QNetworkAccessManager>
#include <QObject>
#include <QTimer>
#include <QVariantList>

// The weather where the user says they are. Nothing is sent until they search for a town: the
// search text goes to open-meteo.com (and to OpenStreetMap if that finds nothing), and
// afterwards only the chosen coordinates go to open-meteo.com.
class Weather : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString text READ text NOTIFY changed)      // "12° Cloudy", or empty
    // The weather's own unit, apart from the one the hardware readings use.
    Q_PROPERTY(bool fahrenheit READ fahrenheit WRITE setFahrenheit NOTIFY changed)
    Q_PROPERTY(QString place READ place NOTIFY changed)    // the chosen town, or empty
    Q_PROPERTY(QVariantList found READ found NOTIFY changed) // names from the last search
    Q_PROPERTY(QString status READ status NOTIFY changed)

public:
    explicit Weather(QObject *parent = nullptr);

    QString text() const;
    QString place() const;
    QVariantList found() const;
    QString status() const { return m_status; }
    bool fahrenheit() const;
    void setFahrenheit(bool on);

    Q_INVOKABLE void search(const QString &name);
    Q_INVOKABLE void choose(int index);
    Q_INVOKABLE void remove();
    void refresh();

signals:
    void changed();

private:
    void searchOsm(const QString &typed);
    void show(const QList<Place> &places);
    void get(const QUrl &url, std::function<void(const QByteArray &)> then);

    QNetworkAccessManager m_network;
    QTimer m_timer;
    QList<Place> m_found;
    std::optional<Now> m_now;
    QString m_status;
};
