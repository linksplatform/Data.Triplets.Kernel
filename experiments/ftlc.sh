#!/usr/bin/env bash
# Run with an optional compiler command, e.g. /path/to/ftlc -march=x86-64.
set -eu
cd "$(dirname "$0")/../Platform.Data.Triplets.Kernel"
if (( !$# )); then set -- ftlc; fi
build=$(mktemp -d)
trap 'rm -r "$build"' EXIT
compiler=("$@" -j 1)
flags=(-std=c99 -DLINKS_DLL_EXPORT -D_XOPEN_SOURCE=700)
sources=(Timestamp.c Link.c PersistentMemoryManager.c test.c)
set -x
for source in "${sources[@]}"; do
    "${compiler[@]}" "${flags[@]}" -O3 -c "$source" -o "$build/${source%.c}.o"
done
"${compiler[@]}" "${flags[@]}" -O3 "$build"/*.o -o "$build/test"
bash ../experiments/check.sh "$build/test"
for opt in -O0 -O3; do
    "${compiler[@]}" "${flags[@]}" "$opt" "${sources[@]}" -o "$build/test"
    bash ../experiments/check.sh "$build/test"
done
