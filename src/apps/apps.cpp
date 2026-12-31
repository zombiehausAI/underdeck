#include "apps/apps.h"

#include <QDir>
#include <QFile>
#include <QIcon>
#include <QLocale>
#include <QProcess>
#include <QSettings>
#include <QStandardPaths>
#include <QUrl>
#include <algorithm>

namespace {
QSettings settings() {
    return QSettings(QStringLiteral("underdeck"), QStringLiteral("underdeck"));
}

// The package's own Qt has no plugin that learns the desktop's icon theme, so read KDE's
// choice here and fall back to the themes most systems have.
void chooseIconTheme() {
    // Also without that plugin, look where the desktop standard puts icons.
    QStringList themes = QIcon::themeSearchPaths(), loose = QIcon::fallbackSearchPaths();
    themes << QDir::homePath() + "/.icons";
    for (const QString &data : QStandardPaths::standardLocations(QStandardPaths::GenericDataLocation)) {
        themes << data + "/icons";
        loose << data + "/pixmaps";
    }
    themes.removeDuplicates();
    QIcon::setThemeSearchPaths(themes);
    QIcon::setFallbackSearchPaths(loose);
    if (!QIcon::themeName().isEmpty() && QIcon::themeName() != QLatin1String("hicolor")) {
        return;
    }
    const QString globals = QStandardPaths::locate(QStandardPaths::GenericConfigLocation, "kdeglobals");
    const QString chosen = QSettings(globals, QSettings::IniFormat).value("Icons/Theme").toString();
    for (const QString &theme : {chosen, QStringLiteral("breeze-dark"), QStringLiteral("Adwaita")}) {
        for (const QString &path : QIcon::themeSearchPaths()) {
            if (!theme.isEmpty() && QFile::exists(path + "/" + theme + "/index.theme")) {
                QIcon::setThemeName(theme);
                return;
            }
        }
    }
}
}

Apps::Apps(QObject *parent) : QObject(parent) {
    chooseIconTheme();
    refresh();
}

void Apps::refresh() {
    m_apps = installedApps(QStandardPaths::standardLocations(QStandardPaths::GenericDataLocation),
                           qEnvironmentVariable("XDG_CURRENT_DESKTOP"), QLocale().name());
    m_apps.removeIf([](const AppEntry &app) { return app.id == QLatin1String("underdeck.desktop"); });
    publish();
}

void Apps::publish() {
    const QStringList favourites = settings().value("apps/favourites").toStringList();
    const QStringList added = settings().value("apps/games").toStringList();
    const QStringList removed = settings().value("apps/notGames").toStringList();
    QVariantList first, rest;
    for (const AppEntry &app : std::as_const(m_apps)) {
        const bool favourite = favourites.contains(app.id);
        (favourite ? first : rest) << QVariantMap{
            {"id", app.id}, {"name", app.name}, {"icon", QUrl::toPercentEncoding(app.icon)}, {"favourite", favourite},
            {"game", countsAsGame(app, added, removed)}};
    }
    m_all = first + rest;
    emit changed();
}

void Apps::toggleFavourite(const QString &id) {
    QStringList favourites = settings().value("apps/favourites").toStringList();
    if (!favourites.removeOne(id)) {
        favourites << id;
    }
    settings().setValue("apps/favourites", favourites);
    publish();
}

void Apps::toggleGame(const QString &id) {
    const auto app = std::find_if(m_apps.cbegin(), m_apps.cend(), [&](const AppEntry &a) { return a.id == id; });
    if (app == m_apps.cend()) {
        return;
    }
    QStringList added = settings().value("apps/games").toStringList();
    QStringList removed = settings().value("apps/notGames").toStringList();
    const bool now = !countsAsGame(*app, added, removed);
    added.removeAll(id);
    removed.removeAll(id);
    // Only what differs from the program's own category needs remembering.
    if (now != app->game) {
        (now ? added : removed) << id;
    }
    settings().setValue("apps/games", added);
    settings().setValue("apps/notGames", removed);
    publish();
}

void Apps::launch(const QString &id) {
    const auto app = std::find_if(m_apps.cbegin(), m_apps.cend(), [&](const AppEntry &a) { return a.id == id; });
    if (app != m_apps.cend()) {
        emit launching();
        QProcess::startDetached(app->command.first(), app->command.mid(1), app->directory);
    }
}

QPixmap IconProvider::requestPixmap(const QString &id, QSize *size, const QSize &requested) {
    const QString name = QUrl::fromPercentEncoding(id.toUtf8());
    const QIcon icon = name.startsWith(u'/') ? QIcon(name)
                                             : QIcon::fromTheme(name, QIcon::fromTheme("application-x-executable"));
    const QPixmap pixmap = icon.pixmap(requested.isValid() ? requested : QSize(128, 128));
    if (size) {
        *size = pixmap.size();
    }
    return pixmap;
}
