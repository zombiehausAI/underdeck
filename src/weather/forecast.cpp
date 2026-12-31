#include "weather/forecast.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStringList>
#include <algorithm>

namespace {
QString joined(const QStringList &parts) {
    QStringList label;
    for (const QString &part : parts) {
        if (!part.isEmpty() && !label.contains(part)) {
            label << part;
        }
    }
    return label.join(", ");
}
}

QList<Place> readPlaces(const QByteArray &json) {
    QList<Place> places;
    for (const QJsonValue &value : QJsonDocument::fromJson(json).object().value("results").toArray()) {
        const QJsonObject found = value.toObject();
        const QString label = joined({found.value("name").toString(), found.value("admin1").toString(),
                                      found.value("country").toString()});
        if (!label.isEmpty() && found.value("latitude").isDouble() && found.value("longitude").isDouble()) {
            places.append({label, found.value("latitude").toDouble(), found.value("longitude").toDouble()});
        }
    }
    return places;
}

QList<Place> readOsmPlaces(const QByteArray &json) {
    QList<Place> places;
    for (const QJsonValue &value : QJsonDocument::fromJson(json).array()) {
        const QJsonObject found = value.toObject();
        const QJsonObject address = found.value("address").toObject();
        const QString label = joined({found.value("name").toString(), address.value("county").toString(),
                                      address.value("state").toString(), address.value("country").toString()});
        bool north = false, east = false; // coordinates arrive as text
        const double latitude = found.value("lat").toString().toDouble(&north);
        const double longitude = found.value("lon").toString().toDouble(&east);
        if (!label.isEmpty() && north && east) {
            places.append({label, latitude, longitude});
        }
    }
    return places;
}

QList<Place> matching(const QList<Place> &places, const QString &typed) {
    const QStringList further = typed.split(u',', Qt::SkipEmptyParts).mid(1);
    QList<Place> kept;
    for (const Place &place : places) {
        if (std::all_of(further.begin(), further.end(), [&](const QString &part) {
                return place.label.contains(part.trimmed(), Qt::CaseInsensitive);
            })) {
            kept.append(place);
        }
    }
    return kept;
}

std::optional<Now> readNow(const QByteArray &json) {
    const QJsonObject current = QJsonDocument::fromJson(json).object().value("current").toObject();
    const QJsonValue temperature = current.value("temperature_2m");
    if (!temperature.isDouble()) {
        return std::nullopt;
    }
    return Now{temperature.toDouble(), current.value("weather_code").toInt()};
}

QString skyName(int code) {
    if (code == 0) {
        return QStringLiteral("Clear");
    }
    if (code <= 2) {
        return QStringLiteral("Partly cloudy");
    }
    if (code == 3) {
        return QStringLiteral("Cloudy");
    }
    if (code <= 48) {
        return QStringLiteral("Fog");
    }
    if (code <= 67 || (code >= 80 && code <= 82)) {
        return QStringLiteral("Rain");
    }
    if (code <= 77 || code == 85 || code == 86) {
        return QStringLiteral("Snow");
    }
    return QStringLiteral("Thunder");
}
