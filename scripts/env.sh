# Sourced by the build scripts. local.env (not tracked) may set:
#   GG_CC_V1, GG_SDK_V1    x86_64-aros-gcc and SDK (with include/ and lib/) for ABIv1
#   GG_CC_V11, GG_SDK_V11  the same for ABIv11
# Values already in the environment win. Relative paths are taken from the
# repository root.
GG_ROOT=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
if [ -f "$GG_ROOT/local.env" ]; then
  while IFS='=' read -r k v; do
    case "$k" in ''|\#*) continue;; esac
    v=${v%\"}; v=${v#\"}
    [ -z "${!k:-}" ] && export "$k=$v"
  done < "$GG_ROOT/local.env"
fi
