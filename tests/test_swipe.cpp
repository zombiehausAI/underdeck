#include <QPointingDevice>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickView>
#include <QTemporaryDir>
#include <QTest>
#include <QFile>

// The swipe area lies over buttons: a tap must reach them and a swipe must not press them.
class SwipeTest : public QObject {
    Q_OBJECT

private slots:
    void swipesWithoutPressing() {
        QTemporaryDir dir;
        QFile scene(dir.filePath("Scene.qml"));
        QVERIFY(scene.open(QIODevice::WriteOnly));
        const QByteArray from = QByteArray("import \"file://") + QML_DIR + "\"\n";
        scene.write("import QtQuick\n" + from +
            "Item {\n"
            "    width: 400; height: 200\n"
            "    property int taps: 0\n"
            "    property int turned: 0\n"
            "    MouseArea { anchors.fill: parent; onClicked: parent.taps++ }\n"
            "    Swiper { anchors.fill: parent; onSwiped: direction => parent.turned += direction }\n"
            "}\n");
        scene.close();
        QQuickView view;
        view.setSource(QUrl::fromLocalFile(scene.fileName()));
        QCOMPARE(view.status(), QQuickView::Ready);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        QObject *root = view.rootObject();
        QTest::mouseClick(&view, Qt::LeftButton, {}, {200, 100});
        QTRY_COMPARE(root->property("taps").toInt(), 1);
        root->setProperty("taps", 0);

        static QPointingDevice *finger = QTest::createTouchDevice();

        QTest::touchEvent(&view, finger).press(0, {200, 100});
        QTest::touchEvent(&view, finger).release(0, {200, 100});
        QTRY_COMPARE(root->property("taps").toInt(), 1);

        const auto swipe = [&](int from, int to) {
            QTest::touchEvent(&view, finger).press(0, {from, 100});
            for (int step = 1; step <= 8; ++step) {
                QTest::touchEvent(&view, finger).move(0, {from + (to - from) * step / 8, 100});
                QTest::qWait(10);
            }
            QTest::touchEvent(&view, finger).release(0, {to, 100});
        };
        swipe(320, 80);
        QTRY_COMPARE(root->property("turned").toInt(), 1);
        swipe(80, 320);
        QTRY_COMPARE(root->property("turned").toInt(), 0);
        QCOMPARE(root->property("taps").toInt(), 1);
    }
};

QTEST_MAIN(SwipeTest)
#include "test_swipe.moc"
