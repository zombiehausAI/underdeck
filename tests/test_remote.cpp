#include "app/typing.h"
#include "input/keylabels.h"
#include "input/remote.h"

#include <QDBusConnection>
#include <QDBusContext>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QFile>
#include <QPointingDevice>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickView>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>
#include <xkbcommon/xkbcommon.h>

// Stands in for the desktop's portal, and writes down what it is asked to type.
class Portal : public QObject, protected QDBusContext {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.portal.RemoteDesktop")

public:
    QDBusConnection bus = QDBusConnection::connectToBus(QDBusConnection::SessionBus, "portal");
    QStringList sent, tokens;
    uint answer = 0; // what the user says to Start

public slots:
    void CreateSession(const QVariantMap &options) {
        reply(options, 0, {{"session_handle", "/org/freedesktop/portal/desktop/session/test"}});
    }
    void SelectDevices(const QDBusObjectPath &, const QVariantMap &options) {
        tokens << options.value("restore_token").toString();
        reply(options, 0, {});
    }
    void Start(const QDBusObjectPath &, const QString &, const QVariantMap &options) {
        reply(options, answer, {{"restore_token", "again"}});
    }
    void NotifyKeyboardKeycode(const QDBusObjectPath &, const QVariantMap &, int code, uint down) {
        sent << QStringLiteral("key %1 %2").arg(code).arg(down);
    }
    void NotifyPointerButton(const QDBusObjectPath &, const QVariantMap &, int code, uint down) {
        sent << QStringLiteral("button %1 %2").arg(code).arg(down);
    }

private:
    void reply(const QVariantMap &options, uint response, const QVariantMap &results) {
        QString sender = message().service().mid(1);
        sender.replace('.', '_');
        QDBusMessage signal = QDBusMessage::createSignal(
            QStringLiteral("/org/freedesktop/portal/desktop/request/%1/%2")
                .arg(sender, options.value("handle_token").toString()),
            "org.freedesktop.portal.Request", "Response");
        signal << response << results;
        bus.send(signal);
    }
};

// Writes down what the touchpad and keys ask of the computer.
class Recorder : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString state MEMBER state CONSTANT)

public:
    QString state = "ready";
    QStringList sent;

    Q_INVOKABLE void open() { sent << "open"; }
    Q_INVOKABLE void close() {}
    Q_INVOKABLE void key(int code, bool down) { sent << QStringLiteral("key %1 %2").arg(code).arg(down); }
    Q_INVOKABLE void button(int code, bool down) { sent << QStringLiteral("button %1 %2").arg(code).arg(down); }
    Q_INVOKABLE void move(double dx, double) { sent << (dx > 0 ? "move right" : "move"); }
    Q_INVOKABLE void scroll(double, double dy) { sent << (dy > 0 ? "scroll down" : "scroll up"); }
    Q_INVOKABLE void scrollEnd() { sent << "scroll end"; }
};

class RemoteTest : public QObject {
    Q_OBJECT
    QTemporaryDir m_config;

private slots:
    void initTestCase() { qputenv("XDG_CONFIG_HOME", m_config.path().toUtf8()); }

    void asksThenTypesAndLetsGo() {
        Portal portal;
        QVERIFY(portal.bus.registerObject("/org/freedesktop/portal/desktop", &portal,
                                          QDBusConnection::ExportAllSlots));
        QVERIFY(portal.bus.registerService("org.freedesktop.portal.Desktop"));
        Remote remote;
        remote.key(30, true); // nothing before it is allowed
        remote.open();
        QTRY_COMPARE(remote.state(), "ready");
        remote.key(30, true);
        remote.key(30, true); // already down
        remote.button(0x110, true);
        remote.close();
        QCOMPARE(remote.state(), "idle");
        QTRY_COMPARE(portal.sent, (QStringList{"key 30 1", "button 272 1", "key 30 0", "button 272 0"}));

        remote.open(); // with the token it was given
        QTRY_COMPARE(remote.state(), "ready");
        QCOMPARE(portal.tokens.last(), "again");
        remote.close();

        portal.answer = 1;
        remote.open();
        QTRY_COMPARE(remote.state(), "refused");
    }

    void labelsFollowTheLayout() {
        xkb_context *context = xkb_context_new(XKB_CONTEXT_NO_FLAGS);
        const xkb_rule_names names{"evdev", "pc105", "de", "", ""};
        xkb_keymap *keymap = xkb_keymap_new_from_names(context, &names, XKB_KEYMAP_COMPILE_NO_FLAGS);
        QVERIFY(keymap);
        KeyLabels labels;
        labels.load(keymap);
        QCOMPARE(labels.all().value("21").toStringList(), (QStringList{"z", "Z"})); // US "y"
        QCOMPARE(labels.all().value("3").toStringList(), (QStringList{"2", "\""}));
        QVERIFY(!labels.all().contains("1")); // Escape types nothing to show
        xkb_keymap_unref(keymap);
        xkb_context_unref(context);
    }

    // The view must be able to ask for the layout and then for permission.
    void opensFromTheScreen() {
        QTemporaryDir dir;
        QFile scene(dir.filePath("Scene.qml"));
        QVERIFY(scene.open(QIODevice::WriteOnly));
        const QByteArray from = QByteArray("import \"file://") + QML_DIR + "\"\n";
        scene.write("import QtQuick\n" + from +
            "Item {\n width: 2560; height: 720\n Theme { id: skin }\n"
            " RemoteView { id: view; theme: skin; anchors.fill: parent }\n"
            " Component.onCompleted: view.open()\n}\n");
        scene.close();
        Recorder remote;
        KeyLabels labels;
        QQuickView view;
        view.rootContext()->setContextProperty("remote", &remote);
        view.rootContext()->setContextProperty("keyLabels", &labels);
        view.rootContext()->setContextProperty("look", QVariantMap{{"values", QVariantMap()}, {"textScale", 1}});
        view.rootContext()->setContextProperty("cover", QVariantMap{{"first", "#ff0000"}});
        view.setSource(QUrl::fromLocalFile(scene.fileName()));
        QCOMPARE(view.status(), QQuickView::Ready);
        QVERIFY(remote.sent.contains("open"));
    }

    // A panel's own keyboard types into the box that has the cursor.
    void typesIntoAPanel() {
        QTemporaryDir dir;
        QFile scene(dir.filePath("Scene.qml"));
        QVERIFY(scene.open(QIODevice::WriteOnly));
        const QByteArray from = QByteArray("import \"file://") + QML_DIR + "\"\n";
        scene.write("import QtQuick\n" + from +
            "Item {\n width: 2560; height: 720; objectName: \"sheets\"\n"
            " property string typed: \"\"\n property int entered: 0\n"
            " Theme { id: skin }\n"
            " Sheet { id: sheet; theme: skin\n"
            "  Field { width: parent.width; theme: skin; onTextChanged: sheet.parent.typed = text\n"
            "   onAccepted: sheet.parent.entered++; Component.onCompleted: { sheet.show(); focusInput() } } }\n}\n");
        scene.close();
        Recorder remote;
        Typing typing;
        QQuickView view;
        view.rootContext()->setContextProperty("remote", &remote);
        view.rootContext()->setContextProperty("typing", &typing);
        view.rootContext()->setContextProperty("keyLabels", QVariantMap{{"all", QVariantMap()}});
        view.rootContext()->setContextProperty("look", QVariantMap{{"values", QVariantMap()}, {"textScale", 1}});
        view.rootContext()->setContextProperty("cover", QVariantMap{{"first", "#ff0000"}});
        view.setSource(QUrl::fromLocalFile(scene.fileName()));
        QCOMPARE(view.status(), QQuickView::Ready);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        static QPointingDevice *finger = QTest::createTouchDevice();
        // Five rows fill the keyboard's height, at the foot of the panel.
        const double keys = 374 - 12, top = 720 - keys - 12, row = (keys - 32) / 5;
        const auto tap = [&](double x, int line) {
            const QPoint at(x, top + line * (row + 8) + row / 2);
            QTest::touchEvent(&view, finger).press(0, at);
            QTest::touchEvent(&view, finger).release(0, at);
            QTest::qWait(20);
        };
        tap(60, 3);   // Shift
        tap(320, 1);  // Q
        tap(320, 1);  // q: Shift was for one key only
        tap(2400, 0); // backspace
        tap(1000, 4); // space
        tap(2400, 2); // Enter
        QCOMPARE(view.rootObject()->property("typed").toString(), "Q ");
        QCOMPARE(view.rootObject()->property("entered").toInt(), 1);
        QVERIFY(remote.sent.isEmpty()); // nothing went to the computer
    }

    void touches() {
        QTemporaryDir dir;
        QFile scene(dir.filePath("Scene.qml"));
        QVERIFY(scene.open(QIODevice::WriteOnly));
        const QByteArray from = QByteArray("import \"file://") + QML_DIR + "\"\n";
        scene.write("import QtQuick\n" + from +
            "Item {\n"
            "    width: 1800; height: 900\n"
            "    Theme { id: skin }\n"
            "    TouchPad { theme: skin; width: 400; height: 300 }\n"
            "    KeyBoard { theme: skin; y: 320; width: 1700; height: 560 }\n"
            "}\n");
        scene.close();
        Recorder remote;
        QQuickView view;
        view.rootContext()->setContextProperty("remote", &remote);
        view.rootContext()->setContextProperty("look", QVariantMap{{"values", QVariantMap()}, {"textScale", 1}});
        view.rootContext()->setContextProperty("cover", QVariantMap{{"first", "#ff0000"}});
        view.rootContext()->setContextProperty("keyLabels", QVariantMap{{"all", QVariantMap()}});
        view.setSource(QUrl::fromLocalFile(scene.fileName()));
        QCOMPARE(view.status(), QQuickView::Ready);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        static QPointingDevice *finger = QTest::createTouchDevice();
        const auto touch = [&] { return QTest::touchEvent(&view, finger); };

        touch().press(0, {100, 100});
        touch().release(0, {100, 100});
        QTRY_COMPARE(remote.sent, (QStringList{"button 272 1", "button 272 0"}));
        QTest::qWait(300);

        remote.sent.clear();
        touch().press(0, {100, 100});
        touch().move(0, {160, 100});
        touch().release(0, {160, 100});
        QTRY_COMPARE(remote.sent, QStringList{"move right"});

        remote.sent.clear();
        touch().press(0, {100, 200}).press(1, {200, 200});
        touch().move(0, {100, 120}).move(1, {200, 120});
        touch().release(0, {100, 120}).release(1, {200, 120});
        // Fingers up, page down.
        QTRY_VERIFY(!remote.sent.isEmpty() && remote.sent.last() == "scroll end");
        QCOMPARE(remote.sent.first(), "scroll down");

        // Two taps on the pad's right button, and then Shift held for one key.
        remote.sent.clear();
        touch().press(0, {100, 100}).press(1, {200, 100});
        touch().release(0, {100, 100}).release(1, {200, 100});
        QTRY_COMPARE(remote.sent, (QStringList{"button 273 1", "button 273 0"}));

        remote.sent.clear();
        const int fifth = 320 + 4 * 95 + 40, fourth = 320 + 3 * 95 + 40;
        touch().press(0, {60, fifth});
        touch().release(0, {60, fifth});
        touch().press(0, {260, fourth});
        touch().release(0, {260, fourth});
        QTRY_COMPARE(remote.sent.size(), 4);
        QCOMPARE(remote.sent.at(0), "key 42 1");
        QCOMPARE(remote.sent.at(1).left(3), "key");
        QCOMPARE(remote.sent.at(3), "key 42 0");
    }
};

QTEST_MAIN(RemoteTest)
#include "test_remote.moc"
