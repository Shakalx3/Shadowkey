#!/usr/bin/env bash
set -euo pipefail

: "${S60_SDK_INCLUDE_ROOT:?S60_SDK_INCLUDE_ROOT is required}"
: "${MODERN_ROOT:?MODERN_ROOT is required}"
: "${GLES_PROXY:?GLES_PROXY is required}"

WORK="${RUNNER_TEMP:-/tmp}/step182-gcce"
OUT="${GITHUB_WORKSPACE:-$PWD}/stage"
SDK_ROOT="$(dirname "$(dirname "$S60_SDK_INCLUDE_ROOT")")"
LIB="$SDK_ROOT/Epoc32/release/armv5/lib"
TOOLCHAIN_ROOT="$WORK/gcce"
ELF2E32_SRC="$WORK/elf2e32-src"
ELF2E32_BUILD="$WORK/elf2e32-build"
mkdir -p "$WORK" "$OUT" "$TOOLCHAIN_ROOT"

test -f "$S60_SDK_INCLUDE_ROOT/apparc.h"
test -f "$S60_SDK_INCLUDE_ROOT/eikstart.h"
test -f "$S60_SDK_INCLUDE_ROOT/gcce/gcce.h"
test -f "$LIB/euser.dso"
test -f "$LIB/apparc.dso"
test -f "$LIB/eikcore.dso"
test -f "$LIB/cone.dso"
test -f "$LIB/ws32.dso"
test -f "$LIB/gdi.dso"
test -s "$GLES_PROXY"

echo "Downloading original CodeSourcery GCCE 2005Q1C"
TOOLCHAIN_ARCHIVE="$WORK/gcce-2005q1c.tar.bz2"
TOOLCHAIN_URL="https://www.martin.st/symbian/gnu-csl-arm-2005Q1C-arm-none-symbianelf-i686-pc-linux-gnu.tar.bz2"
curl -fL --retry 5 --retry-all-errors "$TOOLCHAIN_URL" -o "$TOOLCHAIN_ARCHIVE"
test "$(stat -c '%s' "$TOOLCHAIN_ARCHIVE")" = "10896869"
test "$(md5sum "$TOOLCHAIN_ARCHIVE" | awk '{print $1}')" = "622e4db70cfae6a9eec26892a9932633"
tar -xjf "$TOOLCHAIN_ARCHIVE" -C "$TOOLCHAIN_ROOT"

CXX=$(find "$TOOLCHAIN_ROOT" -type f -name arm-none-symbianelf-g++ | head -n1)
LD=$(find "$TOOLCHAIN_ROOT" -type f -name arm-none-symbianelf-ld | head -n1)
READELF=$(find "$TOOLCHAIN_ROOT" -type f -name arm-none-symbianelf-readelf | head -n1)
test -x "$CXX" && test -x "$LD" && test -x "$READELF"
BIN_DIR=$(dirname "$CXX")
export PATH="$BIN_DIR:$PATH"
export LD_LIBRARY_PATH="$BIN_DIR/../lib:$BIN_DIR/../lib32:${LD_LIBRARY_PATH:-}"
"$CXX" --version | head -n1

# Rebuild the EGL import proxy with the same EABI4 toolchain as the S60 target.
# The modern Clang proxy is EABI5 and cannot be mixed into this GCCE image.
PROXY_SOURCE="$GITHUB_WORKSPACE/stage/proxy/source"
test -s "$PROXY_SOURCE/exports.S"
"$CXX" -march=armv5te -marm -c "$PROXY_SOURCE/exports.S" -o "$OUT/libgles_cm_proxy.o"
"$LD" -m armsymbian -shared -soname libgles_cm.dso \
  --version-script="$PROXY_SOURCE/exports.map" \
  "$OUT/libgles_cm_proxy.o" -o "$OUT/libgles_cm.dso"

# Give the old E32 import libraries their exact module SONAME where absent.
for name in euser eikcore cone; do
  dso="$LIB/$name.dso"
  existing=$("$READELF" -d "$dso" 2>/dev/null | sed -n 's/.*Library soname: \[\(.*\)\].*/\1/p' | head -n1 || true)
  if [ -z "$existing" ]; then
    version_name=$("$READELF" --wide -Ws "$dso" 2>/dev/null | sed -n 's/.*@@\([^ ]*\)$/\1/p' | head -n1 || true)
    test -n "$version_name"
    patchelf --set-soname "${version_name%.dll}.dso" "$dso"
  fi
done

GCCE_HEADER="$S60_SDK_INCLUDE_ROOT/gcce/gcce.h"
VARIANT_DIR="$S60_SDK_INCLUDE_ROOT/variant"
# Normalize Windows-authored SDK include paths in this disposable extraction.
python3 - "$GCCE_HEADER" <<'PY'
from pathlib import Path
import sys
p=Path(sys.argv[1])
p.write_text(p.read_text(encoding="latin-1").replace(chr(92), "/"), encoding="latin-1")
PY

# The GLES import proxy is generated from the verified ordinal contract.
cp "$OUT/libgles_cm.dso" "$LIB/libgles_cm.dso"

SRC="$GITHUB_WORKSPACE/source_bundle/host/step182"
COMMON_FLAGS=(
  -march=armv5te -marm -O1 -fPIC -fno-exceptions -fno-rtti
  -fno-builtin -fshort-wchar
  -D__SYMBIAN32__ -D__EPOC32__ -D__GCCE__ -D__MARM__ -D__MARM_ARMV5__
  -D__MARM_THUMB__ -D__MARM_INTERWORK__ -D__EABI__ -D__EXE__ -D_UNICODE
  -D__S60_3X__ -D__SERIES60_3X__ -D__S60_31__
  -I"$S60_SDK_INCLUDE_ROOT" -I"$VARIANT_DIR" -I"$MODERN_ROOT/include/graphics"
  -include "$GCCE_HEADER"
)

echo "Compiling Eikon/CONE host and incremental EGL Window Server probe"
"$CXX" "${COMMON_FLAGS[@]}" -c "$SRC/app.cc" -o "$OUT/step182_app.o"
"$CXX" "${COMMON_FLAGS[@]}" -c "$SRC/window_server.cc" -o "$OUT/step182_window_server.o"

echo "Linking with the Symbian GCCE application startup and runtime"
EPOCARCH="$SDK_ROOT/Epoc32/release/armv5"
if [ -f "$EPOCARCH/urel/eexe.lib" ]; then
  EPOC_CONFIG=urel
else
  EPOC_CONFIG=udeb
fi
test -f "$EPOCARCH/$EPOC_CONFIG/eexe.lib"
test -f "$EPOCARCH/$EPOC_CONFIG/usr2_2.lib"
test -f "$EPOCARCH/$EPOC_CONFIG/ecrt0.lib"

"$CXX" -march=armv5te -marm -mapcs -nostdlib \
  -Wl,--target1-abs -Wl,--no-undefined \
  -Wl,-Ttext,0x8000 -Wl,-Tdata,0x400000 \
  -Wl,--default-symver \
  -Wl,--soname,"ShadowkeyStep182ConeEGL{000a0000}.exe" \
  -Wl,--entry,_E32Startup -Wl,-u,_E32Startup \
  "$EPOCARCH/$EPOC_CONFIG/eexe.lib" \
  -shared -g -o "$OUT/ShadowkeyStep182ConeEGL.elf" \
  "$OUT/step182_app.o" "$OUT/step182_window_server.o" \
  -Wl,"(" "$EPOCARCH/$EPOC_CONFIG/usr2_2.lib" \
  "$EPOCARCH/$EPOC_CONFIG/ecrt0.lib" -Wl,"-)" \
  "$LIB/estlib.dso" "$LIB/euser.dso" "$LIB/apparc.dso" \
  "$LIB/eikcore.dso" "$LIB/cone.dso" "$LIB/ws32.dso" "$LIB/gdi.dso" \
  "$LIB/dfpaeabi.dso" "$LIB/dfprvct2_2.dso" "$LIB/drtaeabi.dso" \
  "$LIB/scppnwdl.dso" "$LIB/drtrvct2_2.dso" "$LIB/libgles_cm.dso" \
  -lsupc++ -lgcc

# Build the portable E32 converter used by the earlier verified EKA2 host path.
if [ ! -d "$ELF2E32_SRC/.git" ]; then
  git clone --depth 1 https://github.com/fedor4ever/elf2e32.git "$ELF2E32_SRC"
fi
cmake -S "$ELF2E32_SRC" -B "$ELF2E32_BUILD" \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
  -DCMAKE_C_FLAGS=-m32 \
  -DCMAKE_CXX_FLAGS="-m32 -std=gnu++14 -D__LINUX__ -include string.h -include string -include strings.h -Dstricmp=strcasecmp -Dstrnicmp=strncasecmp" \
  -DCMAKE_EXE_LINKER_FLAGS=-m32
cmake --build "$ELF2E32_BUILD" --parallel 2
ELF2E32="$ELF2E32_BUILD/elf2e32"
if [ ! -x "$ELF2E32" ]; then
  ELF2E32=$(find "$ELF2E32_BUILD" -type f -name elf2e32 -perm -111 | head -n1)
fi
test -x "$ELF2E32"

# Add temporary filenames matching the E32 DLL identities carried by S60 DSOs.
for name in euser apparc eikcore cone ws32 gdi; do
  dso="$LIB/$name.dso"
  [ -f "$dso" ] || continue
  version_name=$("$READELF" --wide -Ws "$dso" | sed -n 's/.*@@\([^ ]*\)$/\1/p' | head -n1 || true)
  [ -n "$version_name" ] || continue
  for alias in "${version_name%.dll}.dso" "${version_name%%\[*}.dso" "$version_name"; do
    [ -e "$LIB/$alias" ] || ln -s "$(basename "$dso")" "$LIB/$alias"
  done
done

E32_LINKAS='ShadowkeyStep182ConeEGL{000a0000}[E000BF01].exe'
set +e
"$ELF2E32" --elfinput="$OUT/ShadowkeyStep182ConeEGL.elf" \
  --output="$OUT/ShadowkeyStep182ConeEGL.exe" --targettype=EXE \
  --uid1=0x1000007A --uid2=0x100039CE --uid3=0xE000BF01 \
  --sid=0xE000BF01 --capability=none --version=1.0 \
  --linkas="$E32_LINKAS" --fpu=softvfp --stack=8192 \
  --heap=4096,1048576 --libpath="$LIB" \
  > "$OUT/step182-elf2e32.log" 2>&1
elf2e32_status=$?
set -e
cat "$OUT/step182-elf2e32.log"
if [ "$elf2e32_status" -ne 0 ]; then
  echo "elf2e32 failed with exit code $elf2e32_status" >&2
  exit "$elf2e32_status"
fi

python3 - "$OUT/ShadowkeyStep182ConeEGL.exe" <<'PY'
import struct, sys
from pathlib import Path
p=Path(sys.argv[1]); b=p.read_bytes()
assert len(b) >= 0x80, "E32 output is too short"
assert b[0x10:0x14] == b"EPOC", "not an E32 image"
uid1,uid2,uid3=struct.unpack_from("<III",b)
assert uid1 == 0x1000007A, hex(uid1)
assert uid2 == 0x100039CE, hex(uid2)
assert uid3 == 0xE000BF01, hex(uid3)
assert b"libgles_cm.dll" in b, "libgles_cm.dll import missing"
print("Step182 E32 validation PASS:",len(b),"bytes",hex(uid3))
PY
