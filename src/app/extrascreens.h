#pragma once

#include "plugins/stage.h"

#include <QHash>
#include <QQuickView>
#include <QStringList>
#include <QVariantList>
#include <functional>
#include <memory>

class Setup;
class ShellWindow;

// Other screens the user gave to game pages. Each gets a window only while a plugin has the
// screen, and is the desktop's the rest of the time.
class ExtraScreens : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList screens READ screens NOTIFY changed) // connector, label, chosen

public:
    ExtraScreens(Stage &stage, const Setup &setup, QObject *parent = nullptr);

    // Until this is called, as in a preview, no window is ever made.
    void start(const ShellWindow &dashboard, std::function<void(QQuickView *)> prepare);
    void stop();
    void setHidden(bool hidden);

    // Every screen but the dashboard's.
    QVariantList screens() const;
    Q_INVOKABLE void toggle(const QString &connector);

    // Queued, so a window is never taken away from under the tap that asked for it.
    void refresh();

signals:
    void changed();

private:
    void update();

    Stage &m_stage;
    const Setup &m_setup;
    const ShellWindow *m_dashboard = nullptr;
    std::function<void(QQuickView *)> m_prepare;
    QHash<QString, QQuickView *> m_views; // by connector, owned
    bool m_hidden = false;
};
