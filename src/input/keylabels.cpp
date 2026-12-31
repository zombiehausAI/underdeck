#include "input/keylabels.h"

#include <QGuiApplication>
#include <sys/mman.h>
#include <unistd.h>
#include <wayland-client.h>
#include <xkbcommon/xkbcommon.h>

namespace {
constexpr int kLastKey = 127;

void keymap(void *data, wl_keyboard *, uint32_t format, int32_t fd, uint32_t size) {
    void *text = format == WL_KEYBOARD_KEYMAP_FORMAT_XKB_V1
        ? mmap(nullptr, size, PROT_READ, MAP_PRIVATE, fd, 0) : MAP_FAILED;
    if (text != MAP_FAILED) {
        xkb_context *context = xkb_context_new(XKB_CONTEXT_NO_FLAGS);
        xkb_keymap *map = xkb_keymap_new_from_buffer(context, static_cast<const char *>(text),
            strnlen(static_cast<const char *>(text), size), XKB_KEYMAP_FORMAT_TEXT_V1, XKB_KEYMAP_COMPILE_NO_FLAGS);
        if (map) {
            static_cast<KeyLabels *>(data)->load(map);
            xkb_keymap_unref(map);
        }
        xkb_context_unref(context);
        munmap(text, size);
    }
    close(fd);
}

// The rest of what a keyboard reports only comes with focus, which the dashboard never takes.
const wl_keyboard_listener kListener = {
    keymap,
    [](void *, wl_keyboard *, uint32_t, wl_surface *, wl_array *) {},
    [](void *, wl_keyboard *, uint32_t, wl_surface *) {},
    [](void *, wl_keyboard *, uint32_t, uint32_t, uint32_t, uint32_t) {},
    [](void *, wl_keyboard *, uint32_t, uint32_t, uint32_t, uint32_t, uint32_t) {},
    [](void *, wl_keyboard *, int32_t, int32_t) {},
};
}

KeyLabels::KeyLabels(QObject *parent) : QObject(parent) {}

KeyLabels::~KeyLabels() {
    if (m_keyboard) {
        wl_keyboard_destroy(m_keyboard);
    }
}

void KeyLabels::listen() {
    auto *wayland = qGuiApp->nativeInterface<QNativeInterface::QWaylandApplication>();
    if (m_keyboard || !wayland || !wayland->seat()) {
        return;
    }
    m_keyboard = wl_seat_get_keyboard(wayland->seat());
    wl_keyboard_add_listener(m_keyboard, &kListener, this);
}

void KeyLabels::load(xkb_keymap *map) {
    QVariantMap all;
    for (int code = 1; code <= kLastKey; ++code) {
        QStringList both;
        for (int level = 0; level < 2; ++level) {
            const xkb_keysym_t *syms = nullptr;
            // XKB counts keys from 8 above the kernel.
            const int found = xkb_keymap_key_get_syms_by_level(map, code + 8, 0, level, &syms);
            const char32_t letter = found == 1 ? xkb_keysym_to_utf32(syms[0]) : 0;
            both << (letter > 32 && letter != 127 ? QString::fromUcs4(&letter, 1) : QString());
        }
        if (!both.at(0).isEmpty()) {
            all.insert(QString::number(code), both);
        }
    }
    if (all != m_all) {
        m_all = all;
        emit changed();
    }
}
