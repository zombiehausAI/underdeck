#include "app/layerwindow.h"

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

void fit(QQuickView *view, const QScreen *screen) {
    const QSize size = screen->geometry().size();
    setHeight(Window::get(view), size.height());
    view->resize(size);
}
}

std::unique_ptr<QQuickView> layerWindow(QScreen *screen, const QString &qml,
                                        const std::function<void(QQuickView *)> &prepare) {
    auto view = std::make_unique<QQuickView>();
    view->setScreen(screen);
    // Older LayerShellQt takes the screen from the window, and Qt moves a window to whichever
    // screen its position lies on, so it has to be there before the surface is made.
    view->setGeometry(screen->geometry());
    view->setFlags(Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus);
    view->setResizeMode(QQuickView::SizeRootObjectToView);
    // An alpha channel, so a see-through background shows the desktop wallpaper.
    QSurfaceFormat format = view->format();
    format.setAlphaBufferSize(8);
    view->setFormat(format);
    view->setColor(Qt::transparent);

    Window *layer = Window::get(view.get());
    layer->setScope(QStringLiteral("underdeck"));
    chooseOutput(layer, screen);
    layer->setLayer(Window::LayerTop);
    // An exclusive zone only counts when anchored to one edge and both its neighbours,
    // so the height is set by hand instead of anchoring to the bottom too.
    layer->setAnchors(Window::Anchors(Window::AnchorTop | Window::AnchorLeft | Window::AnchorRight));
    layer->setKeyboardInteractivity(Window::KeyboardInteractivityNone);

    QQuickView *made = view.get();
    QObject::connect(screen, &QScreen::geometryChanged, made, [made, screen] { fit(made, screen); });
    QObject::connect(view->engine(), &QQmlEngine::quit, qGuiApp, &QGuiApplication::quit);
    fit(made, screen);
    prepare(made);
    view->setSource(QUrl(qml));
    view->show();
    return view;
}
