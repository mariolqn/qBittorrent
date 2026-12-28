#!/bin/sh
set -eu
if [ "$#" -ne 4 ]; then
    printf 'Usage: %s BEFORE_SOURCE BEFORE_BUILD AFTER_SOURCE AFTER_BUILD\n' "$0" >&2
    exit 2
fi
here=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
base=$(CDPATH='' cd -- "$1" && pwd)
base_build=$(CDPATH='' cd -- "$2" && pwd)
patch=$(CDPATH='' cd -- "$3" && pwd)
patch_build=$(CDPATH='' cd -- "$4" && pwd)
out=${CHECK_OUTPUT:-"$here/evidence"}
mkdir -p "$out"
out=$(CDPATH='' cd -- "$out" && pwd)
export QT_SCALE_FACTOR=2
export QT_QPA_PLATFORM=offscreen
export QT_STYLE_OVERRIDE=Fusion

run_check() {
    label=$1
    tree=$2
    archive_dir=$3
    expected=$4
    build="$out/build-$label"
    cmake -S "$here" -B "$build" -DCMAKE_BUILD_TYPE=Release \
        "-DQBT_SOURCE=$tree" "-DQBT_BUILD=$archive_dir"
    cmake --build "$build" --parallel 1
    for view in feed all unread; do
        capture="$out/$label-$view"
        if [ "$view" = feed ]; then capture="$out/$label"; fi
        result=0
        "$build/rss-display" "$capture.png" "$view" > "$capture.txt" 2>&1 || result=$?
        cat "$capture.txt"
        test "$result" -eq "$expected"
        test -s "$capture.png"
    done
}
run_check before "$base" "$base_build" 1
run_check after "$patch" "$patch_build" 0
printf 'Verified the RSS filter regression and fix. See %s\n' "$out"
