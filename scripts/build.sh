#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
profile=${1:-dratek}
case "$profile" in
  dratek) otg=OFF; large=ON; flash=16MB ;;
  devkit) otg=OFF; large=OFF; flash=8MB ;;
  otg) otg=ON; large=OFF; flash=8MB ;;
  *) echo "Use dratek, devkit or otg"; exit 2 ;;
esac
out="build-$profile"
idf.py -B "$out" -DIDF_TARGET=esp32s3 -DSDKCONFIG="$PWD/$out/sdkconfig" \
    -DOK5TVR_OTG_BOARD="$otg" -DOK5TVR_N16R8="$large" build
grep -q "^CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE=y" "$out/sdkconfig"
grep -q -- "--flash_size $flash" "$out/flash_args"
if [ "$profile" = dratek ]; then grep -q "^CONFIG_SPIRAM_MODE_OCT=y" "$out/sdkconfig"; grep -q "^CONFIG_SPIRAM_IGNORE_NOTFOUND=y" "$out/sdkconfig"; fi
mkdir -p bin
(cd "$out" && python -m esptool --chip esp32s3 merge_bin -o "../bin/$profile.bin" @flash_args)
cp "$out/OK5TVR_USB_Test.bin" "bin/$profile-ota.bin"
sha256sum "bin/$profile.bin" "bin/$profile-ota.bin" > "bin/$profile.sha256"
