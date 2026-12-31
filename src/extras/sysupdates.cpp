#include "extras/sysupdates.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QStandardPaths>

#include <algorithm>

namespace {
constexpr qint64 kEvery = 3 * 60 * 60 * 1000;
}

QStringList updateWindow(const std::function<bool(const QString &)> &has) {
    if (has(QStringLiteral("arch-ui"))) { // Arch Control, from arch-installer
        return {"arch-ui", "--screen", "updates"};
    }
    if (has(QStringLiteral("plasma-discover"))) {
        return {"plasma-discover", "--mode", "update"};
    }
    return {};
}

namespace {
QStringList installedWindow() {
    return updateWindow([](const QString &tool) { return !QStandardPaths::findExecutable(tool).isEmpty(); });
}
}

QString SystemUpdates::installer() const {
    const QStringList window = installedWindow();
    return window.isEmpty() ? QString() : window.first();
}

void SystemUpdates::openInstaller() {
    const QStringList window = installedWindow();
    if (!window.isEmpty()) {
        emit opening();
        QProcess::startDetached(window.first(), window.mid(1));
    }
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

QStringList pendingNotes(const QString &file, const QString &pacmanLog) {
    QFile pending(file);
    if (!pending.open(QIODevice::ReadOnly)) {
        return {};
    }
    QFile log(pacmanLog);
    if (log.open(QIODevice::ReadOnly)) {
        log.seek(std::max<qint64>(0, log.size() - 512 * 1024)); // a recent upgrade is near the end
        static const QRegularExpression upgrade("\\[([^\\]]+)\\] \\[PACMAN\\] starting full system upgrade");
        QDateTime last;
        for (auto found = upgrade.globalMatch(QString::fromUtf8(log.readAll())); found.hasNext();) {
            last = QDateTime::fromString(found.next().captured(1), Qt::ISODate);
        }
        if (last.isValid() && last > QFileInfo(file).lastModified()) {
            return {};
        }
    }
    QStringList notes;
    for (const QString &line : QString::fromUtf8(pending.read(4096)).split(u'\n', Qt::SkipEmptyParts)) {
        const QString note = line.section(u':', 0, 0).trimmed();
        // Packages are counted live; "not checked" is advice, not something waiting.
        if (!note.isEmpty() && !note.contains(u"package update") && !note.contains(u"not checked")) {
            notes << note;
        }
    }
    return notes;
}

SystemUpdates::SystemUpdates(QObject *parent) : QObject(parent) {
    // Its timer can write at any time, and reading it costs next to nothing.
    m_reread.setInterval(60 * 1000);
    connect(&m_reread, &QTimer::timeout, this, &SystemUpdates::readNotes);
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
        m_reread.stop();
        return;
    }
    m_timer.start();
    m_reread.start();
    readNotes();
    // Tiles come and go as pages turn; asking again each time would be wasteful.
    if (QDateTime::currentMSecsSinceEpoch() - m_checked > kEvery) {
        check();
    }
}

void SystemUpdates::readNotes() {
    QString state = qEnvironmentVariable("XDG_STATE_HOME");
    if (state.isEmpty()) {
        state = QDir::homePath() + "/.local/state";
    }
    const QStringList notes = pendingNotes(state + "/arch-updates/pending", "/var/log/pacman.log");
    if (notes != m_notes) {
        m_notes = notes;
        emit changed();
    }
}

void SystemUpdates::check() {
    readNotes();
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
