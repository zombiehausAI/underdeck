#include "apps/desktop.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

namespace {
void entry(const QString &data, const QString &file, const QByteArray &lines) {
    QDir().mkpath(data + "/applications");
    QFile out(data + "/applications/" + file);
    QVERIFY(out.open(QIODevice::WriteOnly));
    out.write("[Desktop Entry]\nType=Application\n" + lines + "[Desktop Action x]\nName=Not this\n");
}
}

class AppsTest : public QObject {
    Q_OBJECT

private slots:
    void splitsAnExecLine() {
        QCOMPARE(execCommand("prog --a %U", "N", ""), QStringList({"prog", "--a"}));
        QCOMPARE(execCommand("\"/opt/a b/run\" \"say \\\"hi\\\"\" 100%%", "N", ""),
                 QStringList({"/opt/a b/run", "say \"hi\"", "100%"}));
        QCOMPARE(execCommand("prog %i --name %c", "My App", "ic"),
                 QStringList({"prog", "--icon", "ic", "--name", "My App"}));
        QVERIFY(execCommand("prog \"unfinished", "N", "").isEmpty());
    }

    void listsWhatAMenuWouldList() {
        QTemporaryDir user, system;
        entry(system.path(), "b.desktop", "Name=Beta\nName[sv]=Betan\nExec=beta\n");
        entry(system.path(), "a.desktop", "Name=Alpha\nExec=alpha\n");
        entry(system.path(), "hidden.desktop", "Name=Hidden\nExec=x\nNoDisplay=true\n");
        entry(system.path(), "shell.desktop", "Name=Shell\nExec=x\nTerminal=true\n");
        entry(system.path(), "kde.desktop", "Name=Kde only\nExec=x\nOnlyShowIn=KDE;\n");
        entry(system.path(), "gone.desktop", "Name=Gone\nExec=x\n");
        entry(user.path(), "gone.desktop", "Name=Gone\nExec=x\nHidden=true\n");
        const QList<AppEntry> apps = installedApps({user.path(), system.path()}, "sway", "sv_SE");
        QCOMPARE(apps.size(), 2);
        QCOMPARE(apps[0].name, "Alpha");
        QCOMPARE(apps[1].name, "Betan");
        QCOMPARE(apps[1].id, "b.desktop");
    }

    void knowsWhichAreGames() {
        QTemporaryDir data;
        entry(data.path(), "a.desktop", "Name=Game\nExec=heroic --launch x\nCategories=Game;\n");
        entry(data.path(), "b.desktop", "Name=Office\nExec=write\nCategories=Office;\n");
        entry(data.path(), "c.desktop", "Name=Steam\nExec=/usr/bin/steam %U\nCategories=Network;Game;\n");
        entry(data.path(), "d.desktop", "Name=Shortcut\nExec=steam steam://rungameid/1\nCategories=Game;\n");
        const QList<AppEntry> apps = installedApps({data.path()}, "", "en_GB");
        QStringList games;
        for (const AppEntry &app : apps) {
            if (app.game) {
                games << app.name;
            }
        }
        QCOMPARE(games, QStringList{"Game"});
        // The user's word wins, either way.
        QVERIFY(countsAsGame(apps[1], {"b.desktop"}, {}));
        QVERIFY(!countsAsGame(apps[0], {}, {"a.desktop"}));
    }
};

QTEST_GUILESS_MAIN(AppsTest)
#include "test_apps.moc"
