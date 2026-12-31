#include "extras/clocks.h"
#include "extras/photos.h"
#include "extras/sounds.h"
#include "app/brightness.h"
#include "extras/sysupdates.h"
#include "extras/todos.h"

#include <QFile>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>

class ToolsTest : public QObject {
    Q_OBJECT

private slots:
    void readsWhatDdcutilSays() {
        const QByteArray detect = "Display 1\n   I2C bus:          /dev/i2c-5\n"
                                  "   DRM connector:    card1-HDMI-A-1\n\n"
                                  "Display 2\n   I2C bus: /dev/i2c-8\n   DRM_connector:  card1-DP-1\n";
        QCOMPARE(ddcBus(detect, "HDMI-A-1"), 5);
        QCOMPARE(ddcBus(detect, "DP-1"), 8);
        QCOMPARE(ddcBus(detect, "DP-2"), -1);
        QCOMPARE(ddcShare("VCP 10 C 90 100\n"), 0.9);
        QCOMPARE(ddcShare("VCP 10 ERR\n"), -1.0);
        QCOMPARE(ddcShare(""), -1.0);
    }

    void opensWhatCanInstallUpdates() {
        const auto only = [](const QString &name) { return [name](const QString &tool) { return tool == name; }; };
        QCOMPARE(updateWindow(only("arch-ui")), QStringList({"arch-ui", "--screen", "updates"}));
        QCOMPARE(updateWindow(only("plasma-discover")).first(), QStringLiteral("plasma-discover"));
        QVERIFY(updateWindow(only("other")).isEmpty());
    }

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

    void playsAFolderOfSounds() {
        QTemporaryDir dir;
        for (const char *name : {"b.ogg", "A.wav", "cover.jpg"}) {
            QFile file(dir.filePath(name));
            QVERIFY(file.open(QIODevice::WriteOnly));
        }
        Sounds sounds("sleep"); // a player that cannot make a noise
        sounds.showFolderOf(dir.filePath("A.wav"));
        QCOMPARE(sounds.all(), (QVariantList{"A", "b"}));
        sounds.play(5);
        QVERIFY(!sounds.playing());
        sounds.play(0);
        sounds.stop();
        QVERIFY(!sounds.playing());
    }

    void countsUpdates() {
        QCOMPARE(countUpdates("checkupdates", "a 1-1 -> 1-2\nb 2-1 -> 3-1\n"), 2);
        QCOMPARE(countUpdates("dnf", "\nkernel.x86_64  6.1-1  updates\nObsoleting Packages\nold.noarch 1 fedora\n"), 1);
        QCOMPARE(countUpdates("zypper", "S | Repository | Name\n--+----+----\nv | oss | bash\nv | oss | vim\n"), 2);
        QCOMPARE(countUpdates("apt", "Listing...\nbash/stable 5 amd64 [upgradable from: 4]\n"), 1);
        QCOMPARE(countUpdates("flatpak", "org.example.One\norg.example.Two\n"), 2);
        QCOMPARE(countUpdates("checkupdates", ""), 0);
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
