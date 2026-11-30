#!/usr/bin/env bash
# Run in MSYS2 with GNU make, Python 3 and a native host C++ compiler on PATH.
set -eu
if [[ ${1:-} == -c ]]; then
    # Native extract-xiso expects backslashes on absolute Windows paths.
    exec "$XODK_WINDOWS_XISO" -c "$(cygpath -aw "$2")" "$(cygpath -aw "$3")"
fi
cd "$(dirname "$0")"
: "${XODK_DIR:?Set XODK_DIR to the unpacked SDK}"
: "${XODK_SOURCE:?Set XODK_SOURCE to the matching XODK source checkout}"
: "${XODK_LLVM:?Set XODK_LLVM to the portable LLVM 21.1.8 folder}"
sdk=$(realpath "$XODK_DIR")
src=$(realpath "$XODK_SOURCE")
llvm=$(realpath "$XODK_LLVM")
tool="$PWD/build/host/cxbe.exe"
mkdir -p "$(dirname "$tool")"
for source in "$src"/tools/cxbe/*.{cpp,h}; do
    if [[ "$source" -nt "$tool" ]]; then
        "${HOST_CXX:-g++}" -O2 "$src"/tools/cxbe/*.cpp -o "$tool"
        break
    fi
done
# llvm-mingw ships the MinGW driver wrapper as clang.exe. Use the underlying
# Clang directly so the SDK's target flags and standard library select the ABI.
# Native Clang writes drive-letter paths in its dependency files. Give make
# the same object names so regenerated map tables trigger recompilation.
args=("BUILD=$(cygpath -am "$PWD/build")" "XODK_DIR=$sdk" "XODK_LLVM=$llvm" "CC=$llvm/bin/clang-21.exe"
      "CXX=$llvm/bin/clang-21.exe" "LINKER=$llvm/bin/ld.lld.exe -flavor link" "CXBE=$tool")
if [[ -n "${EXTRACT_XISO:-}" ]]; then
    export XODK_WINDOWS_XISO=$(realpath "$EXTRACT_XISO")
    args+=("EXTRACT_XISO=$PWD/build-msys.sh")
fi
make "${args[@]}" "$@"
