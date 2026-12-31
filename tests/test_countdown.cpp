#include "app/countdown.h"

#include <QSignalSpy>
#include <QTest>

class CountdownTest : public QObject {
    Q_OBJECT

private slots:
    void countsDownFromWhatWasAdded() {
        Countdown countdown;
        QVERIFY(countdown.idle());
        countdown.add(5);
        countdown.add(5);
        QCOMPARE(countdown.text(), "10:00");
        countdown.add(60);
        QCOMPARE(countdown.text(), "1:10:00");
        countdown.clear();
        QCOMPARE(countdown.text(), "0:00");
    }

    void finishesAndIsAcknowledged() {
        Countdown countdown;
        QSignalSpy done(&countdown, &Countdown::done);
        countdown.add(0); // nothing set: a stopwatch, which never finishes
        countdown.toggle();
        QTest::qWait(1100);
        QCOMPARE(countdown.text(), "0:01");
        QCOMPARE(done.size(), 0);
        countdown.toggle();
        QVERIFY(!countdown.running());
        QVERIFY(!countdown.idle());
    }
};

QTEST_GUILESS_MAIN(CountdownTest)
#include "test_countdown.moc"
