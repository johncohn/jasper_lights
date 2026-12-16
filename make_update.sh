#!/usr/bin/env bash
# Builds a self-contained Windows updater: dist/Jasper_Lights_Update_v<version>.zip
# (or Gizzo_Lights_Update_v<version>.zip for Gizzo's five-diagonal light)
# holding Espressif's standalone esptool.exe, the firmware, and a batch file to
# double-click. Nothing needs installing on the Windows laptop. It writes only the
# bootloader, partition table and program, so saved settings and the tuned LED map
# (in the NVS area at 0x9000) are kept.
#
# Usage: ./make_update.sh          (Jasper's light)
#        ./make_update.sh gizzo    (Gizzo's light)
set -euo pipefail
cd "$(dirname "$0")"
HERE="$PWD"

FQBN=m5stack:esp32:m5stack_stickc_plus2
FLAGS="-DFASTLED_RMT_STATIC_ALLOCATION=1 -DFASTLED_RMT_MEM_BLOCKS=8"  # As in upload.sh
LIGHT="Jasper Lights"
GUIDE=Jasper_Light_USER_GUIDE.pdf
if [[ "${1:-}" == "gizzo" ]]; then
  FLAGS="$FLAGS -DGIZZO"
  LIGHT="Gizzo Lights"
  GUIDE=Gizzo_Lights_Setup_and_Use.pdf
elif [[ -n "${1:-}" ]]; then
  echo "Usage: ./make_update.sh [gizzo]"; exit 1
fi
ESPTOOL_VERSION=v4.8.1
VERSION=$(sed -n 's/^#define VERSION "\(.*\)"/\1/p' jasper_lights.ino)
[[ -n "$VERSION" ]] || VERSION=$(sed -n 's|^/// @version *||p' jasper_lights.ino)
NAME="${LIGHT// /_}_Update_v$VERSION"

mkdir -p dist
WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT

# Espressif's standalone Windows esptool, downloaded once into dist/
TOOLZIP="dist/esptool-$ESPTOOL_VERSION-win64.zip"
if [[ ! -f "$TOOLZIP" ]]; then
  echo "Downloading esptool $ESPTOOL_VERSION for Windows"
  curl -sSL -o "$TOOLZIP" \
    "https://github.com/espressif/esptool/releases/download/$ESPTOOL_VERSION/esptool-$ESPTOOL_VERSION-win64.zip"
fi
mkdir "$WORK/tool"
unzip -q "$TOOLZIP" -d "$WORK/tool"

echo "Building $LIGHT v$VERSION"
(cd .. && arduino-cli compile --fqbn "$FQBN" \
  --build-property "compiler.cpp.extra_flags=$FLAGS" \
  --build-property "compiler.c.extra_flags=$FLAGS" \
  --output-dir "$WORK/build" jasper_lights | tail -2)
BOOT_APP0=$(ls ~/Library/Arduino15/packages/m5stack/hardware/esp32/*/tools/partitions/boot_app0.bin | tail -1)

PKG="$WORK/$NAME"
mkdir -p "$PKG/files"
cp "$WORK/tool/esptool-win64/esptool.exe" "$WORK/tool/esptool-win64/LICENSE" "$PKG/files/"
cp "$WORK/build/jasper_lights.ino.bootloader.bin" "$PKG/files/bootloader.bin"
cp "$WORK/build/jasper_lights.ino.partitions.bin" "$PKG/files/partitions.bin"
cp "$BOOT_APP0" "$PKG/files/boot_app0.bin"
cp "$WORK/build/jasper_lights.ino.bin" "$PKG/files/firmware.bin"

# Windows wants CRLF line endings in batch files
SUBST="s/@VERSION@/$VERSION/g; s/@LIGHT@/$LIGHT/g"
sed "$SUBST" updater/update.bat | sed 's/$/\r/' > "$PKG/Update $LIGHT.bat"
sed "$SUBST" updater/README.txt | sed 's/$/\r/' > "$PKG/README.txt"
cp "$GUIDE" "$PKG/"

rm -f "dist/$NAME.zip"
(cd "$WORK" && zip -qr "$HERE/dist/$NAME.zip" "$NAME")
echo "Made dist/$NAME.zip"
