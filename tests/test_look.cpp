#include "settings/look.h"

#include <QQmlContext>
#include <QQmlEngine>
#include <QQmlExpression>
#include <QTemporaryDir>
#include <QTest>

class LookTest : public QObject {
    Q_OBJECT

private slots:
    void refusesWhatItDoesNotKnow() {
        QVERIFY(!Look::clean("run.command", "rm").isValid());
        QVERIFY(!Look::clean("bg.picture", "https://example.invalid/a.png").isValid());
        QVERIFY(!Look::clean("accent", "not a colour").isValid());
        QVERIFY(!Look::clean("style", "other").isValid());
        QCOMPARE(Look::clean("alpha.cards", 500).toInt(), 100);
        QCOMPARE(Look::clean("font.scale", 9).toDouble(), 1.5);
        // Every visualiser the dashboard offers, and every screen shape parts can be moved on.
        for (const char *style : {"bars", "mirror", "dots", "wave", "pulse", "radial"}) {
            QCOMPARE(Look::clean("visualiser", style).toString(), style);
        }
        QVERIFY(!Look::clean("visualiser", "other").isValid());
        for (const char *shape : {"wide", "deck", "tall"}) {
            const QString key = QStringLiteral("place.aurora.%1.art").arg(shape);
            QVERIFY(Look::clean(key, QVariantMap{{"x", 8}}).isValid());
            QVERIFY(Look::clean(QStringLiteral("place.ambient.%1.clock").arg(shape), QVariantMap{{"x", 8}}).isValid());
        }
    }

    void everyThemeIsUsedWholeAndKeepsTheLayout() {
        QTemporaryDir dir;
        Look look(dir.path());
        const QVariantList themes = look.themes(QStringLiteral(SOURCE_DIR "/themes"));
        QCOMPARE(themes.size(), 6);
        for (const QVariant &theme : themes) {
            const QVariantMap values = theme.toMap().value("values").toMap();
            for (auto it = values.begin(); it != values.end(); ++it) {
                QVERIFY2(Look::clean(it.key(), it.value()).isValid(), qPrintable(it.key()));
            }
        }
        look.set("hide.gpu", true);
        look.set("visualiser", "wave");
        look.set("alpha.cards", 20);
        look.applyTheme(themes.at(2).toMap().value("values").toMap());
        QCOMPARE(look.values().value("font").toString(), "monospace");
        QVERIFY(!look.values().contains("alpha.cards"));
        look.applyTheme({});
        QCOMPARE(look.values().keys(), (QStringList{"hide.gpu", "visualiser"}));
    }

    void remembersChoices() {
        QTemporaryDir dir;
        const auto before = [&] {
            Look look(dir.path());
            look.set("accent", "#ff0000");
            look.set("alpha.text", 40);
            look.set("place.paper.wide.clock", QVariantMap{{"x", 8}, {"size", 9}});
        };
        before();
        Look again(dir.path());
        QCOMPARE(again.values().value("accent").toString(), "#ff0000");
        QCOMPARE(again.values().value("place.paper.wide.clock").toMap().value("size").toInt(), 3);
        again.removePrefix("place.");
        QVERIFY(!again.values().contains("place.paper.wide.clock"));
    }

    // What the dashboard does when a part is dragged.
    void acceptsAPlaceSentFromQml() {
        QTemporaryDir dir;
        Look look(dir.path());
        QQmlEngine engine;
        engine.rootContext()->setContextProperty("look", &look);
        QQmlExpression script(engine.rootContext(), nullptr,
                              "look.set('place.aurora.wide.art', Object.assign({}, {}, { x: 8, size: 1.5, gone: true }))");
        script.evaluate();
        const QVariantMap place = look.values().value("place.aurora.wide.art").toMap();
        QCOMPARE(place.value("x").toInt(), 8);
        QCOMPARE(place.value("size").toDouble(), 1.5);
        QVERIFY(place.value("gone").toBool());
    }

    void aSavedLookCarriesItsPicture() {
        QTemporaryDir from, to;
        QFile picture(from.path() + "/wall.png");
        QVERIFY(picture.open(QIODevice::WriteOnly));
        picture.write("pretend");
        picture.close();
        Look mine(from.path());
        mine.set("bg.picture", picture.fileName());
        mine.set("style", "paper");
        const QString shared = mine.saveCopy();
        QVERIFY(!shared.isEmpty());

        Look theirs(to.path());
        QVERIFY(theirs.load(shared));
        const QString imported = theirs.values().value("bg.picture").toString();
        QVERIFY(imported.startsWith(to.path()));
        QVERIFY(QFile::exists(imported));
        QCOMPARE(theirs.values().value("style").toString(), "paper");
        QVERIFY(!theirs.load(picture.fileName()));
    }
};

QTEST_GUILESS_MAIN(LookTest)
#include "test_look.moc"
