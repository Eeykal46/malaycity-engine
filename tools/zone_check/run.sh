#!/bin/bash
# Bash, tools/zone_check/run.sh, Linux x86_64 (clang 14+). Bina + jalankan zone_check.cpp dengan jambatan zon geng sebenar
# (gang_zone_gta.cpp, AddressSanitizer) dan header source GTA (submodule game/gtasa-android-matching).
#
#   tools/zone_check/run.sh <folder build> [gambar.ppm]
set -e
cd "$(dirname "$0")/../.."
OUT=$1
[ -n "$OUT" ] || { echo "usage: run.sh <build folder> [picture.ppm]"; exit 2; }
mkdir -p "$OUT"
G=game/gtasa-android-matching
GTA="-std=gnu++14 -O2 -g -funsigned-char -fno-strict-aliasing -fno-rtti -fno-exceptions -w -fsanitize=address
  -include platform/shared/include/mc_game_compat.h -DPNG_ARM_NEON_OPT=0 -DGLES_SILENCE_DEPRECATION -Iplatform/ios/include -Iplatform/shared/ndk
  -I$G/src -I$G/src/OSWrapper -I$G/src/OSWrapper/OS_AND/BUILD/jnilibs -I$G/thirdparty/nvidia-tegra -I$G/thirdparty
  -I$G/thirdparty/jpeg-6b -I$G/thirdparty/zlib-1.1.3 -I$G/thirdparty/libpng-1.6.34
  -I$G/thirdparty/mpg123-1.13.3/Mobile -Isource/samp/include -Isource/doors -Iplatform/shared/include"
CORE="-std=gnu++14 -O2 -g -funsigned-char -w -fsanitize=address -Isource/samp/include -Isource/samp/core -Isource/samp/vendor/raknet
  -Isource/samp/vendor/compat"
clang++ $GTA -c tools/zone_check/zone_check.cpp -o "$OUT/zone_check.o"
clang++ $GTA -c source/samp/game_mobile/gang_zone_gta.cpp -o "$OUT/gang_zone_gta.o"
for f in source/samp/core/gang_zones.cpp source/samp/vendor/raknet/BitStream.cpp source/samp/vendor/raknet/SAMP/SAMPRPC.cpp; do
  clang++ $CORE -c $f -o "$OUT/$(basename $f .cpp).o"
done
clang++ -fsanitize=address -o "$OUT/zone_check" "$OUT"/*.o -lpthread
"$OUT/zone_check" ${2:+"$2"}
