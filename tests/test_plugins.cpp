#include "games/games.h"
#include "plugins/detector.h"
#include "plugins/plugins.h"
#include "plugins/sidestage.h"
#include "plugins/stage.h"

#include <QDir>
#include <QTemporaryDir>
#include <QTest>

class PluginsTest : public QObject {
    Q_OBJECT

private slots:
    void runsTheExampleBackendAndItsActions() {
        QTemporaryDir state;
        Plugins plugins(QStringLiteral(SOURCE_DIR "/examples/plugins"), state.path(),
                        QStringLiteral(SOURCE_DIR "/python"));
        auto *uptime = static_cast<Plugin *>(plugins.find("uptime"));
        QVERIFY(uptime);
        QVERIFY(!uptime->enabled()); // nothing runs until the user says so
        QVERIFY(plugins.active().isEmpty());

        plugins.setEnabled("uptime", true);
        QTRY_VERIFY(uptime->values().contains("uptime"));
        QCOMPARE(uptime->values().value("taps").toInt(), 0);
        uptime->action("tap");
        QTRY_COMPARE(uptime->values().value("taps").toInt(), 1);
        QCOMPARE(plugins.active(), QStringList{"uptime"});
        plugins.setEnabled("uptime", false);
    }

    void staysOffAfterAFailedStart() {
        QTemporaryDir state;
        const auto before = [&] {
            QFile conf(state.path() + "/plugins.conf");
            QVERIFY(conf.open(QIODevice::WriteOnly));
            conf.write("[General]\nenabled=uptime\n");
            QFile marker(state.path() + "/plugins.starting");
            QVERIFY(marker.open(QIODevice::WriteOnly));
        };
        before();
        Plugins plugins(QStringLiteral(SOURCE_DIR "/examples/plugins"), state.path(),
                        QStringLiteral(SOURCE_DIR "/python"));
        QVERIFY(plugins.safeMode());
        QVERIFY(plugins.active().isEmpty());
    }

    void removingDeletesTheFolderOnly() {
        QTemporaryDir folder, state;
        QDir(folder.path()).mkpath("mine");
        QDir(state.path()).mkpath("elsewhere");
        const auto write = [](const QString &path) {
            QFile file(path);
            QVERIFY(file.open(QIODevice::WriteOnly));
            file.write(R"({"name": "Mine", "api": 1})");
        };
        write(folder.path() + "/mine/manifest.json");
        write(state.path() + "/elsewhere/manifest.json");
        QVERIFY(QFile::link(state.path() + "/elsewhere", folder.path() + "/linked"));
        Plugins plugins(folder.path(), state.path(), QStringLiteral(SOURCE_DIR "/python"));
        plugins.setEnabled("mine", true);
        plugins.remove("mine");
        plugins.remove("linked");
        plugins.remove("..");
        QVERIFY(plugins.all().isEmpty());
        QVERIFY(!QFile::exists(folder.path() + "/mine"));
        QVERIFY(!QFileInfo::exists(folder.path() + "/linked"));
        QVERIFY(QFile::exists(state.path() + "/elsewhere/manifest.json"));
    }

    void anExtraScreenHasItsOwnPage() {
        QTemporaryDir state;
        Plugins plugins(QStringLiteral(SOURCE_DIR "/examples/plugins"), state.path(),
                        QStringLiteral(SOURCE_DIR "/python"));
        Stage stage(plugins);
        SideStage side(stage, 1, {});
        QVERIFY(!side.plugin());
        QCOMPARE(side.page(), QString());

        plugins.setEnabled("demo-ship", true);
        QTRY_VERIFY(side.plugin());
        QCOMPARE(stage.page(), "flight");
        QCOMPARE(side.page(), "foot"); // it starts on another page

        // What is tapped here stays here, and is reported to be remembered.
        QStringList remembered;
        connect(&side, &SideStage::chosen, this,
                [&](const QString &plugin, const QString &page) { remembered = {plugin, page}; });
        side.select("flight");
        stage.select("foot");
        QCOMPARE(side.page(), "flight");
        QCOMPARE(stage.page(), "foot");
        QCOMPARE(remembered, (QStringList{"demo-ship", "flight"}));
        side.select("nowhere");
        QCOMPARE(side.page(), "flight");
        QCOMPARE(SideStage(stage, 1, {{"demo-ship", "flight"}}).page(), "flight");

        side.close(); // the way out is the way out of every screen
        QVERIFY(!stage.plugin());
        QVERIFY(!side.plugin());
        plugins.setEnabled("demo-ship", false);
    }

    void aGameTakesTheScreenUntilItIsSentBack() {
        QTemporaryDir state;
        Plugins plugins(QStringLiteral(SOURCE_DIR "/examples/plugins"), state.path(),
                        QStringLiteral(SOURCE_DIR "/python"));
        Stage stage(plugins);
        auto *ship = static_cast<Plugin *>(plugins.find("demo-ship"));
        QVERIFY(ship);
        QCOMPARE(ship->pages().size(), 2);
        QVERIFY(!stage.plugin());
        QVERIFY(stage.offered().isEmpty());

        plugins.setEnabled("demo-ship", true);
        QTRY_COMPARE(stage.plugin(), ship);
        QCOMPARE(stage.page(), "flight");
        stage.select("foot");
        QCOMPARE(stage.page(), "foot");
        // The game changing its mind beats the page that was tapped.
        ship->action("seat");
        QTRY_COMPARE(ship->page(), "foot");
        ship->action("seat");
        QTRY_COMPARE(stage.page(), "flight");

        ship->action("eject");
        QTRY_COMPARE(stage.alerts().size(), 1);
        QCOMPARE(stage.alerts().first().toMap().value("plugin").toString(), "demo-ship");
        stage.dismiss("demo-ship", "eject");
        QVERIFY(stage.alerts().isEmpty());

        stage.close();
        QVERIFY(!stage.plugin());
        stage.open("demo-ship");
        QCOMPARE(stage.plugin(), ship);

        plugins.setEnabled("demo-ship", false);
        QVERIFY(!stage.plugin());
        QVERIFY(!ship->game());
    }

    void aPluginToldNotToTakeOverWaitsToBeOpened() {
        QTemporaryDir state;
        {
            Plugins plugins(QStringLiteral(SOURCE_DIR "/examples/plugins"), state.path(),
                            QStringLiteral(SOURCE_DIR "/python"));
            plugins.setTakeover("demo-ship", false);
        }
        Plugins plugins(QStringLiteral(SOURCE_DIR "/examples/plugins"), state.path(),
                        QStringLiteral(SOURCE_DIR "/python"));
        Stage stage(plugins);
        auto *ship = static_cast<Plugin *>(plugins.find("demo-ship"));
        plugins.setEnabled("demo-ship", true);
        QTRY_VERIFY(ship->game());
        QVERIFY(!stage.plugin());
        stage.open("demo-ship");
        QCOMPARE(stage.plugin(), ship);
        plugins.setEnabled("demo-ship", false);
    }

    void aManifestSaysWhichProgramIsItsGame() {
        QTemporaryDir dir;
        const auto write = [&](const QString &name, const QByteArray &content) {
            const QString path = dir.filePath(name);
            QDir().mkpath(QFileInfo(path).path());
            QFile file(path);
            QVERIFY(file.open(QIODevice::WriteOnly));
            file.write(content);
        };
        write("plugins/frames/manifest.json", R"({"name": "Frames", "api": 1,
            "game": {"name": "A Game", "processes": ["Game.x64.exe"]},
            "pages": [{"id": "one", "name": "One", "file": "One.qml"}]})");
        write("plugins/frames/One.qml", "import QtQuick\nItem {}\n");
        // Proton's own wrapper is handed the path, but is not the game.
        write("proc/10/cmdline", QByteArray("python3") + '\0' + "proton" + '\0' + "Z:\\Games\\Game.x64.exe" + '\0');
        Plugins plugins(dir.filePath("plugins"), dir.filePath("state"), QStringLiteral(SOURCE_DIR "/python"));
        Stage stage(plugins);
        Detector detector(plugins, dir.filePath("proc"));
        Games games(dir.filePath("steam"));
        connect(&detector, &Detector::playing, &games, &Games::setOther);
        auto *frames = static_cast<Plugin *>(plugins.find("frames"));
        plugins.setEnabled("frames", true);
        detector.look();
        QVERIFY(!frames->game());

        write("proc/11/cmdline", QByteArray("Z:\\Games\\GAME.x64.exe") + '\0' + "-fullscreen" + '\0');
        detector.look();
        QCOMPARE(stage.plugin(), frames);
        QCOMPARE(games.running().value("name").toString(), "A Game");

        QVERIFY(QFile::remove(dir.filePath("proc/11/cmdline")));
        detector.look();
        QVERIFY(!stage.plugin());
        QVERIFY(games.running().value("name").toString() != "A Game");
    }

    void theUsersWidgetsAreRemembered() {
        QTemporaryDir state;
        const auto load = [&] {
            return std::make_unique<Plugins>(QStringLiteral(SOURCE_DIR "/examples/plugins"), state.path(),
                                             QStringLiteral(SOURCE_DIR "/python"));
        };
        auto plugins = load();
        const auto widgets = [&] { return static_cast<Plugin *>(plugins->find("demo-ship"))->widgets(); };
        QCOMPARE(widgets(), QStringList{"media"});
        plugins->toggleWidget("demo-ship", "obs");
        plugins = load();
        QCOMPARE(widgets(), (QStringList{"media", "obs"}));
        // Taking them all off must stay that way, not fall back to the plugin's suggestion.
        plugins->toggleWidget("demo-ship", "obs");
        plugins->toggleWidget("demo-ship", "media");
        plugins = load();
        QVERIFY(widgets().isEmpty());
    }

    void aPluginKeepsItsOwnSettingsPrivately() {
        QTemporaryDir state;
        const QString store = state.path() + "/plugin-settings/demo-ship.json";
        for (int run = 0; run < 2; ++run) {
            Plugins plugins(QStringLiteral(SOURCE_DIR "/examples/plugins"), state.path(),
                            QStringLiteral(SOURCE_DIR "/python"));
            auto *ship = static_cast<Plugin *>(plugins.find("demo-ship"));
            if (run == 0) {
                ship->save("colour", 2);
            }
            QCOMPARE(ship->settings().value("colour").toInt(), 2);
        }
        QCOMPARE(QFile::permissions(store) & (QFile::ReadGroup | QFile::ReadOther), QFile::Permissions());
    }

    void alertsReplaceClearAndExpire() {
        Alerts alerts;
        alerts.receive({{"id", "a"}, {"title", "one"}, {"level", "nonsense"}});
        alerts.receive({{"id", "a"}, {"title", "two"}, {"level", "critical"}});
        QCOMPARE(alerts.list().size(), 1);
        QCOMPARE(alerts.list().first().toMap().value("title").toString(), "two");
        alerts.receive({{"id", "a"}, {"clear", true}});
        QVERIFY(alerts.list().isEmpty());

        alerts.receive({{"id", "brief"}, {"seconds", 0.05}});
        alerts.receive({{"id", "stays"}, {"level", "critical"}});
        QTRY_COMPARE(alerts.list().size(), 1);
        for (int i = 0; i < Alerts::kMost + 3; ++i) {
            alerts.receive({{"id", QString::number(i)}});
        }
        QCOMPARE(alerts.list().size(), Alerts::kMost);
    }

    void refusesFilesOutsideItsFolder() {
        QTemporaryDir dir;
        QDir().mkpath(dir.path() + "/bad");
        QFile manifest(dir.path() + "/bad/manifest.json");
        QVERIFY(manifest.open(QIODevice::WriteOnly));
        manifest.write(R"({"api":1,"widget":"../../etc/passwd"})");
        manifest.close();
        std::unique_ptr<Plugin> plugin(Plugin::read(dir.path() + "/bad", {}, nullptr));
        QVERIFY(plugin && plugin->widget().isEmpty());
    }
};

QTEST_GUILESS_MAIN(PluginsTest)
#include "test_plugins.moc"
