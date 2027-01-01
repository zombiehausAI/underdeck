#include "app/extrascreens.h"

#include "app/layerwindow.h"
#include "app/setup.h"
#include "app/shellwindow.h"
#include "plugins/sidestage.h"

#include <QGuiApplication>
#include <QQmlContext>
#include <QScreen>
#include <QSettings>

namespace {
QSettings settings() {
    return QSettings(QStringLiteral("underdeck"), QStringLiteral("underdeck"));
}

QStringList chosen() {
    return settings().value("extra/screens").toStringList();
}

QVariantMap tappedOn(const QString &connector) {
    QSettings saved = settings();
    saved.beginGroup("extra/pages/" + connector);
    QVariantMap pages;
    for (const QString &plugin : saved.childKeys()) {
        pages.insert(plugin, saved.value(plugin));
    }
    return pages;
}
}

ExtraScreens::ExtraScreens(Stage &stage, const Setup &setup, QObject *parent)
    : QObject(parent), m_stage(stage), m_setup(setup) {}

void ExtraScreens::start(const ShellWindow &dashboard, std::function<void(QQuickView *)> prepare) {
    m_dashboard = &dashboard;
    m_prepare = std::move(prepare);
    connect(&m_stage, &Stage::changed, this, &ExtraScreens::refresh);
    connect(qGuiApp, &QGuiApplication::screenAdded, this, &ExtraScreens::refresh);
    connect(qGuiApp, &QGuiApplication::screenRemoved, this, &ExtraScreens::refresh);
    connect(&m_setup, &Setup::screenChosen, this, &ExtraScreens::refresh);
    refresh();
}

void ExtraScreens::refresh() {
    QMetaObject::invokeMethod(this, &ExtraScreens::update, Qt::QueuedConnection);
}

void ExtraScreens::stop() {
    m_dashboard = nullptr;
    qDeleteAll(m_views);
    m_views.clear();
}

void ExtraScreens::setHidden(bool hidden) {
    m_hidden = hidden;
    refresh();
}

QVariantList ExtraScreens::screens() const {
    const QScreen *taken = m_dashboard ? m_dashboard->screen() : nullptr;
    const QStringList on = chosen();
    QVariantList result;
    for (const QScreen *screen : QGuiApplication::screens()) {
        if (m_dashboard && screen != taken) {
            QStringList parts{screen->model(), screen->name()};
            parts.removeAll(QString());
            result << QVariantMap{{"connector", screen->name()},
                                  {"label", parts.join(QStringLiteral(" · "))},
                                  {"chosen", on.contains(screen->name())}};
        }
    }
    return result;
}

void ExtraScreens::toggle(const QString &connector) {
    QStringList on = chosen();
    if (!on.removeOne(connector)) {
        on << connector;
    }
    settings().setValue("extra/screens", on);
    refresh();
}

void ExtraScreens::update() {
    emit changed();
    if (!m_dashboard) {
        return;
    }
    QHash<QString, QScreen *> wanted;
    if (!m_hidden && m_stage.plugin()) {
        const QStringList on = chosen();
        for (QScreen *screen : QGuiApplication::screens()) {
            if (on.contains(screen->name()) && screen != m_dashboard->screen()) {
                wanted.insert(screen->name(), screen);
            }
        }
    }
    for (const QString &connector : m_views.keys()) {
        if (!wanted.contains(connector) || m_views.value(connector)->screen() != wanted.value(connector)) {
            QQuickView *view = m_views.take(connector);
            qInfo("Game screen %s released.", qPrintable(connector));
            view->hide();
            view->deleteLater();
        }
    }
    const QStringList on = chosen();
    for (auto screen = wanted.cbegin(); screen != wanted.cend(); ++screen) {
        if (m_views.contains(screen.key())) {
            continue;
        }
        const auto prepare = [&](QQuickView *view) {
            m_prepare(view);
            auto *side = new SideStage(m_stage, on.indexOf(screen.key()) + 1, tappedOn(screen.key()), view);
            connect(side, &SideStage::chosen, side, [connector = screen.key()](const QString &plugin, const QString &page) {
                settings().setValue("extra/pages/" + connector + "/" + plugin, page);
            });
            view->rootContext()->setContextProperty(QStringLiteral("pluginScreen"), side);
        };
        qInfo("Game screen on %s.", qPrintable(screen.key()));
        m_views.insert(screen.key(), layerWindow(screen.value(), QStringLiteral("qrc:/qml/SideScreen.qml"), prepare).release());
    }
}
