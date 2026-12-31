#!/usr/bin/env bash
# Checks which packages the installer would ask for.
set -euo pipefail
source "$1/packaging/extras.sh"
fake="$(mktemp -d)"
trap 'rm -rf "$fake"' EXIT
give() { local name; for name; do printf '#!/bin/sh\n' >"$fake/$name"; /bin/chmod +x "$fake/$name"; done; }

expect() {
  local got
  got="$(PATH="$fake" missing_packages "$1" | /usr/bin/tr '\n' ' ')"
  [[ "$got" == "$2" ]] || { echo "$1: expected '$2', got '$got'" >&2; exit 1; }
}
expect pacman "python xdg-utils libpulse pacman-contrib "
expect dnf "python3 xdg-utils pulseaudio-utils "
give python3 xdg-open pw-play
expect pacman "pacman-contrib "
expect apt-get ""
