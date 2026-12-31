#include "extras/pads.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

namespace {
QVariantMap step(const QString &type, const QString &value) {
    return {{"type", type}, {"value", value}};
}

QVariantMap button(const QString &name, const QVariantList &steps) {
    return {{"name", name}, {"steps", steps}, {"colour", "#0090ff"}};
}
}

class PadsTest : public QObject {
    Q_OBJECT

private slots:
    void keepsOnlyStepsItCanTake() {
        QCOMPARE(Pads::step(step("url", "youtube.com")).value("value").toString(), "https://youtube.com");
        QCOMPARE(Pads::step(step("url", "localhost:8080")).value("value").toString(), "https://localhost:8080");
        QCOMPARE(Pads::step(step("url", "steam://run/1")).value("value").toString(), "steam://run/1");
        QVERIFY(Pads::step(step("url", "https://")).isEmpty());
        QVERIFY(Pads::step(step("wait", "0")).isEmpty());
        QVERIFY(Pads::step(step("wait", "soon")).isEmpty());
        QVERIFY(Pads::step(step("command", "   ")).isEmpty());
        QVERIFY(Pads::step(step("other", "x")).isEmpty());
    }

    void savesChangesAndRemembersThem() {
        QTemporaryDir folder;
        const QString file = folder.filePath("shortcuts.json");
        {
            Pads pads(file);
            QVERIFY(!pads.save(0, -1, button("Nothing", {})));
            QVERIFY(pads.save(0, -1, button("One", {step("command", "true")})));
            QVERIFY(pads.save(0, -1, button("Two", {step("app", "a.desktop")})));
            QVERIFY(!pads.save(0, 7, button("Gone", {step("command", "true")})));
            QVERIFY(!pads.save(9, -1, button("No pad", {step("command", "true")})));
            pads.move(0, 1, -1);
        }
        QCOMPARE(QFile::permissions(file) & (QFile::ReadGroup | QFile::ReadOther), QFile::Permissions());
        Pads pads(file);
        const QVariantList first = pads.all().at(0).toList();
        QCOMPARE(first.size(), 2);
        QCOMPARE(first.at(0).toMap().value("name").toString(), "Two");
        pads.remove(0, 0);
        QCOMPARE(pads.all().at(0).toList().size(), 1);
    }

    void takesItsStepsInOrder() {
        QTemporaryDir folder;
        Pads pads(folder.filePath("shortcuts.json"));
        QVERIFY(pads.save(1, -1, button("Work", {step("app", "a.desktop"), step("url", "example.org"),
                                                 step("command", "echo hi")})));
        QSignalSpy apps(&pads, &Pads::openApp), ran(&pads, &Pads::run);
        pads.press(1, 0);
        pads.press(1, 0); // ignored while the first is still going
        QCOMPARE(apps.size(), 1);
        QCOMPARE(ran.size(), 0);
        QTRY_COMPARE(ran.size(), 2);
        QCOMPARE(apps.size(), 1);
        QCOMPARE(ran.at(0).at(0).toString(), "xdg-open");
        QCOMPARE(ran.at(1).at(1).toStringList(), QStringList({"-c", "echo hi"}));
    }
};

QTEST_GUILESS_MAIN(PadsTest)
#include "test_pads.moc"
