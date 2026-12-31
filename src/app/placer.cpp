#include "app/placer.h"

#include "app/placement.h"

#include <QDBusConnection>
#include <QDBusInterface>
#include <QDateTime>
#include <QFile>
#include <QGuiApplication>
#include <QProcess>
#include <QStandardPaths>

namespace {
const QString kPlugin = QStringLiteral("underdeck-placement");
// Games can take minutes to show their first window.
constexpr qint64 kWindowMs = 5 * 60 * 1000;

QDBusInterface kwin() {
    return QDBusInterface(QStringLiteral("org.kde.KWin"), QStringLiteral("/Scripting"),
                          QStringLiteral("org.kde.kwin.Scripting"));
}
}

Placer::Placer(std::function<QScreen *()> dashboard, QObject *parent)
    : QObject(parent), m_dashboard(std::move(dashboard)) {}

Placer::~Placer() {
    kwin().call(QStringLiteral("unloadScript"), kPlugin);
}

void Placer::prepare() {
    const QScreen *dashboard = m_dashboard();
    if (!dashboard) {
        return; // hidden: the screen is free for anything
    }
    QList<ScreenArea> screens;
    for (const QScreen *screen : QGuiApplication::screens()) {
        const QSize size = screen->geometry().size();
        screens.append({screen->name(), qint64(size.width()) * size.height()});
    }
    const QString target = launchScreen(screens, dashboard->name());
    if (target.isEmpty()) {
        return;
    }
    if (qEnvironmentVariableIsSet("SWAYSOCK")) {
        QProcess::execute(QStringLiteral("swaymsg"), {"focus", "output", target});
        return;
    }
    if (qEnvironmentVariableIsSet("HYPRLAND_INSTANCE_SIGNATURE")) {
        QProcess::execute(QStringLiteral("hyprctl"), {"dispatch", "focusmonitor", target});
        return;
    }
    QDBusInterface scripting = kwin();
    if (!scripting.isValid()) {
        return;
    }
    QFile script(QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation) + "/underdeck-placement.js");
    if (!script.open(QIODevice::WriteOnly)) {
        return;
    }
    script.write(placementScript(dashboard->name(), target,
                                 QDateTime::currentMSecsSinceEpoch() + kWindowMs).toUtf8());
    script.close();
    scripting.call(QStringLiteral("unloadScript"), kPlugin);
    scripting.call(QStringLiteral("loadScript"), script.fileName(), kPlugin);
    scripting.call(QStringLiteral("start"));
}
