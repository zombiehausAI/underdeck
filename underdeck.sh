#!/usr/bin/env bash
# One script to manage Underdeck.
set -euo pipefail
root="$(cd "$(dirname "$(readlink -f "$0")")" && pwd)"
prefix="${UNDERDECK_PREFIX:-$HOME/.local}"
entry="$prefix/share/applications/underdeck.desktop"
autostart="${XDG_CONFIG_HOME:-$HOME/.config}/autostart/underdeck.desktop"

usage() {
  cat <<'TEXT'
Usage: ./underdeck.sh <command>

  build       compile the app
  run         build, then run it on the Edge (Ctrl+C or its Quit button stops it)
  test        build, then run the tests
  touch       KDE: assign the Edge's touchscreen to the Edge (touch undo reverses it)
  install     build and install for this user (no sudo), with a menu entry
  update      pull the latest source, then install it
  uninstall   remove what install added (uninstall --purge also removes settings)
  mockups     open the design mock-ups in a browser
  check       show whether the tools needed to build are installed
  help        show this text
TEXT
}

build() {
  cmake -S "$root" -B "$root/build" -DCMAKE_BUILD_TYPE=Release >/dev/null
  cmake --build "$root/build" --parallel "$(nproc)"
}

# KWin does not know the Edge's touchscreen belongs to the Edge until told.
touch_screen() {
  build
  if [[ "${1:-}" == undo ]]; then
    QT_FORCE_STDERR_LOGGING=1 "$root/build/underdeck" --reset-touch
  else
    QT_FORCE_STDERR_LOGGING=1 "$root/build/underdeck" --setup-touch
  fi
}

install_app() {
  build
  cmake --install "$root/build" --prefix "$prefix" >/dev/null
  mkdir -p "$(dirname "$entry")"
  printf '[Desktop Entry]\nType=Application\nName=Underdeck\nComment=Touch dashboard\nExec="%s"\nIcon=%s\nCategories=Utility;\n' \
    "$prefix/bin/underdeck" "$prefix/share/icons/hicolor/scalable/apps/underdeck.svg" >"$entry"
  echo "Installed to $prefix. Underdeck is in your application menu."
  # Does nothing without an Edge. A failure here does not undo the install.
  QT_FORCE_STDERR_LOGGING=1 "$prefix/bin/underdeck" --setup-touch || true
}

update() {
  git -C "$root" rev-parse --abbrev-ref '@{upstream}' >/dev/null 2>&1 ||
    { echo "There is nowhere to update from yet." >&2; return 1; }
  git -C "$root" pull --ff-only
  install_app
}

uninstall() {
  rm -f "$prefix/bin/underdeck" "$entry" "$autostart" \
    "$prefix/share/icons/hicolor/scalable/apps/underdeck.svg"
  if [[ "${1:-}" == --purge ]]; then
    rm -rf "${XDG_CONFIG_HOME:-$HOME/.config}/underdeck"
    echo "Removed Underdeck and its settings."
  else
    echo "Removed Underdeck. Your settings are kept."
  fi
}

mockups() {
  local page="file://$root/docs/mockups/index.html" browser
  echo "Move the window to the Edge (Meta+Shift+arrow keys), then press F11."
  echo "Tap the clock, or press 1, 2 or 3, to change style."
  for browser in brave chromium google-chrome-stable; do
    if command -v "$browser" >/dev/null; then
      "$browser" --app="$page" >/dev/null 2>&1 &
      return
    fi
  done
  xdg-open "$page"
}

check() {
  local missing=0 tool module
  for tool in cmake g++ qmake6; do
    if command -v "$tool" >/dev/null; then echo "found    $tool"
    else echo "MISSING  $tool"; missing=1; fi
  done
  for module in libpulse libpulse-mainloop-glib xkbcommon wayland-client; do
    if pkg-config --exists "$module"; then echo "found    $module"
    else echo "MISSING  $module"; missing=1; fi
  done
  if [[ -e /usr/include/sensors/sensors.h ]]; then echo "found    lm_sensors"
  else echo "MISSING  lm_sensors"; missing=1; fi
  for module in Qt6 LayerShellQt; do
    if compgen -G "/usr/lib*/cmake/$module" >/dev/null || compgen -G "/usr/lib/*/cmake/$module" >/dev/null; then
      echo "found    $module"
    else echo "MISSING  $module"; missing=1; fi
  done
  return "$missing"
}

case "${1:-help}" in
  mockups) mockups ;;
  check) check ;;
  build) build ;;
  run) build && exec "$root/build/underdeck" "${@:2}" ;;
  test) build && ctest --test-dir "$root/build" --output-on-failure ;;
  touch) touch_screen "${2:-}" ;;
  help|-h|--help) usage ;;
  install) install_app ;;
  update) update ;;
  uninstall) uninstall "${2:-}" ;;
  *) usage >&2; exit 2 ;;
esac
