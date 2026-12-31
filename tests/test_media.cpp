#include "media/cover.h"
#include "media/selection.h"

#include <QTest>

class MediaTest : public QObject {
    Q_OBJECT

private slots:
    void followsWhatStartedLast() {
        QCOMPARE(choosePlayer({{true, 1}, {true, 2}}, 0, -1), 1);
        QCOMPARE(choosePlayer({{true, 3}, {false, 4}}, 1, -1), 0);
    }

    void staysPutWhenAllArePaused() {
        QCOMPARE(choosePlayer({{false, 0}, {false, 0}}, 1, -1), 1);
        QCOMPARE(choosePlayer({{false, 0}}, -1, -1), 0);
        QCOMPARE(choosePlayer({}, 2, 1), -1);
    }

    void passesOverAPlayerWithNothingLoaded() {
        QCOMPARE(choosePlayer({{false, 0, false}, {false, 0, true}}, 0, -1), 1);
    }

    void thePickedPlayerWins() {
        QCOMPARE(choosePlayer({{true, 1}, {false, 0}}, 0, 1), 1);
    }

    void takesTheStrongColourFromACover() {
        QImage red(64, 64, QImage::Format_RGB32);
        red.fill(Qt::red);
        QCOMPARE(coloursFrom(red).first.hsvHue(), 15);
        QImage grey(64, 64, QImage::Format_RGB32);
        grey.fill(Qt::gray);
        const QColor found = coloursFrom(grey).first;
        QVERIFY2(found.hsvSaturation() < 30, qPrintable(found.name()));
    }

    void refusesTheNetworkWhenTurnedOff() {
        Cover cover(false);
        cover.load(QStringLiteral("https://example.invalid/cover.jpg"));
        QVERIFY(cover.source().isEmpty());
    }

    void loadsAnEmbeddedCover() {
        Cover cover(false);
        cover.load(QStringLiteral("data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAYAAAAfFcSJ"
                                  "AAAADUlEQVR42mP8z8DwHwAFBQIAX8jx0gAAAABJRU5ErkJggg=="));
        QVERIFY(!cover.source().isEmpty());
    }
};

QTEST_GUILESS_MAIN(MediaTest)
#include "test_media.moc"
