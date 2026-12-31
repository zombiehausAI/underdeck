#pragma once

#include <QDateTime>
#include <QList>
#include <QString>

struct CalendarEvent {
    QString title;
    QDateTime start, end; // local time
    bool allDay = false;
};

// The events of an iCalendar file that touch the time between from and to, in order, with
// repeating ones written out.
QList<CalendarEvent> readCalendar(const QByteArray &ics, const QDateTime &from, const QDateTime &to);
