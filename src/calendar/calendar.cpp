#include "calendar/calendar.h"

#include "calendar/ics.h"

#include <QFile>
#include <QNetworkReply>
#include <QSettings>
#include <QUrl>

#include <algorithm>

namespace {
constexpr qint64 kLargest = 8 * 1024 * 1024;

QSettings settings() {
    return QSettings(QStringLiteral("underdeck"), QStringLiteral("underdeck"));
}
}

Calendar::Calendar(QObject *parent) : QObject(parent) {
    m_fetch.setInterval(15 * 60 * 1000);
    connect(&m_fetch, &QTimer::timeout, this, &Calendar::refresh);
    m_fetch.start();
    m_tidy.setInterval(60 * 1000); // events that are over drop off
    connect(&m_tidy, &QTimer::timeout, this, &Calendar::publish);
    m_tidy.start();
    refresh();
}

QStringList Calendar::addresses() const {
    return settings().value("calendar/addresses").toStringList();
}

int Calendar::count() const {
    return addresses().size();
}

bool Calendar::add(const QString &address) {
    QString text = address.trimmed();
    if (text.startsWith("webcal://")) {
        text = "https://" + text.mid(9);
    }
    // The address is a secret that opens the calendar, so it only travels encrypted.
    const bool web = text.startsWith("https://") && QUrl(text, QUrl::StrictMode).isValid();
    const bool file = text.startsWith('/') && text.endsWith(".ics") && QFile::exists(text);
    if (!web && !file) {
        return false;
    }
    QStringList list = addresses();
    if (!list.contains(text)) {
        list << text;
        settings().setValue("calendar/addresses", list);
    }
    fetch(text);
    emit changed();
    return true;
}

void Calendar::removeAll() {
    settings().remove("calendar");
    m_files.clear();
    m_status.clear();
    publish();
}

void Calendar::refresh() {
    const QStringList list = addresses();
    for (const QString &address : list) {
        fetch(address);
    }
    publish();
}

void Calendar::fetch(const QString &address) {
    if (address.startsWith('/')) {
        QFile file(address);
        if (file.open(QIODevice::ReadOnly) && file.size() <= kLargest) {
            m_files.insert(address, file.readAll());
        }
        publish();
        return;
    }
    QNetworkRequest request{QUrl(address)};
    request.setHeader(QNetworkRequest::UserAgentHeader, "underdeck");
    request.setTransferTimeout(20000);
    QNetworkReply *reply = m_network.get(request);
    connect(reply, &QNetworkReply::finished, this, [this, reply, address] {
        reply->deleteLater();
        if (!addresses().contains(address)) {
            return; // removed while on its way
        }
        const QByteArray data = reply->error() == QNetworkReply::NoError ? reply->read(kLargest) : QByteArray();
        if (data.contains("BEGIN:VCALENDAR")) {
            m_files.insert(address, data);
            m_status.clear();
        } else {
            m_status = QStringLiteral("A calendar could not be fetched.");
        }
        publish();
    });
}

void Calendar::publish() {
    const QDateTime now = QDateTime::currentDateTime();
    const QDateTime from = QDate(now.date().year(), now.date().month(), 1).startOfDay();
    QList<CalendarEvent> all;
    for (const QByteArray &file : std::as_const(m_files)) {
        all += readCalendar(file, from, from.addMonths(3));
    }
    std::sort(all.begin(), all.end(), [](const CalendarEvent &a, const CalendarEvent &b) { return a.start < b.start; });
    QVariantList events;
    for (const CalendarEvent &event : std::as_const(all)) {
        events << QVariantMap{{"title", event.title}, {"start", event.start}, {"end", event.end},
                              {"allDay", event.allDay}, {"over", event.end <= now}};
    }
    if (events != m_events) {
        m_events = events;
    }
    emit changed();
}
