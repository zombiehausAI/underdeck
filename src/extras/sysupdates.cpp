#include "extras/sysupdates.h"

#include <QDateTime>
#include <QStandardPaths>

#include <algorithm>

namespace {
constexpr qint64 kEvery = 3 * 60 * 60 * 1000;
}

int countUpdates(const QString &tool, const QByteArray &output) {
    int count = 0;
    for (const QByteArray &raw : output.split('\n')) {
        const QByteArray line = raw.trimmed();
        if (line.isEmpty()) {
            continue;
        }
        if (tool == "checkupdates") { // "name 1-1 -> 1-2"
            count += line.contains(" -> ");
        } else if (tool == "dnf") { // "name.arch  version  repo", then perhaps a list of what is replaced
            if (line.startsWith("Obsoleting")) {
                break;
            }
            const QList<QByteArray> words = line.simplified().split(' ');
            count += words.size() == 3 && words.first().contains('.');
        } else if (tool == "zypper") { // a table; updates are marked "v"
            count += line.startsWith("v ") || line.startsWith("v|");
        } else if (tool == "apt") { // "name/suite version arch [upgradable from: x]"
            count += line.contains("[upgradable");
        } else { // flatpak: one line each
            ++count;
        }
    }
    return count;
}

SystemUpdates::SystemUpdates(QObject *parent) : QObject(parent) {
    m_timer.setInterval(kEvery);
    connect(&m_timer, &QTimer::timeout, this, &SystemUpdates::check);
}

SystemUpdates::~SystemUpdates() {
    for (QProcess *process : std::as_const(m_processes)) {
        process->disconnect(this);
        process->kill();
        process->waitForFinished(1000);
    }
}

void SystemUpdates::watch(bool on) {
    m_watchers = std::max(0, m_watchers + (on ? 1 : -1));
    if (!m_watchers) {
        m_timer.stop();
        return;
    }
    m_timer.start();
    // Tiles come and go as pages turn; asking again each time would be wasteful.
    if (QDateTime::currentMSecsSinceEpoch() - m_checked > kEvery) {
        check();
    }
}

void SystemUpdates::check() {
    if (m_running) {
        return;
    }
    m_checked = QDateTime::currentMSecsSinceEpoch();
    const auto has = [](const QString &tool) { return !QStandardPaths::findExecutable(tool).isEmpty(); };
    // None of these needs root or changes anything.
    if (has("checkupdates")) {
        run("checkupdates", {}, m_system);
    } else if (has("dnf")) {
        run("dnf", {"check-update", "--quiet"}, m_system);
    } else if (has("zypper")) {
        run("zypper", {"--non-interactive", "--quiet", "list-updates"}, m_system);
    } else if (has("apt")) {
        run("apt", {"list", "--upgradable"}, m_system);
    }
    if (has("flatpak")) {
        run("flatpak", {"remote-ls", "--updates", "--columns=application"}, m_flatpak);
    }
    emit changed();
}

void SystemUpdates::run(const QString &tool, const QStringList &arguments, int &into) {
    auto *process = new QProcess(this);
    m_processes << process;
    ++m_running;
    const auto done = [this, process, tool, &into](bool worked) {
        into = worked ? countUpdates(tool, process->readAllStandardOutput()) : -1;
        m_processes.removeOne(process);
        process->deleteLater();
        --m_running;
        emit changed();
    };
    connect(process, &QProcess::finished, this, [tool, done](int code, QProcess::ExitStatus status) {
        // checkupdates says "nothing to do" with 2, dnf says "there are some" with 100.
        done(status == QProcess::NormalExit
             && (code == 0 || (tool == "checkupdates" && code == 2) || (tool == "dnf" && code == 100)));
    });
    connect(process, &QProcess::errorOccurred, this, [done](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            done(false);
        }
    });
    process->start(tool, arguments);
}
