#!/usr/bin/env bash
# Builds the video player's download, dist/webengine-qt<version>-x86_64.tar.gz: Qt WebEngine and
# what it needs beyond the package. Run it after package.sh, on the same system.
# The QT_* variables point it at another copy of Qt.
# Usage: packaging/webengine.sh [package-folder]
set -euo pipefail
root="$(cd "$(dirname "$(readlink -f "$0")")/.." && pwd)"
out="$root/dist"
package="$(readlink -f "${1:-$out/underdeck}")"
stage="$out/web-engine"
qtpaths="$(command -v qtpaths6 || command -v /usr/lib/qt6/bin/qtpaths6 || command -v qtpaths)"
query() { "$qtpaths" --query "$1"; }
version="${QT_VERSION_USED:-$(query QT_VERSION)}"
libs="${QT_LIBS:-$(query QT_INSTALL_LIBS)}"
libexec="${QT_LIBEXEC:-$(query QT_INSTALL_LIBEXECS)}"
qml="${QT_QML:-$(query QT_INSTALL_QML)}"
resources="${QT_RESOURCES:-$(query QT_INSTALL_DATA)/resources}"
locales="${QT_LOCALES:-$(query QT_INSTALL_TRANSLATIONS)/qtwebengine_locales}"
# shellcheck source=packaging/system-libs.sh
source "$root/packaging/system-libs.sh"

rm -rf "$stage"
mkdir -p "$stage"/{lib,libexec,qml,resources,licences} "$out"
echo "$version" >"$stage/QT"
cp -rL "$qml/QtWebEngine" "$qml/QtWebChannel" "$stage/qml/"
cp -L "$libs/libQt6WebEngineQuick.so.6" "$stage/lib/"
cp -L "$libexec/QtWebEngineProcess" "$stage/libexec/"
cp -L "$resources"/qtwebengine* "$stage/resources/"
# Data the engine cannot start without, where this build of Qt keeps them as files.
for data in icudtl.dat v8_context_snapshot.bin; do
  [[ ! -f "$resources/$data" ]] || cp -L "$resources/$data" "$stage/resources/"
done
cp -rL "$locales" "$stage/locales"
# Certificates and encryption: these are loaded by name, so ldd does not show them.
for module in libsoftokn3.so libfreebl3.so libfreeblpriv3.so libnssckbi.so; do
  found="$(find "$libs" "$libs/nss" -maxdepth 1 -name "$module" -print -quit 2>/dev/null || true)"
  [[ -z "$found" ]] || cp -L "$found" "$stage/lib/"
done

# What Underdeck itself links against is loaded before the engine is, and is not carried twice.
loaded="$(ldd "$package/bin/underdeck" | awk '{ print $1 }')"
while true; do
  added=0
  while read -r library; do
    name="$(basename "$library")"
    [[ "$name" =~ $system || -e "$stage/lib/$name" ]] && continue
    grep -qxF "$name" <<<"$loaded" && continue
    cp -L "$library" "$stage/lib/$name"
    added=1
  done < <(LD_LIBRARY_PATH="$libs:$package/lib" find "$stage/libexec" "$stage/lib" "$stage/qml" -type f \
    \( -name '*.so*' -o -name QtWebEngineProcess \) -exec ldd {} + | awk '$2 == "=>" && $3 ~ /^\// { print $3 }' | sort -u)
  ((added)) || break
done

while read -r file; do
  depth="$(realpath --relative-to="$(dirname "$file")" "$stage/lib")"
  patchelf --force-rpath --set-rpath "\$ORIGIN/$depth" "$file"
done < <(find "$stage/lib" "$stage/qml" -type f -name '*.so*')

# The helper also needs the Qt that Underdeck carries, which is not at a fixed place from here.
cat >"$stage/libexec/run.sh" <<'RUN'
#!/bin/sh
here="$(dirname "$(readlink -f "$0")")"
LD_LIBRARY_PATH="$here/../lib${UNDERDECK_LIB:+:$UNDERDECK_LIB}" exec "$here/QtWebEngineProcess" "$@"
RUN
chmod +x "$stage/libexec/run.sh" "$stage/libexec/QtWebEngineProcess"

if command -v dpkg >/dev/null; then
  while read -r library; do
    owner="$(dpkg -S "*/$library" 2>/dev/null | head -1 | cut -d: -f1 || true)"
    [[ -n "$owner" && -f "/usr/share/doc/$owner/copyright" ]] &&
      cp -L "/usr/share/doc/$owner/copyright" "$stage/licences/$owner"
  done < <(find "$stage/lib" -type f -printf '%f\n')
fi
echo "Libraries under their own licences; source code at https://snapshot.debian.org/" >"$stage/licences/README"

name="webengine-qt$version-x86_64.tar.gz"
tar -czf "$out/$name" --owner=0 --group=0 -C "$out" web-engine
rm -rf "$stage"
(cd "$out" && sha256sum "$name" >>SHA256SUMS)
echo "Built $out/$name ($(du -h "$out/$name" | cut -f1))"
