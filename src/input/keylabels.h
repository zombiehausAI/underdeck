#pragma once

#include <QObject>
#include <QStringList>
#include <QVariantMap>

struct wl_keyboard;
struct xkb_keymap;

// What each key of the user's own keyboard layout types, so that the keys drawn say the same.
class KeyLabels : public QObject {
    Q_OBJECT
    // By key code: [plain, with Shift]. Empty without a layout to read.
    Q_PROPERTY(QVariantMap all READ all NOTIFY changed)

public:
    explicit KeyLabels(QObject *parent = nullptr);
    ~KeyLabels() override;

    QVariantMap all() const { return m_all; }
    // Asks the compositor for its keymap. Does nothing outside Wayland.
    Q_INVOKABLE void listen();
    void load(xkb_keymap *keymap);

signals:
    void changed();

private:
    QVariantMap m_all;
    wl_keyboard *m_keyboard = nullptr;
};
