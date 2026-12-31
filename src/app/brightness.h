#pragma once

#include <QObject>
#include <QTimer>
#include <functional>

// What `ddcutil detect --brief` lists: the I2C bus of the screen on a connector, or -1.
int ddcBus(const QByteArray &detect, const QString &connector);
// The share in the answer to `ddcutil getvcp 10 --brief`, or -1.
double ddcShare(const QByteArray &answer);

// The backlight of the screen the dashboard is on. KDE's brightness service is used where it
// runs, and otherwise ddcutil, if it is installed and may reach the screen.
class Brightness : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool ready READ ready NOTIFY changed)
    Q_PROPERTY(double level READ level NOTIFY changed) // 0 to 1

public:
    // Never set lower than this: the screen has to be seen to be touched.
    static constexpr double kLowest = 0.1;

    struct Screen {
        QString model, connector;
    };

    explicit Brightness(std::function<Screen()> screen, QObject *parent = nullptr);

    bool ready() const { return !m_display.isEmpty() || m_bus >= 0; }
    double level() const { return m_level; }
    Q_INVOKABLE void refresh(); // finds the screen's control and reads it
    Q_INVOKABLE void set(double level);

signals:
    void changed();

private slots:
    void reread(); // KDE says something changed

private:
    bool askKde(const Screen &screen);
    void askDdc(const Screen &screen);
    void write();
    void show(double level);

    std::function<Screen()> m_screen;
    QTimer m_write; // a slider sends faster than a screen takes it
    QString m_display; // KDE's object for the screen
    int m_bus = -1, m_maximum = 0;
    double m_level = 0;
    bool m_busy = false;
};
