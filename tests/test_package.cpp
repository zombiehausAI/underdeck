#include "plugins/package.h"
#include "plugins/plugins.h"
#include "plugins/stage.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QTest>

namespace {
void write(const QString &path, const QByteArray &text) {
    QDir().mkpath(QFileInfo(path).path());
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(text);
}

QByteArray read(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

const QByteArray kManifest = "{\"api\":1,\"name\":\"Game\",\"pages\":[{\"id\":\"a\",\"name\":\"A\",\"file\":\"A.qml\"}]}";

QByteArray release(const QString &url) {
    const QJsonObject sums{{"name", "SHA256SUMS"},
                           {"browser_download_url",
                            "https://github.com/me/underdeck-game/releases/download/v1.2.0/SHA256SUMS"}};
    const QJsonObject package{{"name", "game-1.2.0.zip"}, {"browser_download_url", url}};
    return QJsonDocument(QJsonObject{{"tag_name", "v1.2.0"}, {"assets", QJsonArray{sums, package}}}).toJson();
}
}

class PackageTest : public QObject {
    Q_OBJECT

private slots:
    void comparesPluginVersions() {
        QVERIFY(newerVersion("v0.1.10", "v0.1.9"));
        QVERIFY(newerVersion("0.2.0", "v0.1.0"));
        QVERIFY(!newerVersion("v0.1.0", "0.1.0"));
        QVERIFY(!newerVersion("v0.1.0", "v0.2.0"));
        QVERIFY(newerVersion("spring", "winter"));
        QVERIFY(!newerVersion("", "v0.1.0"));
    }

    void readsWhatPeoplePaste() {
        for (const char *text : {"me/underdeck-game", " https://github.com/me/underdeck-game/ ",
                                 "github.com/me/underdeck-game.git", "https://github.com/me/underdeck-game/releases/latest"}) {
            QCOMPARE(repository(text), QStringLiteral("me/underdeck-game"));
        }
        for (const char *text : {"", "me", "me/..", "../x", "https://example.com/me/game", "me/game/../other", "me/a?b"}) {
            QCOMPARE(repository(text), QString());
        }
    }

    void offersOnlyThatRepositorysOwnFiles() {
        const QString repo = "me/underdeck-game";
        const auto offer = offerIn(release("https://github.com/me/underdeck-game/releases/download/v1.2.0/game-1.2.0.zip"), repo);
        QVERIFY(offer);
        QCOMPARE(offer->version, QStringLiteral("v1.2.0"));
        QCOMPARE(offer->file, QStringLiteral("game-1.2.0.zip"));
        QVERIFY(!offer->sums.isEmpty());
        QVERIFY(!offerIn(release("https://github.com/them/other/releases/download/v1/game-1.2.0.zip"), repo));
        QVERIFY(!offerIn(release("https://example.com/me/underdeck-game/releases/download/v1/game.zip"), repo));
        QVERIFY(!offerIn("{}", repo));
    }

    void findsThePluginAndRefusesLinks() {
        QTemporaryDir folder, bare, linked;
        write(folder.filePath("game/manifest.json"), kManifest);
        QCOMPARE(pluginIn(folder.path(), "me/anything").id, QStringLiteral("game"));
        write(bare.filePath("manifest.json"), kManifest);
        QCOMPARE(pluginIn(bare.path(), "me/underdeck-game").id, QStringLiteral("game"));
        write(linked.filePath("game/manifest.json"), kManifest);
        QVERIFY(QFile::link("/etc", linked.filePath("game/out")));
        QVERIFY(pluginIn(linked.path(), "me/game").id.isEmpty());
        write(folder.filePath("second/manifest.json"), kManifest);
        QVERIFY(pluginIn(folder.path(), "me/game").id.isEmpty());
    }

    void replacesAPluginAndKeepsItsPackages() {
        QTemporaryDir installed, download, spare, again, spareAgain;
        const QString target = installed.filePath("game");
        write(target + "/requirements.txt", "one\n");
        write(target + "/.venv/.ready", "");
        write(target + "/old.qml", "");
        write(download.filePath("game/requirements.txt"), "one\n");
        write(download.filePath("game/.venv/bin/python"), "not ours");
        QVERIFY(place({download.filePath("game"), "game"}, installed.path(), spare.path()));
        QVERIFY(QFile::exists(target + "/.venv/.ready"));
        QVERIFY(!QFile::exists(target + "/.venv/bin/python"));
        QVERIFY(!QFile::exists(target + "/old.qml"));

        write(again.filePath("game/requirements.txt"), "two\n");
        QVERIFY(place({again.filePath("game"), "game"}, installed.path(), spareAgain.path()));
        QCOMPARE(read(target + "/requirements.txt"), QByteArray("two\n"));
        QVERIFY(QFile::exists(target + "/.venv"));
        QVERIFY(!QFile::exists(target + "/.venv/.ready"));
    }

    void showsAPluginAddedWhileRunning() {
        QTemporaryDir folder, state;
        Plugins plugins(folder.path(), state.path(), QString());
        Stage stage(plugins);
        write(folder.filePath("game/manifest.json"), kManifest);
        write(folder.filePath("game/A.qml"), "");
        auto *plugin = static_cast<Plugin *>(plugins.load("game", "me/underdeck-game", "v1.2.0"));
        QVERIFY(plugin);
        QCOMPARE(plugin->source(), QStringLiteral("me/underdeck-game"));
        QCOMPARE(plugin->version(), QStringLiteral("v1.2.0"));
        plugins.setEnabled("game", true);
        QCOMPARE(stage.offered().size(), 1);
        stage.open("game");
        QCOMPARE(stage.page(), QStringLiteral("a"));
        plugins.unload("game");
        QVERIFY(stage.offered().isEmpty());
        QCOMPARE(stage.page(), QString());
        QVERIFY(!plugins.find("game"));
    }
};

QTEST_GUILESS_MAIN(PackageTest)
#include "test_package.moc"
