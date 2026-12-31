#include "app/shellwindow.h"

#include "app/screens.h"
#include "app/setup.h"

#include <LayerShellQt/window.h>
#include <QGuiApplication>
#include <QQmlEngine>
#include <QScreen>
#include <QSurfaceFormat>

using LayerShellQt::Window;

namespace {
// Calls added in later LayerShellQt releases. Without them Qt's own window screen and size
// are what the surface uses.
template <typename Layer>
void chooseOutput(Layer *layer, QScreen *screen) {
    if constexpr (requires { layer->setScreen(screen); }) {
        layer->setScreen(screen);
    }
    if constexpr (requires { layer->setActivateOnShow(false); }) {
        layer->setActivateOnShow(false);
    }
    if constexpr (requires { layer->setCloseOnDismissed(false); }) {
        layer->setCloseOnDismissed(false);
    }
}

template <typename Layer>
void setHeight(Layer *layer, int height) {
    if constexpr (requires { layer->setDesiredSize(QSize()); }) {
        layer->setDesiredSize(QSize(0, height));
    }
    layer->setExclusiveZone(height);
}
}

ShellWindow::ShellWindow(QString wantedConnector, const Setup &setup, std::function<void(QQuickView *)> prepare,
                         QObject *parent)
    : QObject(parent), m_wanted(std::move(wantedConnector)), m_setup(setup), m_prepare(std::move(prepare)) {
    // Queued, so that Qt has finished adding or removing the screen before we look.
    connect(qGuiApp, &QGuiApplication::screenAdded, this, &ShellWindow::refresh, Qt::QueuedConnection);
    connect(qGuiApp, &QGuiApplication::screenRemoved, this, &ShellWindow::refresh, Qt::QueuedConnection);
    refresh();
}

void ShellWindow::refresh() {
    const QList<QScreen *> screens = QGuiApplication::screens();
    QList<ScreenInfo> infos;
    for (const QScreen *screen : screens) {
        infos.append({screen->name(), screen->model()});
    }
    const int index = chooseScreen(infos, m_wanted, m_setup.savedModel(), m_setup.savedConnector());
    QScreen *target = index < 0 || m_hidden ? nullptr : screens.at(index);
    if (target && target == m_screen && m_view) {
        return;
    }
    // We may be called from inside the view, by its own Hide button.
    if (m_view) {
        m_view->hide();
        m_view.release()->deleteLater();
    }
    m_screen = target;
    if (target) {
        open(target);
    } else if (!m_hidden) {
        qInfo("Waiting for the screen.");
    }
}

void ShellWindow::setTyping(bool typing) {
    m_typing = typing;
    if (m_view) {
        focus();
        m_view->requestUpdate(); // the change travels with the next frame
    }
}

void ShellWindow::focus() {
    m_view->setFlag(Qt::WindowDoesNotAcceptFocus, !m_typing);
    // On demand: a tap on the panel gives it the keyboard, and a click elsewhere takes it away,
    // so something can still be copied from another window.
    Window::get(m_view.get())
        ->setKeyboardInteractivity(m_typing ? Window::KeyboardInteractivityOnDemand
                                            : Window::KeyboardInteractivityNone);
}

void ShellWindow::setHidden(bool hidden) {
    m_hidden = hidden;
    refresh();
}

void ShellWindow::open(QScreen *screen) {
    m_view = std::make_unique<QQuickView>();
    m_view->setScreen(screen);
    // Older LayerShellQt takes the screen from the window, and Qt moves a window to whichever
    // screen its position lies on, so it has to be there before the surface is made.
    m_view->setGeometry(screen->geometry());
    m_view->setFlags(Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus);
    m_view->setResizeMode(QQuickView::SizeRootObjectToView);
    // An alpha channel, so a see-through background shows the desktop wallpaper.
    QSurfaceFormat format = m_view->format();
    format.setAlphaBufferSize(8);
    m_view->setFormat(format);
    m_view->setColor(Qt::transparent);

    Window *layer = Window::get(m_view.get());
    layer->setScope(QStringLiteral("underdeck"));
    chooseOutput(layer, screen);
    layer->setLayer(Window::LayerTop);
    // An exclusive zone only counts when anchored to one edge and both its neighbours,
    // so the height is set by hand instead of anchoring to the bottom too.
    layer->setAnchors(Window::Anchors(Window::AnchorTop | Window::AnchorLeft | Window::AnchorRight));
    focus();

    connect(screen, &QScreen::geometryChanged, m_view.get(), [this] { fit(); });
    connect(m_view->engine(), &QQmlEngine::quit, qGuiApp, &QGuiApplication::quit);
    fit();
    m_prepare(m_view.get());
    m_view->setSource(QUrl(QStringLiteral("qrc:/qml/Dashboard.qml")));
    m_view->show();
    qInfo("Window on %s (%s), %dx%d at scale %.2f.", qPrintable(screen->name()), qPrintable(screen->model()),
          screen->geometry().width(), screen->geometry().height(), screen->devicePixelRatio());
}

void ShellWindow::fit() {
    const QSize size = m_screen->geometry().size();
    setHeight(Window::get(m_view.get()), size.height());
    m_view->resize(size);
}
