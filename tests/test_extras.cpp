#include "audio/bands.h"
#include "calendar/calendar.h"
#include "calendar/ics.h"
#include "sensors/processes.h"

#include <QDir>
#include <QFile>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>

#include <cmath>
#include <numbers>

namespace {
void put(const QString &path, const QByteArray &data) {
    QDir().mkpath(QFileInfo(path).path());
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(data);
}

QByteArray vevent(const QByteArray &lines) {
    return "BEGIN:VEVENT\r\n" + lines + "END:VEVENT\r\n";
}

QStringList days(const QByteArray &events) {
    const QDateTime from = QDate(2026, 1, 1).startOfDay();
    QStringList out;
    for (const CalendarEvent &one : readCalendar("BEGIN:VCALENDAR\r\n" + events + "END:VCALENDAR\r\n",
                                                 from, from.addMonths(3))) {
        out << one.start.toString("MM-dd HH:mm") + " " + one.title;
    }
    return out;
}
}

class ExtrasTest : public QObject {
    Q_OBJECT

private slots:
    void initTestCase() {
        qputenv("TZ", "UTC");
    }

    void readsOneEvent() {
        QCOMPARE(days(vevent("UID:a\r\nSUMMARY:Tea\\, with\r\n  cake\r\nDTSTART:20260105T150000Z\r\n"
                            "BEGIN:VALARM\r\nSUMMARY:Not this\r\nEND:VALARM\r\n")),
                 QStringList{"01-05 15:00 Tea, with cake"});
    }

    void writesOutRepeats() {
        // Weekly on two days, one left out, one moved.
        const QByteArray series = vevent("UID:w\r\nSUMMARY:Gym\r\nDTSTART:20260105T180000\r\n"
                                        "RRULE:FREQ=WEEKLY;BYDAY=MO,TH;COUNT=4\r\nEXDATE:20260108T180000\r\n");
        const QByteArray moved = vevent("UID:w\r\nSUMMARY:Late gym\r\nRECURRENCE-ID:20260112T180000\r\n"
                                       "DTSTART:20260112T200000\r\n");
        QCOMPARE(days(series + moved),
                 (QStringList{"01-05 18:00 Gym", "01-12 20:00 Late gym", "01-15 18:00 Gym"}));
        QCOMPARE(days(vevent("UID:m\r\nSUMMARY:Rent\r\nDTSTART;VALUE=DATE:20250131\r\n"
                            "RRULE:FREQ=MONTHLY;BYMONTHDAY=-1\r\n")),
                 (QStringList{"01-31 00:00 Rent", "02-28 00:00 Rent", "03-31 00:00 Rent"}));
        QCOMPARE(days(vevent("UID:t\r\nSUMMARY:Club\r\nDTSTART:20260113T100000\r\n"
                            "RRULE:FREQ=MONTHLY;BYDAY=2TU;UNTIL=20260228T000000Z\r\n")),
                 (QStringList{"01-13 10:00 Club", "02-10 10:00 Club"}));
    }

    void remembersCalendars() {
        static QTemporaryDir home; // keeps the user's own settings out of the test
        QSettings::setPath(QSettings::NativeFormat, QSettings::UserScope, home.path());
        const QDate tomorrow = QDate::currentDate().addDays(1);
        put(home.filePath("mine.ics"), "BEGIN:VCALENDAR\n" + vevent("SUMMARY:Soon\nDTSTART;VALUE=DATE:"
            + tomorrow.toString("yyyyMMdd").toUtf8() + "\n") + "END:VCALENDAR\n");
        Calendar calendar;
        QVERIFY(!calendar.add("not an address"));
        QVERIFY(!calendar.add("http://example.org/private.ics")); // never unencrypted
        QVERIFY(calendar.add(home.filePath("mine.ics")));
        QCOMPARE(calendar.count(), 1);
        QCOMPARE(calendar.events().size(), 1);
        calendar.removeAll();
        QCOMPARE(calendar.count(), 0);
        QVERIFY(calendar.events().isEmpty());
    }

    void ranksPrograms() {
        QTemporaryDir root;
        const auto process = [&](int pid, const QByteArray &name, int ticks) {
            // state, ten fields, user time, system time, eight fields, resident pages
            put(root.filePath(QStringLiteral("proc/%1/stat").arg(pid)), QByteArray::number(pid) + " (" + name
                + ") S 1 1 1 0 0 0 0 0 0 0 " + QByteArray::number(ticks) + " 0 0 0 0 0 1 0 0 0 10 0\n");
        };
        const auto total = [&](int ticks) {
            put(root.filePath("proc/stat"), "cpu " + QByteArray::number(ticks) + " 0 0 0 0 0 0 0\n");
        };
        total(1000);
        process(1, "idle one", 5);
        process(2, "web (tab)", 10);
        process(3, "web (tab)", 10);
        Processes processes(root.path());
        processes.watch(true);
        total(1100);
        process(2, "web (tab)", 20);
        process(3, "web (tab)", 30);
        processes.sample();
        const QVariantMap first = processes.top().first().toMap();
        QCOMPARE(first["name"].toString(), "web (tab)");
        QCOMPARE(first["cpu"].toDouble(), 30.0);
        processes.watch(false);
    }

    void findsThePitch() {
        std::vector<float> tone(2048);
        for (size_t i = 0; i < tone.size(); ++i) {
            tone[i] = std::sin(2 * std::numbers::pi * 1000 * i / 44100);
        }
        // The same tone as a wave: it starts rising from the middle and fills the height.
        const QList<double> wave = waveform(tone, 96);
        QCOMPARE(wave.size(), 96);
        QVERIFY(wave.first() > 0 && wave.first() < 0.7);
        QVERIFY(*std::max_element(wave.begin(), wave.end()) > 0.7);
        QVERIFY(*std::min_element(wave.begin(), wave.end()) < -0.7);
        for (const double value : waveform(std::vector<float>(2048, 0.001f), 96)) {
            QVERIFY(std::abs(value) < 0.02); // hiss stays flat
        }
        QVERIFY(waveform(std::vector<float>(10), 96).isEmpty());

        const QList<double> levels = bandLevels(tone, 44100, 24);
        const int loudest = int(std::max_element(levels.begin(), levels.end()) - levels.begin());
        // 1 kHz on a scale by ratio from 50 Hz to 14 kHz.
        QCOMPARE(loudest, int(24 * std::log(1000.0 / 50) / std::log(14000.0 / 50)));
        QVERIFY(levels.first() < 0.2 && levels.last() < 0.2);
    }
};

QTEST_GUILESS_MAIN(ExtrasTest)
#include "test_extras.moc"
