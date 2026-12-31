#include "games/gamemode.h"

#include <QTest>

class FakeGameMode : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "com.feralinteractive.GameMode")
    Q_PROPERTY(int ClientCount MEMBER clients)

public:
    int clients = 2;
};

class GameModeTest : public QObject {
    Q_OBJECT

private slots:
    void asksWithoutStartingIt() {
        QDBusConnection bus = QDBusConnection::sessionBus();
        int said = -1;
        askGameMode(bus, this, [&](int clients) { said = clients; });
        QTRY_COMPARE(said, 0); // not running

        FakeGameMode fake;
        QVERIFY(bus.registerService("com.feralinteractive.GameMode"));
        QVERIFY(bus.registerObject("/com/feralinteractive/GameMode", &fake, QDBusConnection::ExportAllProperties));
        askGameMode(bus, this, [&](int clients) { said = clients; });
        QTRY_COMPARE(said, 2);
    }
};

QTEST_GUILESS_MAIN(GameModeTest)
#include "test_gamemode.moc"
