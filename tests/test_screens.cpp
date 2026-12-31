#include "app/screens.h"

#include <QTest>

class ScreensTest : public QObject {
    Q_OBJECT

private slots:
    void findsTheEdgeByModel() {
        QCOMPARE(chooseScreen({{"DP-1", "Monitor"}, {"HDMI-A-1", "XENEON EDGE"}}, {}), 1);
        // The connector it is plugged into does not matter.
        QCOMPARE(chooseScreen({{"DP-3", "XENEON EDGE/0x01"}, {"HDMI-A-1", "Monitor"}}, {}), 0);
    }

    void waitsWhenThereIsNoEdge() {
        QCOMPARE(chooseScreen({{"HDMI-A-1", "Monitor"}}, {}), -1);
        QCOMPARE(chooseScreen({}, {}), -1);
    }

    void remembersTheChosenScreen() {
        const QList<ScreenInfo> screens{{"DP-1", "Monitor"}, {"DP-2", "Monitor"}, {"HDMI-A-1", "XENEON EDGE"}};
        QCOMPARE(chooseScreen(screens, {}, "Monitor", "DP-2"), 1);
        // Moved to another port: still the same model.
        QCOMPARE(chooseScreen(screens, {}, "Monitor", "DP-9"), 0);
        // Unplugged: wait for it, even with an Edge present.
        QCOMPARE(chooseScreen(screens, {}, "Television", "DP-9"), -1);
    }

    void aNamedConnectorWins() {
        const QList<ScreenInfo> screens{{"DP-1", "Monitor"}, {"HDMI-A-1", "XENEON EDGE"}};
        QCOMPARE(chooseScreen(screens, "DP-1"), 0);
        QCOMPARE(chooseScreen(screens, "DP-9"), -1);
    }
};

QTEST_GUILESS_MAIN(ScreensTest)
#include "test_screens.moc"
