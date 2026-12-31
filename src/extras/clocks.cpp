#include "extras/clocks.h"

#include <QDateTime>
#include <QSettings>
#include <QTimeZone>

namespace {
const QStringList kZones{
    "Pacific/Honolulu", "America/Anchorage", "America/Los_Angeles", "America/Denver", "America/Chicago",
    "America/New_York", "America/Halifax", "America/Sao_Paulo", "UTC", "Europe/London", "Europe/Dublin",
    "Europe/Lisbon", "Europe/Paris", "Europe/Berlin", "Europe/Stockholm", "Europe/Warsaw", "Europe/Athens",
    "Europe/Helsinki", "Europe/Moscow", "Africa/Cairo", "Africa/Johannesburg", "Asia/Dubai", "Asia/Kolkata",
    "Asia/Bangkok", "Asia/Singapore", "Asia/Hong_Kong", "Asia/Manila", "Asia/Tokyo", "Asia/Seoul",
    "Australia/Perth", "Australia/Sydney", "Pacific/Auckland"};

QSettings settings() {
    return QSettings(QStringLiteral("underdeck"), QStringLiteral("underdeck"));
}

QString city(const QString &zone) {
    return zone.section('/', -1).replace('_', ' ');
}
}

Clocks::Clocks(QObject *parent) : QObject(parent) {
    // Often enough that the minute is never visibly late.
    m_minute.setInterval(2000);
    connect(&m_minute, &QTimer::timeout, this, [this, last = QString()]() mutable {
        const QString now = QDateTime::currentDateTime().toString("yyyyMMddHHmm");
        if (now != last) {
            last = now;
            emit changed();
        }
    });
    m_minute.start();
}

QVariantList Clocks::chosen() const {
    const QDateTime now = QDateTime::currentDateTime();
    QVariantList out;
    for (const QString &name : settings().value("clocks/zones").toStringList()) {
        const QTimeZone zone(name.toUtf8());
        if (!zone.isValid()) {
            continue;
        }
        const QDateTime there = now.toTimeZone(zone);
        // As words, so that nothing later turns it back into the time here.
        out << QVariantMap{{"city", city(name)},
                           {"hour", there.time().hour()},
                           {"minute", there.time().minute()},
                           {"days", int(now.date().daysTo(there.date()))}};
    }
    return out;
}

QVariantList Clocks::choices() const {
    const QStringList mine = settings().value("clocks/zones").toStringList();
    QVariantList out;
    for (const QString &zone : kZones) {
        out << QVariantMap{{"name", zone}, {"label", city(zone)}, {"current", mine.contains(zone)}};
    }
    return out;
}

void Clocks::toggle(const QString &zone) {
    if (!QTimeZone(zone.toUtf8()).isValid()) {
        return;
    }
    QStringList mine = settings().value("clocks/zones").toStringList();
    if (!mine.removeOne(zone)) {
        mine << zone;
    }
    settings().setValue("clocks/zones", mine);
    emit changed();
}
