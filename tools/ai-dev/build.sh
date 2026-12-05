#!/bin/sh
# Builds zzinspect, the Linux harness for the AI importer. Usage: tools/ai-dev/build.sh [build-dir]
# src/CMakeLists.txt and src/zz_inspect are changed only while this runs.
set -e
here=$(cd "$(dirname "$0")" && pwd); repo=$(cd "$here/../.." && pwd)
build=${1:-$repo/build/ai-dev}
[ -e "$repo/src/zz_inspect" ] && { echo "src/zz_inspect already exists; remove it first" >&2; exit 1; }
saved=$(mktemp); cp "$repo/src/CMakeLists.txt" "$saved"
trap 'cp "$saved" "$repo/src/CMakeLists.txt"; rm -rf "$repo/src/zz_inspect" "$saved"' EXIT
trap 'exit 130' INT TERM
cp -r "$here/zz_inspect" "$repo/src/zz_inspect"
printf '\nadd_subdirectory(zz_inspect)\n' >> "$repo/src/CMakeLists.txt"
mkdir -p "$build/assets"; [ -e "$build/assets/sfx.har" ] || touch "$build/assets/sfx.har"	# Placeholder for the generated audio pack.
cmake -S "$repo" -B "$build" -DCMAKE_BUILD_TYPE=Release -DAU_OUTPUT_ROOT="$build" > "$build/configure.log" 2>&1 || { tail -30 "$build/configure.log"; exit 1; }
cmake --build "$build" --target zzinspect -j"$(nproc)" > "$build/build.log" 2>&1 || { grep -m20 -i error "$build/build.log"; exit 1; }
echo "built $build/bin/zzinspect"
