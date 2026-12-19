#!/bin/bash
# Build Guigfx.mcc, the demo and the guest tests for one ABI:
#   scripts/build.sh v1|v11      -> build/<abi>/
set -euo pipefail
. "$(dirname "$0")/env.sh"
abi=${1:?v1 or v11}
case "$abi" in
  v1)  CC=${GG_CC_V1:?set GG_CC_V1}; SDK=${GG_SDK_V1:?set GG_SDK_V1};;
  v11) CC=${GG_CC_V11:?set GG_CC_V11}; SDK=${GG_SDK_V11:?set GG_SDK_V11};;
  *) echo "v1 or v11" >&2; exit 2;;
esac
R=$GG_ROOT
B=$R/build/$abi
rm -rf "$B"; mkdir -p "$B/obj"
W="-Wall -Wextra -Wno-unused-parameter -Werror -Werror=implicit-function-declaration"
INC="-I$R/include -I$R/src -I$R/third_party/zunekit/src"
CF="--sysroot=$SDK -O2 -std=gnu99 -fno-common $W $INC"
# zunekit's portable code allocates with malloc(); a library has no C
# runtime, so it uses AllocVec() through gg_malloc().
ZF="-Dmalloc=gg_malloc -Dfree=gg_free -include $R/src/gg_alloc.h"
objs=
for f in src/guigfx_class.c src/guigfx_core.c src/libinit.c; do
  o=$B/obj/$(basename "${f%.c}").o; $CC $CF -c "$R/$f" -o "$o"; objs="$objs $o"
done
# memset() and friends of support.c must not be turned back into calls to
# themselves: GCC recognises their loops.
$CC $CF -fno-builtin -fno-tree-loop-distribute-patterns -c "$R/src/support.c" -o "$B/obj/support.o"
objs="$objs $B/obj/support.o"
for f in zk_picture.c zk_picture_bitmap.c zk_picture_core.c zk_resample_rect.c; do
  o=$B/obj/${f%.c}.o; $CC $CF $ZF -c "$R/third_party/zunekit/src/$f" -o "$o"; objs="$objs $o"
done
$CC --sysroot=$SDK -nostartfiles -nostdlib -o "$B/Guigfx.mcc" $objs -lamiga -lgcc
$CC $CF -o "$B/Guigfx-Demo" "$R/examples/guigfx-demo.c" -lmui
$CC $CF -o "$B/guigfxtest" "$R/tests/guest/guigfxtest.c" -lmui
# Bind the installer to the exact class for this ABI.
python3 - "$B/Guigfx.mcc" > "$B/obj/payload.h" <<'PY'
import pathlib, sys
data = pathlib.Path(sys.argv[1]).read_bytes()
print("static const unsigned char payload[] = {")
for n in range(0, len(data), 24):
    print(",".join(map(str, data[n:n+24])) + ",")
print("};")
PY
$CC $CF -I"$B/obj" -o "$B/ggtool" "$R/tools/ggtool.c"
ls -l "$B/Guigfx.mcc" "$B/Guigfx-Demo" "$B/guigfxtest" "$B/ggtool"
