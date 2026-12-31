#include "games/downloads.h"

#include "games/steam.h"

#include <QDir>
#include <algorithm>

namespace {
// Bits of a manifest's StateFlags.
constexpr int kUpdateRequired = 2, kUpdateRunning = 256, kPaused = 512, kUpdateStarted = 1024;

QString size(qint64 bytes) {
    return bytes >= 1000000000 ? QString::number(bytes / 1e9, 'f', 1) + " GB"
                               : QString::number(bytes / 1e6, 'f', 0) + " MB";
}
}

QList<Download> steamDownloads(const QString &steam) {
    QList<Download> downloads;
    for (const QString &library : steamLibraries(steam)) {
        const QDir apps(library + "/steamapps");
        for (const QString &file : apps.entryList({"appmanifest_*.acf"}, QDir::Files)) {
            QFile manifest(apps.filePath(file));
            if (!manifest.open(QIODevice::ReadOnly)) {
                continue;
            }
            const QString text = QString::fromUtf8(manifest.read(1024 * 1024));
            const int flags = vdfValue(text, "StateFlags").toInt();
            const qint64 total = vdfValue(text, "BytesToDownload").toLongLong();
            const qint64 done = vdfValue(text, "BytesDownloaded").toLongLong();
            if (!(flags & (kUpdateRequired | kUpdateRunning | kUpdateStarted)) || total <= 0 || done >= total) {
                continue;
            }
            downloads << Download{vdfValue(text, "appid"), vdfValue(text, "name"), done, total,
                                  bool(flags & kPaused), bool(flags & (kUpdateRunning | kUpdateStarted))};
        }
    }
    std::stable_partition(downloads.begin(), downloads.end(),
                          [](const Download &one) { return one.running && !one.paused; });
    return downloads;
}

Downloads::Downloads(QString steam, QObject *parent) : QObject(parent), m_steam(std::move(steam)) {
    m_clock.start();
    m_timer.setInterval(3000);
    connect(&m_timer, &QTimer::timeout, this, &Downloads::read);
}

void Downloads::watch(bool on) {
    m_watchers = std::max(0, m_watchers + (on ? 1 : -1));
    if (m_watchers && !m_timer.isActive()) {
        m_timer.start();
        read();
    } else if (!m_watchers) {
        m_timer.stop();
    }
}

void Downloads::read() {
    QVariantList rows;
    const qint64 now = m_clock.elapsed();
    for (const Download &one : steamDownloads(m_steam)) {
        // Steam rewrites a manifest now and then, so speed is measured between changes.
        Seen &seen = m_seen[one.id];
        if (one.done != seen.done) {
            seen.speed = seen.at && one.done > seen.done ? (one.done - seen.done) * 1000.0 / (now - seen.at) : 0;
            seen.done = one.done;
            seen.at = now;
        } else if (now - seen.at > 60000) {
            seen.speed = 0;
        }
        QString detail = size(one.done) + " of " + size(one.total);
        const QString brief = one.paused ? QStringLiteral("paused") : !one.running ? QStringLiteral("waiting")
                                         : QString::number(int(100 * one.done / one.total)) + " %";
        if (one.paused) {
            detail += " · paused";
        } else if (!one.running) {
            detail += " · waiting";
        } else if (seen.speed > 1000) {
            const int minutes = int((one.total - one.done) / seen.speed / 60) + 1;
            detail += QString(" · %1 MB/s · %2 min left").arg(seen.speed / 1e6, 0, 'f', 1).arg(minutes);
        }
        rows << QVariantMap{{"title", one.name}, {"detail", detail}, {"short", brief},
                            {"share", double(one.done) / one.total}};
    }
    if (rows != m_rows) {
        m_rows = rows;
        emit changed();
    }
}
