#include "games/downloads.h"
#include "games/steam.h"

#include <QDir>
#include <QTemporaryDir>
#include <QTest>

namespace {
void write(const QString &path, const QByteArray &content) {
    QDir().mkpath(QFileInfo(path).path());
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(content);
}
}

class GamesTest : public QObject {
    Q_OBJECT

private slots:
    void listsGamesByLastPlayedWithoutTools() {
        QTemporaryDir dir;
        const auto manifest = [&](const char *id, const char *name, const char *played) {
            write(dir.path() + "/steamapps/appmanifest_" + id + ".acf",
                  QByteArray("\"AppState\"\n{\n\t\"appid\"\t\"") + id + "\"\n\t\"name\"\t\"" + name
                      + "\"\n\t\"LastPlayed\"\t\"" + played + "\"\n}\n");
        };
        manifest("1", "Older", "100");
        manifest("2", "Newer", "200");
        manifest("3", "Proton 9.0", "300");
        write(dir.path() + "/appcache/librarycache/2/abc/library_600x900.jpg", "x");
        const QList<SteamGame> games = installedGames(dir.path());
        QCOMPARE(games.size(), 2);
        QCOMPARE(games.first().name, "Newer");
        QVERIFY(games.first().art.endsWith("library_600x900.jpg"));
        QVERIFY(games.last().art.isEmpty());
    }

    void listsWhatSteamHasLeftToDownload() {
        QTemporaryDir dir;
        const auto manifest = [&](const char *id, int flags, int total, int done) {
            write(dir.path() + "/steamapps/appmanifest_" + id + ".acf",
                  QString("\"appid\" \"%1\"\n\"name\" \"Game %1\"\n\"StateFlags\" \"%2\"\n"
                          "\"BytesToDownload\" \"%3\"\n\"BytesDownloaded\" \"%4\"\n")
                      .arg(id).arg(flags).arg(total).arg(done).toUtf8());
        };
        manifest("1", 4, 100, 100); // installed
        manifest("2", 2, 100, 0);   // waiting
        manifest("3", 1026, 200, 50);
        manifest("4", 1538, 200, 50); // paused
        const QList<Download> list = steamDownloads(dir.path());
        QCOMPARE(list.size(), 3);
        QCOMPARE(list.first().id, "3");
        QVERIFY(list.last().paused || list.at(1).paused);
    }

    void seesAGameSteamStarted() {
        QTemporaryDir dir;
        write(dir.path() + "/10/cmdline", QByteArray("bash\0", 5));
        QVERIFY(runningId(dir.path()).isEmpty());
        write(dir.path() + "/11/cmdline", QByteArray("/x/reaper\0SteamLaunch\0AppId=620\0--\0", 35));
        QCOMPARE(runningId(dir.path()), "620");
    }
};

QTEST_GUILESS_MAIN(GamesTest)
#include "test_games.moc"
