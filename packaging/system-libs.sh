# Sourced by the packaging scripts. These come from the user's system: the C runtime, graphics
# drivers and desktop services. OpenSSL is bundled, because not every distribution still has
# version 3. The PulseAudio client is bundled whole: its parts only load with their own exact
# version.
# shellcheck disable=SC2034
system='^(ld-linux|lib(c|m|dl|rt|pthread|resolv|stdc\+\+|gcc_s|GL|GLX|GLdispatch|EGL|OpenGL|drm|gbm|vulkan|va|va-[a-z0-9]+|vdpau|pipewire-[0-9.]+|wayland-[a-z]+|fontconfig|freetype|harfbuzz|X11|X11-xcb|xcb|asound|dbus-1|systemd|udev|z|expat|glib-2\.0|gobject-2\.0|gio-2\.0|gmodule-2\.0))(\.so|-x86)'
