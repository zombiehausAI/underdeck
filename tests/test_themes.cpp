#include "settings/look.h"

#include <QFile>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickView>
#include <QTemporaryDir>
#include <QTest>

namespace {
QQuickItem *labelled(QQuickItem *item, const QString &label) {
    if (item->property("label").toString() == label) {
        return item;
    }
    for (QQuickItem *child : item->childItems()) {
        if (QQuickItem *found = labelled(child, label)) {
            return found;
        }
    }
    return nullptr;
}
}

// The Style page as the user touches it: the buttons must reach the settings.
class ThemesTest : public QObject {
    Q_OBJECT

private slots:
    void aTappedThemeIsApplied() {
        QTemporaryDir dir;
        QFile scene(dir.filePath("Scene.qml"));
        QVERIFY(scene.open(QIODevice::WriteOnly));
        scene.write(QByteArray("import QtQuick\nimport QtQuick.Layouts\nimport \"file:") + "//" + QML_DIR + "\"\n"
                    "Item {\n"
                    "    width: 1600; height: 700\n"
                    "    Theme { id: skin }\n"
                    "    PageStyle { theme: skin; anchors.fill: parent }\n"
                    "}\n");
        scene.close();
        Look look(dir.path());
        QQuickView view;
        view.rootContext()->setContextProperty("look", &look);
        view.rootContext()->setContextProperty("cover", QVariantMap{{"first", "#8b6cff"}});
        view.setSource(QUrl::fromLocalFile(scene.fileName()));
        QCOMPARE(view.status(), QQuickView::Ready);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        QTest::qWait(200);
        const auto tap = [&](const QString &label) {
            QQuickItem *button = labelled(view.rootObject(), label);
            QVERIFY2(button, qPrintable(label));
            const QPointF at = button->mapToScene({button->width() / 2, button->height() / 2});
            QTest::mouseClick(&view, Qt::LeftButton, {}, at.toPoint());
            QTest::qWait(100);
        };

        tap("Paper");
        QCOMPARE(look.values().value("style").toString(), "paper");
        tap("Terminal");
        QCOMPARE(look.values().value("style").toString(), "paper");
        QVERIFY(!look.values().contains("card"));
        tap("Cockpit");
        QCOMPARE(look.values().value("style").toString(), "cockpit");
        // No theme moves the user off the style they chose.
        tap("Midnight");
        QCOMPARE(look.values().value("style").toString(), "cockpit");
        QCOMPARE(look.values().value("accent").toString(), "#6f8cff");
        tap("Terminal");
        QCOMPARE(look.values().value("style").toString(), "cockpit");
        QCOMPARE(look.values().value("accent").toString(), "#33ff66");
        tap("Plain style");
        QVERIFY(!look.values().contains("accent"));
        QCOMPARE(look.values().value("style").toString(), "cockpit");
    }
};

QTEST_MAIN(ThemesTest)
#include "test_themes.moc"
