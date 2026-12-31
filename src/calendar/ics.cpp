#include "calendar/ics.h"

#include <QHash>
#include <QSet>
#include <QTimeZone>

#include <algorithm>

namespace {
constexpr int kMostRounds = 40000; // a daily event may have started many years ago

struct Stamp {
    QDateTime at; // in the event's own time zone, so that repeats keep the hour
    bool allDay = false;
};

struct Entry {
    QString uid, title, rule;
    Stamp start, end, replaces;
    QList<qint64> skipped;
    bool cancelled = false;
};

QTimeZone zone(const QString &name) {
    QByteArray id = name.toUtf8();
    if (!QTimeZone::isTimeZoneIdAvailable(id)) {
        id = QTimeZone::windowsIdToDefaultIanaId(id); // Outlook names zones the Windows way
    }
    return id.isEmpty() ? QTimeZone::systemTimeZone() : QTimeZone(id);
}

Stamp stamp(const QString &value, const QString &zoneName) {
    const QDate date = QDate::fromString(value.left(8), "yyyyMMdd");
    if (value.size() == 8) {
        return {date.startOfDay(), true};
    }
    const QTime time = QTime::fromString(value.mid(9, 6), "HHmmss");
    if (!date.isValid() || !time.isValid()) {
        return {};
    }
    if (value.endsWith('Z')) {
        return {QDateTime(date, time, QTimeZone::UTC), false};
    }
    return {zoneName.isEmpty() ? QDateTime(date, time) : QDateTime(date, time, zone(zoneName)), false};
}

QString unescaped(QString text) {
    return text.replace("\\n", " ").replace("\\N", " ").replace("\\,", ",").replace("\\;", ";")
        .replace("\\\\", "\\").simplified().left(200);
}

QList<Entry> entries(const QByteArray &ics) {
    // Long lines are folded: a line break followed by a space goes on.
    QByteArray text = ics;
    text.replace("\r\n", "\n").replace("\n ", "").replace("\n\t", "");
    QList<Entry> out;
    Entry entry;
    QList<QByteArray> inside;
    for (const QByteArray &raw : text.split('\n')) {
        const QString line = QString::fromUtf8(raw);
        const qsizetype colon = line.indexOf(':');
        if (colon < 0) {
            continue;
        }
        const QStringList head = line.left(colon).split(';');
        const QString name = head.first().toUpper(), value = line.mid(colon + 1);
        QString tz;
        for (const QString &part : head.mid(1)) {
            if (part.startsWith("TZID=")) {
                tz = part.mid(5).remove('"');
            }
        }
        if (name == "BEGIN") {
            inside << value.toUtf8();
            if (value == "VEVENT") {
                entry = {};
            }
        } else if (name == "END") {
            if (value == "VEVENT" && entry.start.at.isValid()) {
                out << entry;
            }
            if (!inside.isEmpty()) {
                inside.removeLast();
            }
        } else if (inside.isEmpty() || inside.last() != "VEVENT") {
            continue; // reminders and time zones have lines of their own
        } else if (name == "UID") {
            entry.uid = value;
        } else if (name == "SUMMARY") {
            entry.title = unescaped(value);
        } else if (name == "DTSTART") {
            entry.start = stamp(value, tz);
        } else if (name == "DTEND") {
            entry.end = stamp(value, tz);
        } else if (name == "RRULE") {
            entry.rule = value;
        } else if (name == "RECURRENCE-ID") {
            entry.replaces = stamp(value, tz);
        } else if (name == "EXDATE") {
            for (const QString &one : value.split(',')) {
                entry.skipped << stamp(one, tz).at.toMSecsSinceEpoch();
            }
        } else if (name == "STATUS") {
            entry.cancelled = value == "CANCELLED";
        }
    }
    return out;
}

// "MO", or "2TU" for the second Tuesday and "-1FR" for the last Friday.
std::pair<int, int> weekday(const QString &text) {
    static const QStringList days{"MO", "TU", "WE", "TH", "FR", "SA", "SU"};
    return {text.chopped(std::min<qsizetype>(2, text.size())).toInt(), int(days.indexOf(text.right(2))) + 1};
}

// The days a monthly rule picks within one month.
QList<QDate> monthDays(const QDate &month, const QHash<QString, QString> &rule, int usual) {
    QList<QDate> out;
    const QStringList byDay = rule.value("BYDAY").split(',', Qt::SkipEmptyParts);
    const QStringList byDate = rule.value("BYMONTHDAY").split(',', Qt::SkipEmptyParts);
    for (int d = 1; d <= month.daysInMonth(); ++d) {
        const QDate date(month.year(), month.month(), d);
        bool wanted = byDay.isEmpty() && byDate.isEmpty() && d == usual;
        for (const QString &text : byDay) {
            const auto [nth, day] = weekday(text);
            const int fromStart = (d - 1) / 7 + 1, fromEnd = -((month.daysInMonth() - d) / 7 + 1);
            wanted |= date.dayOfWeek() == day && (!nth || nth == fromStart || nth == fromEnd);
        }
        for (const QString &text : byDate) {
            const int n = text.toInt();
            wanted |= d == (n < 0 ? month.daysInMonth() + 1 + n : n);
        }
        if (wanted) {
            out << date;
        }
    }
    const QStringList positions = rule.value("BYSETPOS").split(',', Qt::SkipEmptyParts);
    if (positions.isEmpty()) {
        return out;
    }
    QList<QDate> picked;
    for (const QString &text : positions) {
        const int n = text.toInt(), at = n < 0 ? out.size() + n : n - 1;
        if (at >= 0 && at < out.size()) {
            picked << out[at];
        }
    }
    std::sort(picked.begin(), picked.end());
    return picked;
}

// The dates on which an event happens, from its first, until past the given day.
QList<QDate> dates(const Entry &entry, const QDate &last) {
    const QDate first = entry.start.at.date();
    QHash<QString, QString> rule;
    for (const QString &part : entry.rule.split(';', Qt::SkipEmptyParts)) {
        rule.insert(part.section('=', 0, 0), part.section('=', 1));
    }
    const QString every = rule.value("FREQ");
    if (every.isEmpty()) {
        return {first};
    }
    const int step = std::max(1, rule.value("INTERVAL", "1").toInt());
    const int count = rule.value("COUNT").toInt();
    const Stamp until = stamp(rule.value("UNTIL"), {});
    const QDate end = until.at.isValid() ? std::min(last, until.at.toLocalTime().date()) : last;
    QList<QDate> out;
    for (int round = 0; round < kMostRounds; ++round) {
        QList<QDate> found;
        QDate base;
        if (every == "DAILY") {
            base = first.addDays(qint64(round) * step);
            found = {base};
        } else if (every == "WEEKLY") {
            base = first.addDays(1 - first.dayOfWeek() + qint64(round) * step * 7); // its Monday
            const QStringList byDay = rule.value("BYDAY").split(',', Qt::SkipEmptyParts);
            for (int d = 1; d <= 7; ++d) {
                bool wanted = byDay.isEmpty() && d == first.dayOfWeek();
                for (const QString &text : byDay) {
                    wanted |= weekday(text).second == d;
                }
                if (wanted) {
                    found << base.addDays(d - 1);
                }
            }
        } else if (every == "MONTHLY") {
            base = QDate(first.year(), first.month(), 1).addMonths(round * step);
            found = monthDays(base, rule, first.day());
        } else if (every == "YEARLY") {
            base = QDate(first.year() + round * step, first.month(), 1);
            const QDate day(base.year(), first.month(), first.day()); // 29 February skips years
            if (day.isValid()) {
                found = {day};
            }
        } else {
            return {first};
        }
        if (base > end) {
            break;
        }
        for (const QDate &date : std::as_const(found)) {
            if (date >= first && date <= end && (!count || out.size() < count)) {
                out << date;
            }
        }
        if (count && out.size() >= count) {
            break;
        }
    }
    return out;
}
}

QList<CalendarEvent> readCalendar(const QByteArray &ics, const QDateTime &from, const QDateTime &to) {
    const QList<Entry> all = entries(ics);
    // A single moved or cancelled occurrence is listed apart from its series.
    QHash<QString, QSet<qint64>> changed;
    for (const Entry &entry : all) {
        if (entry.replaces.at.isValid()) {
            changed[entry.uid].insert(entry.replaces.at.toMSecsSinceEpoch());
        }
    }
    QList<CalendarEvent> out;
    for (const Entry &entry : all) {
        if (entry.cancelled) {
            continue;
        }
        const bool allDay = entry.start.allDay;
        const qint64 length = entry.end.at.isValid() ? std::max<qint64>(0, entry.start.at.secsTo(entry.end.at))
                                                     : (allDay ? 86400 : 0);
        const bool series = !entry.rule.isEmpty() && !entry.replaces.at.isValid();
        for (const QDate &date : dates(entry, to.date().addDays(1))) {
            QDateTime start = entry.start.at;
            start.setDate(date);
            const qint64 key = start.toMSecsSinceEpoch();
            if (series && (entry.skipped.contains(key) || changed.value(entry.uid).contains(key))) {
                continue;
            }
            const QDateTime local = start.toLocalTime();
            const QDateTime over = allDay ? date.addDays(std::max<qint64>(1, (length + 43200) / 86400)).startOfDay()
                                          : local.addSecs(length);
            if (local < to && (over > from || local >= from)) {
                out << CalendarEvent{entry.title, local, over, allDay};
            }
        }
    }
    std::sort(out.begin(), out.end(), [](const CalendarEvent &a, const CalendarEvent &b) {
        return a.start != b.start ? a.start < b.start : a.title < b.title;
    });
    return out;
}
