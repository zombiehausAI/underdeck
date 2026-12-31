#!/usr/bin/env bash
# Installs, or removes, this Underdeck package for the current user. No sudo.
set -euo pipefail
root="$(cd "$(dirname "$(readlink -f "$0")")" && pwd)"
prefix="${UNDERDECK_PREFIX:-$HOME/.local}"
base="$prefix/lib/underdeck"
entry="$prefix/share/applications/underdeck.desktop"
autostart="${XDG_CONFIG_HOME:-$HOME/.config}/autostart/underdeck.desktop"

keep=10

# Oldest first.
installed_versions() {
  find "$base" -mindepth 1 -maxdepth 1 -type d -printf '%f\n' | grep -x '[0-9]*\.[0-9]*\.[0-9]*' | sort -V
}

install_package() {
  local version target
  version="$(<"$root/VERSION")"
  [[ "$version" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]] || { echo "This package has no version." >&2; return 1; }
  target="$base/$version"

  mkdir -p "$base" "$prefix/bin" "$(dirname "$entry")"
  rm -rf "$target.new"
  cp -a "$root" "$target.new"
  # Nothing changes unless the new copy can start.
  if ! QT_QPA_PLATFORM=offscreen "$target.new/bin/underdeck" --self-check; then
    rm -rf "$target.new"
    echo "This version does not start on this system. Nothing was changed." >&2
    return 1
  fi
  rm -rf "$target"
  mv "$target.new" "$target"
  ln -sfn "$version" "$base/current"
  ln -sfn "$base/current/bin/underdeck" "$prefix/bin/underdeck"
  printf '[Desktop Entry]\nType=Application\nName=Underdeck\nComment=Touch dashboard\nExec="%s"\nIcon=%s\nCategories=Utility;\n' \
    "$base/current/bin/underdeck" "$base/current/share/icons/hicolor/scalable/apps/underdeck.svg" >"$entry"

  # Keep the newest ten versions, and always the one just installed.
  local old
  for old in $(installed_versions | head -n -"$keep"); do
    [[ "$old" == "$version" ]] || rm -rf "${base:?}/$old"
  done
  "$target/bin/underdeck" --setup-touch || true
  echo "Underdeck $version is installed. It is in your application menu."
}

rollback() {
  local current earlier
  current="$(readlink "$base/current")"
  earlier="$(installed_versions | awk -v now="$current" '$0 == now { print last; exit } { last = $0 }')"
  [[ -n "$earlier" ]] || { echo "There is no earlier version to go back to." >&2; return 1; }
  ln -sfn "$earlier" "$base/current"
  echo "Back to version $earlier."
}

uninstall() {
  rm -rf "${base:?}"
  rm -f "$prefix/bin/underdeck" "$entry" "$autostart"
  if [[ "${1:-}" == --purge ]]; then
    rm -rf "${XDG_CONFIG_HOME:-$HOME/.config}/underdeck"
    echo "Removed Underdeck and its settings."
  else
    echo "Removed Underdeck. Your settings are kept."
  fi
}

case "${1:-install}" in
  install) install_package ;;
  rollback) rollback ;;
  uninstall) uninstall "${2:-}" ;;
  *) echo "Usage: ./underdeck.sh [install | rollback | uninstall [--purge]]" >&2; exit 2 ;;
esac
