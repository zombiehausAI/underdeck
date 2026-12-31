#pragma once

#include <QObject>
#include <QScreen>
#include <functional>

// Keeps programs started from the dashboard off its screen. A Wayland program cannot place
// another's windows, so the desktop is asked: KWin by a script, Sway and Hyprland by moving
// their focus first. Other desktops decide for themselves.
class Placer : public QObject {
    Q_OBJECT

public:
    explicit Placer(std::function<QScreen *()> dashboard, QObject *parent = nullptr);
    ~Placer() override;

    void prepare(); // call just before starting a program

private:
    std::function<QScreen *()> m_dashboard;
};
