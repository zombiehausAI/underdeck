#include "extras/clocks.h"
#include "extras/photos.h"
#include "extras/todos.h"

#include <QFile>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>

class ToolsTest : public QObject {
    Q_OBJECT

private slots:
    void initTestCase() {
        static QTemporaryDir home; // keeps the user's own settings out of the test
        QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, home.path());
    }

    void keepsAList() {
        QTemporaryDir dir;
        const QString file = dir.filePath("todo.json");
        {
            Todos todos(file);
            QVERIFY(!todos.add("   "));
            QVERIFY(todos.add("milk"));
            QVERIFY(todos.add("bread"));
            todos.toggle(0); // ticked things sink
            QCOMPARE(todos.items().first().toMap()["text"].toString(), "bread");
        }
        Todos again(file);
        QCOMPARE(again.items().size(), 2);
        again.clearDone();
        QCOMPARE(again.items().size(), 1);
    }

    void tellsTheTimeElsewhere() {
        Clocks clocks;
        clocks.toggle("Nowhere/AtAll");
        QVERIFY(clocks.chosen().isEmpty());
        clocks.toggle("Asia/Tokyo");
        QCOMPARE(clocks.chosen().size(), 1);
        QCOMPARE(clocks.chosen().first().toMap()["city"].toString(), "Tokyo");
        clocks.toggle("Asia/Tokyo");
        QVERIFY(clocks.chosen().isEmpty());
    }

    void showsAFolderOfPictures() {
        QTemporaryDir dir;
        for (const char *name : {"a.jpg", "b.PNG", "notes.txt"}) {
            QFile file(dir.filePath(name));
            QVERIFY(file.open(QIODevice::WriteOnly));
        }
        Photos photos;
        QVERIFY(photos.current().isEmpty());
        photos.showFolderOf(dir.filePath("a.jpg"));
        QCOMPARE(photos.current().fileName(), "a.jpg");
        photos.step(1);
        QCOMPARE(photos.current().fileName(), "b.PNG");
        photos.step(1);
        QCOMPARE(photos.current().fileName(), "a.jpg");
    }
};

QTEST_GUILESS_MAIN(ToolsTest)
#include "test_tools.moc"
