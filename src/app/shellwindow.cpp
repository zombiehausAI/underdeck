#include "app/shellwindow.h"

#include "app/layerwindow.h"
#include "app/screens.h"
#include "app/setup.h"

#include <LayerShellQt/window.h>
#include <QGuiApplication>
#include <QScreen>

using LayerShellQt::Window;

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
    m_view = layerWindow(screen, QStringLiteral("qrc:/qml/Dashboard.qml"), m_prepare);
    focus();
    qInfo("Window on %s (%s), %dx%d at scale %.2f.", qPrintable(screen->name()), qPrintable(screen->model()),
          screen->geometry().width(), screen->geometry().height(), screen->devicePixelRatio());
}
