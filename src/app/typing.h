#pragma once

#include <QObject>

// Whether anything on the dashboard wants the keyboard. It is taken only while a panel for
// typing or pasting is open; otherwise the dashboard must never take it from a game.
class Typing : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool wanted READ wanted NOTIFY wantedChanged)
    // Whether the panels for typing show a keyboard of their own.
    Q_PROPERTY(bool keys MEMBER m_keys NOTIFY keysChanged)

public:
    using QObject::QObject;

    bool wanted() const { return m_holders > 0; }
    Q_INVOKABLE void hold() {
        if (++m_holders == 1) {
            emit wantedChanged();
        }
    }
    Q_INVOKABLE void release() {
        if (m_holders > 0 && --m_holders == 0) {
            emit wantedChanged();
        }
    }

signals:
    void wantedChanged();
    void keysChanged();

private:
    int m_holders = 0;
    bool m_keys = true;
};
