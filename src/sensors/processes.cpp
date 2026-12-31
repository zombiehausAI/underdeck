#include "sensors/processes.h"

#include "sensors/system.h"

#include <QDir>

#include <algorithm>
#include <unistd.h>

QHash<int, ProcessUse> readProcesses(const QString &root) {
    QHash<int, ProcessUse> out;
    const quint64 page = quint64(sysconf(_SC_PAGESIZE));
    const QStringList entries = QDir(root + "/proc").entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString &entry : entries) {
        bool number = false;
        const int pid = entry.toInt(&number);
        if (!number) {
            continue;
        }
        const QByteArray stat = readFile(root + "/proc/" + entry + "/stat");
        // The name is in brackets and may itself hold spaces and brackets.
        const qsizetype open = stat.indexOf('('), close = stat.lastIndexOf(')');
        if (open < 0 || close < open) {
            continue;
        }
        const QList<QByteArray> fields = stat.mid(close + 2).split(' ');
        if (fields.size() < 22) {
            continue;
        }
        // Counting from the state: user time is the 12th, system time the 13th, resident pages the 22nd.
        out.insert(pid, {QString::fromUtf8(stat.mid(open + 1, close - open - 1)),
                         fields[11].toULongLong() + fields[12].toULongLong(), fields[21].toULongLong() * page});
    }
    return out;
}

Processes::Processes(QString root, QObject *parent) : QObject(parent), m_root(std::move(root)) {
    m_timer.setInterval(2000);
    connect(&m_timer, &QTimer::timeout, this, &Processes::sample);
}

void Processes::watch(bool on) {
    m_watchers = std::max(0, m_watchers + (on ? 1 : -1));
    if (m_watchers && !m_timer.isActive()) {
        m_before.clear();
        m_total = 0;
        sample();
        m_timer.start();
    } else if (!m_watchers) {
        m_timer.stop();
    }
}

void Processes::sample() {
    const auto cpu = readCpu(m_root);
    const QHash<int, ProcessUse> now = readProcesses(m_root);
    if (cpu && m_total && cpu->total > m_total) {
        // A browser is many processes; show it once.
        QHash<QString, std::pair<quint64, quint64>> programs;
        for (auto it = now.begin(); it != now.end(); ++it) {
            const auto old = m_before.constFind(it.key());
            const bool same = old != m_before.cend() && old->name == it->name && it->ticks >= old->ticks;
            auto &[ticks, bytes] = programs[it->name];
            ticks += same ? it->ticks - old->ticks : 0;
            bytes += it->bytes;
        }
        QList<QString> names = programs.keys();
        std::sort(names.begin(), names.end(), [&](const QString &a, const QString &b) {
            return programs[a] != programs[b] ? programs[a] > programs[b] : a < b;
        });
        m_top.clear();
        for (const QString &name : names.mid(0, 8)) {
            m_top << QVariantMap{{"name", name},
                                 {"cpu", 100.0 * programs[name].first / (cpu->total - m_total)},
                                 {"bytes", double(programs[name].second)}};
        }
        emit changed();
    }
    m_total = cpu ? cpu->total : 0;
    m_before = now;
}
