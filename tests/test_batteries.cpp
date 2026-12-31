#include "power/batteries.h"

#include <QSignalSpy>
#include <QTest>

// Stand-ins for UPower and two of its devices.
class FakeUPower : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.UPower")

public:
    QList<QDBusObjectPath> paths;

public slots:
    QList<QDBusObjectPath> EnumerateDevices() { return paths; }
};

class FakeDevice : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.UPower.Device")
    Q_PROPERTY(QString Model MEMBER model)
    Q_PROPERTY(double Percentage MEMBER percentage)
    Q_PROPERTY(uint State MEMBER state)
    Q_PROPERTY(uint BatteryLevel MEMBER level)
    Q_PROPERTY(bool PowerSupply MEMBER supply)
    Q_PROPERTY(bool IsPresent MEMBER present)

public:
    QString model;
    double percentage = 0;
    uint state = 2, level = 1;
    bool supply = false, present = true;
};

class BatteriesTest : public QObject {
    Q_OBJECT

private slots:
    void listsDevicesButNotTheComputer() {
        QDBusConnection bus = QDBusConnection::sessionBus();
        QVERIFY(bus.registerService("org.freedesktop.UPower"));
        FakeUPower upower;
        FakeDevice pad, mouse, own;
        pad.model = "Controller";
        pad.percentage = 12;
        mouse.model = "Mouse";
        mouse.level = 6; // only roughly known
        own.supply = true;
        own.percentage = 80;
        upower.paths = {QDBusObjectPath("/a"), QDBusObjectPath("/b"), QDBusObjectPath("/c")};
        QVERIFY(bus.registerObject("/org/freedesktop/UPower", &upower, QDBusConnection::ExportAllSlots));
        QVERIFY(bus.registerObject("/a", &pad, QDBusConnection::ExportAllProperties));
        QVERIFY(bus.registerObject("/b", &mouse, QDBusConnection::ExportAllProperties));
        QVERIFY(bus.registerObject("/c", &own, QDBusConnection::ExportAllProperties));

        Batteries batteries(bus);
        QTRY_COMPARE(batteries.devices().size(), 2);
        const QVariantMap first = batteries.devices().first().toMap();
        QCOMPARE(first["name"].toString(), "Controller");
        QCOMPARE(first["level"].toInt(), 12);
        QVERIFY(first["low"].toBool());
        QCOMPARE(batteries.devices().last().toMap()["rough"].toString(), "Fine");

        upower.paths.clear(); // unplugged
        batteries.refresh();
        QTRY_VERIFY(batteries.devices().isEmpty());
    }
};

QTEST_GUILESS_MAIN(BatteriesTest)
#include "test_batteries.moc"
