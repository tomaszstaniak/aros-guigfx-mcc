#!/bin/bash
# Make the installation archive of one ABI from build/<abi>:
#   scripts/package.sh v1|v11 [revision]    -> dist/<abi>/
# and, with "source", the source archive:  scripts/package.sh source [revision]
set -euo pipefail
. "$(dirname "$0")/env.sh"
R=$GG_ROOT
what=${1:?v1, v11 or source}
rev=${2:-2}
[[ "$rev" = 2 ]] || { echo "Use the matching installer revision" >&2; exit 1; }
export LC_ALL=C TZ=UTC
ver=$(sed -n 's/^#define GG_VERSION *\([0-9]*\).*/\1/p' "$R/src/guigfx_class.h").$(sed -n 's/^#define GG_REVISION *\([0-9]*\).*/\1/p' "$R/src/guigfx_class.h")
src="Guigfx-mcc-$ver-r$rev-source.zip"
mkdir -p "$R/dist/$what"
if [ "$what" = source ]; then
  out="$R/dist/source/$src"
  [[ ! -e "$out" ]] || { echo "Archive already exists" >&2; exit 1; }
  git -C "$R" archive --format=zip --prefix="Guigfx-mcc-$ver-r$rev/" -o "$out" HEAD
  ls -l "$out"; shasum -a 256 "$out"
  exit 0
fi
case "$what" in
  v1)  abilib=posixc.library; target="AROS x86_64 ABIv1 (mainline)"; tag=abiv1;;
  v11) abilib=crt.library; target="AROS x86_64 ABIv11"; tag=abiv11;;
  *) echo "v1, v11 or source" >&2; exit 2;;
esac
B=$R/build/$what
name="Guigfx-mcc-$ver-r$rev-aros-x86_64-$tag-pc"
P=$B/package/$name
rm -rf "$B/package"; mkdir -p "$P/Classes/Zune" "$P/Tools" "$P/Demo" "$P/Developer/include/mui"
cp "$B/Guigfx.mcc" "$P/Classes/Zune/"
cp "$B/ggtool" "$P/Tools/"
cp "$B/Guigfx-Demo" "$P/Demo/"
cp "$R/tests/data/quad.png" "$R/tests/data/alpha.png" "$P/Demo/"
cp "$R/include/mui/Guigfx_mcc.h" "$P/Developer/include/mui/"
cp "$R/LICENSE" "$P/"
mkdir -p "$P/Licences"; cp "$R/third_party/zunekit/LICENSE" "$P/Licences/zunekit-LICENSE"
for f in Install Uninstall ReadMe.in; do
  sed -e "s|@VERSION@|$ver|g" -e "s|@TARGET@|$target|g" -e "s|@ABILIB@|$abilib|g" \
      -e "s|@SOURCE@|$src|g" -e "s|@SOURCEURL@|https://github.com/tomaszstaniak/aros-guigfx-mcc|g" \
      "$R/packaging/$f" > "$P/${f%.in}"
done
(cd "$P" && find . -type f ! -name SHA256SUMS | sort | sed 's|^\./||' | xargs shasum -a 256 > SHA256SUMS)
out="$R/dist/$what/$name.zip"
python3 - "$P" "$out" <<'PY'
import pathlib, sys, zipfile
base = pathlib.Path(sys.argv[1])
with zipfile.ZipFile(sys.argv[2], 'x') as out:
    for path in sorted(base.rglob('*')):
        if path.is_file():
            entry = zipfile.ZipInfo(path.relative_to(base.parent).as_posix(), (2026,12,19,0,0,0))
            entry.create_system = 3
            entry.external_attr = (0o100755 if path.name in ('ggtool','Guigfx-Demo','Guigfx.mcc') else 0o100644) << 16
            out.writestr(entry, path.read_bytes(), compress_type=zipfile.ZIP_DEFLATED)
PY
ls -l "$out"; shasum -a 256 "$out"
