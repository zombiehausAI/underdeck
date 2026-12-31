#include "app/actions.h"

#include <QDBusConnection>
#include <QTest>

// Stands in for the desktop on a private bus.
class FakeScreenSaver : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.ScreenSaver")

public:
    uint held = 0;
    int locks = 0;

public slots:
    uint Inhibit(const QString &, const QString &) { return held = 7; }
    void UnInhibit(uint cookie) { held = cookie == held ? 0 : held; }
    void Lock() { ++locks; }
};

class ActionsTest : public QObject {
    Q_OBJECT

private slots:
    void holdsAndReleasesAndLocks() {
        FakeScreenSaver desktop;
        QDBusConnection bus = QDBusConnection::sessionBus();
        QVERIFY(bus.registerService("org.freedesktop.ScreenSaver"));
        QVERIFY(bus.registerObject("/org/freedesktop/ScreenSaver", &desktop, QDBusConnection::ExportAllSlots));
        Actions actions;
        actions.toggleAwake();
        QVERIFY(actions.awake());
        QCOMPARE(desktop.held, 7u);
        actions.toggleAwake();
        QVERIFY(!actions.awake());
        QCOMPARE(desktop.held, 0u);
        actions.lock();
        QCOMPARE(desktop.locks, 1);
        QVERIFY(!actions.canQuiet()); // no notification service here
    }
};

QTEST_GUILESS_MAIN(ActionsTest)
#include "test_actions.moc"
