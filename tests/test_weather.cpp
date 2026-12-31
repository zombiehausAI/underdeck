#include "weather/forecast.h"

#include <QTest>

class WeatherTest : public QObject {
    Q_OBJECT

private slots:
    void readsPlaces() {
        const QList<Place> places = readPlaces("{\"results\":[{\"name\":\"Oslo\",\"admin1\":\"Oslo\","
            "\"country\":\"Norway\",\"latitude\":59.9,\"longitude\":10.7},{\"name\":\"Nowhere\"}]}");
        QCOMPARE(places.size(), 1);
        QCOMPARE(places[0].label, "Oslo, Norway");
        QCOMPARE(places[0].longitude, 10.7);
        QVERIFY(readPlaces("nonsense").isEmpty());
    }

    void readsOpenStreetMapAndNarrows() {
        const QList<Place> places = readOsmPlaces("[{\"name\":\"Ham\",\"lat\":\"51.1\",\"lon\":\"-1.5\","
            "\"address\":{\"county\":\"Wiltshire\",\"state\":\"England\",\"country\":\"United Kingdom\"}},"
            "{\"name\":\"Broken\"}]");
        QCOMPARE(places.size(), 1);
        QCOMPARE(places[0].label, "Ham, Wiltshire, England, United Kingdom");
        QCOMPARE(places[0].longitude, -1.5);
        QCOMPARE(matching(places, "Ham, wiltshire, kingdom").size(), 1);
        QVERIFY(matching(places, "Ham, Kent").isEmpty());
        QCOMPARE(matching(places, "Ham").size(), 1);
    }

    void readsTheWeather() {
        const auto now = readNow("{\"current\":{\"temperature_2m\":-3.4,\"weather_code\":73}}");
        QVERIFY(now);
        QCOMPARE(now->celsius, -3.4);
        QCOMPARE(skyName(now->code), "Snow");
        QCOMPARE(skyName(81), "Rain");
        QVERIFY(!readNow("{}"));
    }
};

QTEST_GUILESS_MAIN(WeatherTest)
#include "test_weather.moc"
