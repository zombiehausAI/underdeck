#include "app/placement.h"

#include <QTest>

class PlacementTest : public QObject {
    Q_OBJECT

private slots:
    void choosesTheLargestOtherScreen() {
        const QList<ScreenArea> screens{{"DP-2", 400}, {"DP-1", 500}, {"HDMI-A-1", 100}};
        QCOMPARE(launchScreen(screens, "HDMI-A-1"), "DP-1");
        QCOMPARE(launchScreen(screens, "DP-1"), "DP-2");
        QCOMPARE(launchScreen({{"HDMI-A-1", 100}}, "HDMI-A-1"), "");
    }

    void writesScreenNamesAsData() {
        const QString script = placementScript("a\"b", "DP-1", 42);
        QVERIFY(script.startsWith("const [from, fallback] = [\"a\\\"b\",\"DP-1\"];"));
        QVERIFY(script.contains("Date.now() > 42 "));
    }
};

QTEST_GUILESS_MAIN(PlacementTest)
#include "test_placement.moc"
