#pragma once

#include <QByteArray>
#include <QList>
#include <QString>
#include <optional>

// Reading Open-Meteo's answers, kept apart from the network so it can be tested.
struct Place {
    QString label; // "Town, Region, Country"
    double latitude = 0, longitude = 0;
};

struct Now {
    double celsius = 0;
    int code = 0; // WMO weather code
};

QList<Place> readPlaces(const QByteArray &json);
QList<Place> readOsmPlaces(const QByteArray &json); // OpenStreetMap's search, which knows more places
// The places whose names also hold each further part of "town, region, country".
QList<Place> matching(const QList<Place> &places, const QString &typed);
std::optional<Now> readNow(const QByteArray &json);
QString skyName(int code);
