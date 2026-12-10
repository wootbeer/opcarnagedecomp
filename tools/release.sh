#!/bin/sh
# Make the Windows and Linux release archives in release/.
# usage: tools/release.sh VERSION [SDL2 source folder]
#
# Windows is cross built with MinGW-w64. Linux is built with the system GCC,
# so run this on an older distro (Ubuntu 20.04) for builds that run everywhere,
# the Steam Deck included. SDL2 and the C++ runtime are linked into the program.
set -e
ver=${1:?usage: tools/release.sh VERSION [SDL2 source folder]}
root=$(cd "$(dirname "$0")/.." && pwd)
sdl=""
[ -n "$2" ] && sdl="-DFETCHCONTENT_SOURCE_DIR_SDL2=$(cd "$2" && pwd)"
out=$root/release
rm -rf "$out" && mkdir -p "$out"

cmake -S "$root" -B "$out/build-linux" -DCMAKE_BUILD_TYPE=Release -DCMAKE_DISABLE_FIND_PACKAGE_SDL2=ON $sdl
cmake --build "$out/build-linux" -j
cmake -S "$root" -B "$out/build-win" -DCMAKE_BUILD_TYPE=Release -DCMAKE_DISABLE_FIND_PACKAGE_SDL2=ON $sdl \
	-DCMAKE_TOOLCHAIN_FILE="$root/tools/mingw.cmake"
cmake --build "$out/build-win" -j

name=opcarnage-$ver
mkdir -p "$out/$name-linux-x64" "$out/$name-windows-x64"
strip -o "$out/$name-linux-x64/carnage" "$out/build-linux/carnage"
x86_64-w64-mingw32-strip -o "$out/$name-windows-x64/carnage.exe" "$out/build-win/carnage.exe"
cp "$root/tools/release-readme.txt" "$out/$name-linux-x64/README.txt"
sed 's/$/\r/' "$root/tools/release-readme.txt" > "$out/$name-windows-x64/README.txt"
cp -r "$root/licenses" "$out/$name-linux-x64/"
cp -r "$root/licenses" "$out/$name-windows-x64/"
cd "$out"
tar -czf "$name-linux-x64.tar.gz" "$name-linux-x64"
rm -f "$name-windows-x64.zip" && zip -qr "$name-windows-x64.zip" "$name-windows-x64"
ls -l "$name-linux-x64.tar.gz" "$name-windows-x64.zip"
