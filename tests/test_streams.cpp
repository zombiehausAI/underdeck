#include "audio/streams.h"

#include <QTest>

class StreamsTest : public QObject {
    Q_OBJECT

private slots:
    void tidiesNames() {
        QCOMPARE(programName("ALSA plug-in [game]"), "game");
        QCOMPARE(programName("Spotify"), "Spotify");
    }

    void groupsByProgram() {
        const QList<Stream> streams{{1, "browser", 0.3, true}, {2, "Music", 0.8, true}, {3, "browser", 0.6, false}};
        QCOMPARE(programNames(streams), (QStringList{"browser", "Music"}));
        const QVariantMap states = programStates(streams);
        QCOMPARE(states["browser"].toMap()["level"].toDouble(), 0.6);
        QVERIFY(!states["browser"].toMap()["muted"].toBool()); // one of them can still be heard
        QVERIFY(states["Music"].toMap()["muted"].toBool());
    }
};

QTEST_GUILESS_MAIN(StreamsTest)
#include "test_streams.moc"
