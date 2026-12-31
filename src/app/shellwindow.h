#pragma once

#include <QObject>
#include <QPointer>
#include <QQuickView>
#include <functional>
#include <memory>

class Setup;

// The dashboard's window: a layer-shell surface that owns one screen and never takes
// keyboard focus. It goes away with the screen and comes back when the screen does.
class ShellWindow : public QObject {
    Q_OBJECT

public:
    // prepare is given each new view before its content loads.
    ShellWindow(QString wantedConnector, const Setup &setup, std::function<void(QQuickView *)> prepare,
                QObject *parent = nullptr);

    QQuickView *view() const { return m_view.get(); }
    QScreen *screen() const { return m_view ? m_screen.data() : nullptr; }
    // Hidden means no window at all, so the screen is free for other programs.
    void setHidden(bool hidden);
    bool hidden() const { return m_hidden; }
    void refresh();
    // Lets the dashboard have the keyboard, while a panel for typing is open.
    void setTyping(bool typing);

private:
    void open(QScreen *screen);
    void fit();
    void focus();

    QString m_wanted;
    const Setup &m_setup;
    std::function<void(QQuickView *)> m_prepare;
    QPointer<QScreen> m_screen;
    std::unique_ptr<QQuickView> m_view;
    bool m_hidden = false;
    bool m_typing = false;
};
