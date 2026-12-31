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

// Without this the bus would start a real notification service, which outlives the test.
class FakeNotifications : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.Notifications")
    Q_PROPERTY(bool Inhibited READ inhibited)

public:
    bool inhibited() const { return false; }
};

class ActionsTest : public QObject {
    Q_OBJECT

private slots:
    void holdsAndReleasesAndLocks() {
        FakeScreenSaver desktop;
        QDBusConnection bus = QDBusConnection::sessionBus();
        QVERIFY(bus.registerService("org.freedesktop.ScreenSaver"));
        QVERIFY(bus.registerObject("/org/freedesktop/ScreenSaver", &desktop, QDBusConnection::ExportAllSlots));
        FakeNotifications notifications;
        QVERIFY(bus.registerService("org.freedesktop.Notifications"));
        QVERIFY(bus.registerObject("/org/freedesktop/Notifications", &notifications,
                                   QDBusConnection::ExportAllProperties));
        Actions actions;
        actions.toggleAwake();
        QVERIFY(actions.awake());
        QCOMPARE(desktop.held, 7u);
        actions.toggleAwake();
        QVERIFY(!actions.awake());
        QCOMPARE(desktop.held, 0u);
        actions.lock();
        QCOMPARE(desktop.locks, 1);
        QTRY_VERIFY(actions.canQuiet()); // learnt without waiting at startup
    }
};

QTEST_GUILESS_MAIN(ActionsTest)
#include "test_actions.moc"
