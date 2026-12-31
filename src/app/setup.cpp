#include "app/setup.h"

#include "app/screens.h"
#include "app/touch.h"

#include <QGuiApplication>
#include <QScreen>
#include <QSettings>

namespace {
QSettings settings() {
    return QSettings(QStringLiteral("underdeck"), QStringLiteral("underdeck"));
}

QList<ScreenInfo> infos() {
    QList<ScreenInfo> result;
    for (const QScreen *screen : QGuiApplication::screens()) {
        result.append({screen->name(), screen->model()});
    }
    return result;
}

QString label(const QScreen &screen) {
    QStringList parts{screen.model(), screen.name(),
                      QStringLiteral("%1×%2").arg(screen.geometry().width()).arg(screen.geometry().height())};
    parts.removeAll(QString());
    return parts.join(QStringLiteral(" · "));
}
}

Setup::Setup(QObject *parent) : QObject(parent) {
    connect(qGuiApp, &QGuiApplication::screenAdded, this, &Setup::changed, Qt::QueuedConnection);
    connect(qGuiApp, &QGuiApplication::screenRemoved, this, &Setup::changed, Qt::QueuedConnection);
}

int Setup::current() const {
    return chooseScreen(infos(), {}, savedModel(), savedConnector());
}

QVariantList Setup::screens() const {
    QVariantList result;
    const QList<QScreen *> all = QGuiApplication::screens();
    const int chosen = current();
    for (int i = 0; i < all.size(); ++i) {
        const QScreen *screen = all.at(i);
        result << QVariantMap{
            {"connector", screen->name()},
            {"label", label(*screen)},
            {"chosen", i == chosen}};
    }
    return result;
}

bool Setup::needsScreen() const {
    // Asked once, with an Edge already marked; and where there is only one screen, only if
    // there is no Edge. Someone whose chosen screen is now unplugged is not asked again.
    return savedModel().isEmpty() && savedConnector().isEmpty()
        && (current() < 0 || QGuiApplication::screens().size() > 1);
}

bool Setup::needsTouch() const {
    const int index = current();
    if (index < 0 || settings().value("touch/declined").toBool()
        || !infos().at(index).model.contains("XENEON EDGE", Qt::CaseInsensitive)) {
        return false;
    }
    const auto assigned = touch::assignedTo();
    return assigned && assigned->isEmpty();
}

QString Setup::savedModel() const {
    return settings().value("screen/model").toString();
}

QString Setup::savedConnector() const {
    return settings().value("screen/connector").toString();
}

void Setup::choose(const QString &connector) {
    for (const ScreenInfo &screen : infos()) {
        if (screen.connector == connector) {
            settings().setValue("screen/model", screen.model);
            settings().setValue("screen/connector", screen.connector);
            emit screenChosen();
            emit changed();
        }
    }
}

void Setup::setUpTouch() {
    const int index = current();
    if (index >= 0 && touch::assign(infos().at(index).connector)) {
        settings().setValue("touch/declined", true); // done; never ask or redo
        emit changed();
    }
}

int Setup::installTouch(bool undo) {
    QString connector;
    if (!undo) {
        const int edge = chooseScreen(infos(), {});
        if (edge < 0) {
            qInfo("No Xeneon Edge is connected; touch was left as it is.");
            return 0;
        }
        connector = infos().at(edge).connector;
    }
    if (!touch::assign(connector)) {
        qWarning("Could not set up touch. In System Settings, Touchscreen, choose the screen by hand.");
        return 1;
    }
    settings().setValue("touch/declined", true);
    qInfo("Touch is now assigned to %s.", undo ? "no particular screen" : qPrintable(connector));
    return 0;
}

void Setup::declineTouch() {
    settings().setValue("touch/declined", true);
    emit changed();
}
