#pragma once

#include <QLocalServer>
#include <QObject>
#include <QSystemTrayIcon>
#include <memory>
#include <functional>
#include <QMenu>

// Showing and hiding, the tray icon, starting with the desktop, and keeping to one copy.
class Control : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool autostart READ autostart WRITE setAutostart NOTIFY autostartChanged)
    Q_PROPERTY(bool covers READ covers WRITE setCovers NOTIFY coversChanged)
    Q_PROPERTY(bool fahrenheit READ fahrenheit WRITE setFahrenheit NOTIFY fahrenheitChanged)
    Q_PROPERTY(int dimLevel READ dimLevel WRITE setDimLevel NOTIFY nightChanged) // percent, 0 is off
    Q_PROPERTY(int dimFrom READ dimFrom WRITE setDimFrom NOTIFY nightChanged)    // hour of the day
    Q_PROPERTY(int dimTo READ dimTo WRITE setDimTo NOTIFY nightChanged)

public:
    explicit Control(QObject *parent = nullptr);

    // False when another copy is running; it has then been asked to show itself.
    bool claim();
    void release() { m_server.close(); } // lets a restarted copy take over
    void manage(std::function<void(bool hidden)> setHidden);

    bool autostart() const;
    void setAutostart(bool on);
    bool covers() const;
    void setCovers(bool on);
    bool fahrenheit() const;
    void setFahrenheit(bool on);

    int dimLevel() const { return number("night/level", 0); }
    int dimFrom() const { return number("night/from", 23); }
    int dimTo() const { return number("night/to", 7); }
    void setDimLevel(int level) { setNumber("night/level", level); }
    void setDimFrom(int hour) { setNumber("night/from", hour); }
    void setDimTo(int hour) { setNumber("night/to", hour); }

    Q_INVOKABLE void hide() { apply(true); }
    Q_INVOKABLE void quit();

signals:
    void autostartChanged();
    void coversChanged();
    void fahrenheitChanged();
    void nightChanged();

private:
    void apply(bool hidden);
    int number(const char *key, int fallback) const;
    void setNumber(const char *key, int value);

    std::function<void(bool)> m_setHidden;
    QLocalServer m_server;
    std::unique_ptr<QMenu> m_menu;
    std::unique_ptr<QSystemTrayIcon> m_tray;
};
