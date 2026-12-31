#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QTimer>

// The timer tile: counts down from the minutes added, or up as a stopwatch from nothing.
class Countdown : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool running READ running NOTIFY changed)
    Q_PROPERTY(bool finished READ finished NOTIFY changed) // until acknowledged
    Q_PROPERTY(bool idle READ idle NOTIFY changed)         // nothing set
    Q_PROPERTY(QString text READ text NOTIFY changed)

public:
    explicit Countdown(QObject *parent = nullptr);

    bool running() const { return m_running; }
    bool finished() const { return m_finished; }
    bool idle() const { return !m_running && !m_finished && m_set == 0 && m_banked == 0; }
    QString text() const;

    Q_INVOKABLE void add(int minutes);
    Q_INVOKABLE void toggle(); // start or pause
    Q_INVOKABLE void clear();
    void tick();

signals:
    void changed();
    void done(); // a countdown reached zero

private:
    qint64 elapsed() const; // milliseconds run so far

    QElapsedTimer m_since;
    QTimer m_timer;
    qint64 m_set = 0, m_banked = 0; // milliseconds: the countdown's length, and time run before a pause
    bool m_running = false, m_finished = false;
};
