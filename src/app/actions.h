#pragma once

#include <QObject>

// Desktop actions for one tap. Each is offered only where the desktop can do it.
class Actions : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool awake READ awake NOTIFY changed) // the screen stays on and unlocked
    Q_PROPERTY(bool quiet READ quiet NOTIFY changed) // do not disturb
    Q_PROPERTY(bool canQuiet READ canQuiet NOTIFY changed)
    Q_PROPERTY(bool canShoot READ canShoot CONSTANT)

public:
    explicit Actions(QObject *parent = nullptr);

    bool awake() const { return m_awake != 0; }
    bool quiet() const { return m_quiet != 0; }
    bool canQuiet() const { return m_canQuiet; }
    bool canShoot() const { return !m_shooter.isEmpty(); }

    Q_INVOKABLE void toggleAwake();
    Q_INVOKABLE void toggleQuiet();
    Q_INVOKABLE void lock();
    // Each ends or pauses the session at once: the caller makes sure it is meant.
    Q_INVOKABLE void suspend();
    Q_INVOKABLE void restart();
    Q_INVOKABLE void shutDown();
    Q_INVOKABLE void logOut();
    Q_INVOKABLE void screenshot(); // of every screen, saved to the Pictures folder

signals:
    void changed();

private:
    // The desktop's cookies; it drops both by itself if Underdeck goes away.
    uint m_awake = 0, m_quiet = 0;
    bool m_canQuiet = false;
    QString m_shooter;
};
