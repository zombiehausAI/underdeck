# Sourced by underdeck.sh: the few things from the system that the package cannot carry.

# The package manager here, or nothing.
package_manager() {
  local name
  for name in pacman dnf zypper apt-get; do
    if command -v "$name" >/dev/null; then echo "$name"; return; fi
  done
}

# The packages to add for what is not there, one to a line.
missing_packages() {
  local manager="$1"
  command -v python3 >/dev/null || { [[ "$manager" == pacman ]] && echo python || echo python3; }
  command -v xdg-open >/dev/null || echo xdg-utils
  if ! command -v pw-play >/dev/null && ! command -v paplay >/dev/null; then
    case "$manager" in
      pacman) echo libpulse ;;
      *) echo pulseaudio-utils ;;
    esac
  fi
  if [[ "$manager" == pacman ]] && ! command -v checkupdates >/dev/null; then echo pacman-contrib; fi
}

# Asks first; the password box is the system's own. Only used when installing by clicking.
offer_packages() {
  local manager packages question
  manager="$(package_manager)"
  [[ -n "$manager" ]] || return 0
  mapfile -t packages < <(missing_packages "$manager")
  [[ ${#packages[@]} -gt 0 ]] || return 0
  question="Some parts of Underdeck need these from your system: ${packages[*]}. Install them now? You will be asked for your password."
  if command -v kdialog >/dev/null; then kdialog --yesno "$question" 2>/dev/null || return 0
  elif command -v zenity >/dev/null; then zenity --question --text="$question" 2>/dev/null || return 0
  else return 0
  fi
  case "$manager" in
    pacman) pkexec pacman -S --needed --noconfirm "${packages[@]}" ;;
    dnf) pkexec dnf install -y "${packages[@]}" ;;
    zypper) pkexec zypper --non-interactive install "${packages[@]}" ;;
    apt-get) pkexec apt-get install -y "${packages[@]}" ;;
  esac || true
}
