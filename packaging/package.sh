#!/usr/bin/env bash
# Builds dist/underdeck-<version>-x86_64.tar.gz, carrying its own Qt. Run it on the oldest
# system the package must work on (CI uses Debian 13). Needs cmake, patchelf and Qt.
# Usage: packaging/package.sh
set -euo pipefail
root="$(cd "$(dirname "$(readlink -f "$0")")/.." && pwd)"
build="$root/build-package"
out="$root/dist"
stage="$out/underdeck"
version="$(sed -n 's/^project(underdeck VERSION \([0-9.]*\).*/\1/p' "$root/CMakeLists.txt")"
qtpaths="$(command -v qtpaths6 || command -v /usr/lib/qt6/bin/qtpaths6 || command -v qtpaths)"
plugins="$("$qtpaths" --plugin-dir)"
qml="$("$qtpaths" --query QT_INSTALL_QML)"

cmake -S "$root" -B "$build" -DCMAKE_BUILD_TYPE=Release -DUNDERDECK_PACKAGE=ON >/dev/null
cmake --build "$build" --parallel
rm -rf "$out"
mkdir -p "$stage"/{bin,lib,plugins,qml/QtQuick,qml/Qt/labs,share/underdeck/python,licences}
cp "$build/underdeck" "$stage/bin/"
cp "$root/python/underdeck.py" "$stage/share/underdeck/python/"
mkdir -p "$stage/share/icons/hicolor/scalable/apps"
cp "$root/icons/underdeck.svg" "$stage/share/icons/hicolor/scalable/apps/"
cp "$root/packaging/underdeck.sh" "$root/packaging/extras.sh" "$root/packaging/Install Underdeck.desktop" "$root/LICENSE" "$stage/"
cp -r "$root/examples" "$root/docs/plugins.md" "$stage/"
echo "$version" >"$stage/VERSION"
printf '[Paths]\nPrefix = ..\nPlugins = plugins\nQmlImports = qml\n' >"$stage/bin/qt.conf"

for kind in platforms wayland-shell-integration wayland-graphics-integration-client \
  wayland-decoration-client imageformats iconengines tls; do
  [[ -d "$plugins/$kind" ]] && cp -rL "$plugins/$kind" "$stage/plugins/"
done
# Without this one the dashboard is an ordinary window that no screen can be chosen for.
if [[ ! -f "$stage/plugins/wayland-shell-integration/liblayer-shell.so" ]]; then
  echo "LayerShellQt's Wayland plugin is not installed (Debian: layer-shell-qt)." >&2
  exit 1
fi
# Only the Wayland and offscreen platforms are used.
find "$stage/plugins/platforms" -type f ! -name 'libqwayland*' ! -name 'libqoffscreen*' -delete
# KDE's image formats pull in large codec libraries; keep Qt's own.
find "$stage/plugins/imageformats" -name 'kimg_*' -delete
for module in QtQml QtCore; do
  [[ -d "$qml/$module" ]] && cp -rL "$qml/$module" "$stage/qml/"
done
cp -rL "$qml"/QtQuick/{Controls,Effects,Layouts,Shapes,Templates,Window} "$stage/qml/QtQuick/"
cp -L "$qml"/QtQuick/{qmldir,*.so,*.qmltypes} "$stage/qml/QtQuick/" 2>/dev/null || true
cp -rL "$qml/Qt/labs/folderlistmodel" "$stage/qml/Qt/labs/"
# Video backgrounds. The FFmpeg libraries this brings in are usually built under the GPL, so
# the package as a whole is passed on under the GPL's terms; see licences/README.
cp -rL "$qml/QtMultimedia" "$stage/qml/"
mkdir -p "$stage/plugins/multimedia"
cp -L "$plugins"/multimedia/*ffmpeg* "$stage/plugins/multimedia/"

# These come from the user's system: the C runtime, graphics drivers and desktop services.
# OpenSSL is bundled, because not every distribution still has version 3.
# The PulseAudio client is bundled whole: its parts only load with their own exact version.
system='^(ld-linux|lib(c|m|dl|rt|pthread|resolv|stdc\+\+|gcc_s|GL|GLX|GLdispatch|EGL|OpenGL|drm|gbm|vulkan|va|va-[a-z0-9]+|vdpau|pipewire-[0-9.]+|wayland-[a-z]+|fontconfig|freetype|harfbuzz|X11|X11-xcb|xcb|asound|dbus-1|systemd|udev|z|expat|glib-2\.0|gobject-2\.0|gio-2\.0|gmodule-2\.0))(\.so|-x86)'
# Copy every other library the program and its plugins need, until nothing new turns up.
while true; do
  added=0
  while read -r library; do
    name="$(basename "$library")"
    [[ "$name" =~ $system || -e "$stage/lib/$name" ]] && continue
    cp -L "$library" "$stage/lib/$name"
    added=1
  done < <(find "$stage/bin/underdeck" "$stage/lib" "$stage/plugins" "$stage/qml" -type f \
    \( -name '*.so*' -o -name underdeck \) -exec ldd {} + | awk '$2 == "=>" && $3 ~ /^\// { print $3 }' | sort -u)
  ((added)) || break
done

# Each file finds the bundled libraries by itself, so that programs Underdeck starts
# (plugins, the browser) are not affected, as LD_LIBRARY_PATH would affect them.
while read -r file; do
  depth="$(realpath --relative-to="$(dirname "$file")" "$stage/lib")"
  patchelf --force-rpath --set-rpath "\$ORIGIN/$depth" "$file"
done < <(find "$stage/bin/underdeck" "$stage/lib" "$stage/plugins" "$stage/qml" -type f \( -name '*.so*' -o -name underdeck \))

# Qt and the other libraries keep their own licences, which travel with them.
printf '%s\n' "Underdeck itself is MIT licensed (../LICENSE): https://github.com/zombiehausAI/underdeck" \
  "This package also carries libraries under their own licences, some of them the GPL, so the" \
  "package as a whole may be passed on under the GPL, version 3. SOURCES lists the exact" \
  "versions; their source code is at https://snapshot.debian.org/" >"$stage/licences/README"
if command -v dpkg >/dev/null; then
  for library in "$stage"/lib/*; do
    owner="$(dpkg -S "*/$(basename "$library")" 2>/dev/null | head -1 | cut -d: -f1 || true)"
    [[ -n "$owner" && -f "/usr/share/doc/$owner/copyright" ]] &&
      cp "/usr/share/doc/$owner/copyright" "$stage/licences/$owner"
    [[ -n "$owner" ]] && dpkg-query -W -f='${source:Package} ${source:Version}\n' "$owner" >>"$stage/licences/SOURCES"
  done
  sort -u -o "$stage/licences/SOURCES" "$stage/licences/SOURCES"
  cp /usr/share/common-licenses/{LGPL-3,GPL-3} "$stage/licences/" 2>/dev/null || true
fi

tar -C "$out" -czf "$out/underdeck-$version-x86_64.tar.gz" underdeck
(cd "$out" && sha256sum "underdeck-$version-x86_64.tar.gz" >SHA256SUMS)
du -sh "$stage" "$out/underdeck-$version-x86_64.tar.gz"
