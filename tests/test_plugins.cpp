#include "plugins/plugins.h"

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
