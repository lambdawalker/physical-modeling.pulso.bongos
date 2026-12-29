#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
v=$(cat VERSION)
[[ $v =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]
deps=${DEPS:-/tmp/stand}
mkdir -p dist
for suffix in Windows-x64.zip Linux-x64.tar.gz macOS-universal.zip; do
  cp "Downloads/Dueto-$suffix" "dist/Dueto-$v-$suffix"
done
uv run Source/vendor/pulso/common/tools/package_clap.py . --product Dueto --platform linux
uv run Source/vendor/pulso/common/tools/package_clap.py . --product Dueto --platform windows
makensis -V2 "-DVERSION=$v" "-DSDL_DLL=$(realpath "$deps/win/SDL2.dll")" packaging/windows.nsi

root=$(mktemp -d)
trap 'rm -rf "$root"' EXIT
chmod 755 "$root"
mkdir -p "$root"/{DEBIAN,usr/lib/dueto-bongos/vst3,usr/share/doc/dueto}
install -m755 packaging/debian/config "$root/DEBIAN/"
sh Source/vendor/pulso/common/tools/build/debian/hooks.sh "$root" Dueto dueto-bongos "$v"
install -m644 packaging/debian/templates "$root/DEBIAN/"
cat > "$root/DEBIAN/control" <<CONTROL
Package: dueto-bongos
Version: $v
Section: sound
Priority: optional
Architecture: amd64
Maintainer: Dueto contributors <100535891+lambdawalker@users.noreply.github.com>
Depends: debconf, libc6, libstdc++6, libgcc-s1, libasound2t64 | libasound2, libx11-6, libx11-xcb1, libxcb1, libxext6, libxrandr2, libcairo2
Description: Dueto physical modeling bongos instrument
 Standalone application and stereo and multi-output VST3 and CLAP plug-ins.
CONTROL
mkdir -p "$root/usr/bin"
install -Dm755 Source/standalone/out/Dueto "$root/usr/lib/dueto-bongos/Dueto"
install -Dm644 "$deps/linux/libSDL2-2.0.so" "$root/usr/lib/dueto-bongos/libSDL2-2.0.so.0"
ln -s ../lib/dueto-bongos/Dueto "$root/usr/bin/dueto"
install -Dm644 packaging/dueto.desktop "$root/usr/share/applications/dueto.desktop"
cp -r bin/{Dueto,DuetoMulti}-"$v".vst3 "$root/usr/lib/dueto-bongos/vst3/"
cp Source/standalone/PLAY.txt "$root/usr/share/doc/dueto/"
notices="$root/usr/share/doc/dueto/copyright"
cat Source/standalone/out/Dueto.app/Contents/Resources/Notices.txt > "$notices"
for license in Source/DPF/LICENSE Source/DPF/dgl/src/pugl-upstream/COPYING Source/vendor/{bx,bgfx,bimg}/LICENSE; do
  printf '\n%s\n' "$license" >> "$notices"
  cat "$license" >> "$notices"
done
mkdir -p "$root/usr/lib/clap"
cp bin/{Dueto,DuetoMulti}-"$v".clap "$root/usr/lib/clap/"
dpkg-deb --root-owner-group --build "$root" "dist/Dueto-${v}-Linux-amd64.deb"
uv run -m zipfile -c "dist/Dueto-$v-Linux-VST3.zip" bin/{Dueto,DuetoMulti}-"$v".vst3 "$notices" Source/standalone/PLAY.txt
