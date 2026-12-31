#include "weather/weather.h"

#include <QNetworkReply>
#include <QSettings>
#include <QUrlQuery>

namespace {
QSettings settings() {
    return QSettings(QStringLiteral("underdeck"), QStringLiteral("underdeck"));
}
}

Weather::Weather(QObject *parent) : QObject(parent) {
    m_timer.setInterval(30 * 60 * 1000);
    connect(&m_timer, &QTimer::timeout, this, &Weather::refresh);
    m_timer.start();
}

QString Weather::place() const {
    return settings().value("weather/place").toString();
}

QString Weather::text() const {
    if (!m_now || place().isEmpty()) {
        return {};
    }
    const double degrees = fahrenheit() ? m_now->celsius * 9 / 5 + 32 : m_now->celsius;
    return QStringLiteral("%1° %2").arg(qRound(degrees)).arg(skyName(m_now->code));
}

QVariantList Weather::found() const {
    QVariantList names;
    for (const Place &place : m_found) {
        names << place.label;
    }
    return names;
}

bool Weather::fahrenheit() const {
    // Until it is set, follow what was chosen for temperatures in general.
    return settings().value("units/weatherFahrenheit", settings().value("units/fahrenheit", false)).toBool();
}

void Weather::setFahrenheit(bool on) {
    settings().setValue("units/weatherFahrenheit", on);
    emit changed();
}

void Weather::get(const QUrl &url, std::function<void(const QByteArray &)> then) {
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, "underdeck");
    request.setTransferTimeout(15000);
    QNetworkReply *reply = m_network.get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply, then = std::move(then)] {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            m_status = QStringLiteral("Could not reach the weather service.");
            emit changed();
            return;
        }
        then(reply->read(256 * 1024));
    });
}

void Weather::show(const QList<Place> &places) {
    m_found = places.mid(0, 20);
    m_status = m_found.isEmpty() ? QStringLiteral("Not found. Try a nearby town or your postal code.") : QString();
    emit changed();
}

void Weather::search(const QString &typed) {
    const QString name = typed.section(u',', 0, 0).trimmed();
    if (name.size() < 2) {
        return;
    }
    QUrl url(QStringLiteral("https://geocoding-api.open-meteo.com/v1/search"));
    url.setQuery(QUrlQuery{{"name", name}, {"count", "100"}});
    m_status = QStringLiteral("Searching…");
    m_found.clear();
    emit changed();
    get(url, [this, typed](const QByteArray &json) {
        const QList<Place> places = matching(readPlaces(json), typed);
        places.isEmpty() ? searchOsm(typed) : show(places);
    });
}

void Weather::searchOsm(const QString &typed) {
    QUrl url(QStringLiteral("https://nominatim.openstreetmap.org/search"));
    url.setQuery(QUrlQuery{{"q", typed.trimmed()}, {"format", "jsonv2"}, {"addressdetails", "1"}, {"limit", "20"}});
    get(url, [this](const QByteArray &json) { show(readOsmPlaces(json)); });
}

void Weather::choose(int index) {
    if (index < 0 || index >= m_found.size()) {
        return;
    }
    const Place place = m_found.at(index);
    settings().setValue("weather/place", place.label);
    settings().setValue("weather/latitude", place.latitude);
    settings().setValue("weather/longitude", place.longitude);
    m_found.clear();
    m_now.reset();
    emit changed();
    refresh();
}

void Weather::remove() {
    settings().remove("weather");
    m_found.clear();
    m_now.reset();
    m_status.clear();
    emit changed();
}

void Weather::refresh() {
    if (place().isEmpty()) {
        return;
    }
    QUrl url(QStringLiteral("https://api.open-meteo.com/v1/forecast"));
    url.setQuery(QUrlQuery{{"latitude", settings().value("weather/latitude").toString()},
                           {"longitude", settings().value("weather/longitude").toString()},
                           {"current", "temperature_2m,weather_code"}});
    get(url, [this](const QByteArray &json) {
        m_now = readNow(json);
        m_status.clear();
        emit changed();
    });
}
