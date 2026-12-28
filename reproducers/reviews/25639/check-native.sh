#!/bin/sh
set -eu
here=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
cd "$here"
platform=${1:-offscreen}
case "$platform" in
    cocoa) style=macOS ;;
    offscreen) style=Fusion ;;
    *) echo 'Use cocoa or offscreen' >&2; exit 2 ;;
esac
unset QT_MAC_DISABLE_FOREGROUND_APPLICATION_TRANSFORM
export QT_QPA_PLATFORM="$platform" QT_STYLE_OVERRIDE="$style"

check_variant() {
    variant=$1
    label=$2
    shift 2
    output="output/native/$label-$platform.txt"
    result=0
    "./output/native/$variant" -style "$style" "$@" > "$output" 2>&1 || result=$?
    printf '\n%s\n' "$label"
    cat "$output"
    grep -q 'focus true default true editable true' "$output"
    if [ "$platform" = cocoa ]; then
        grep -q 'Platform "cocoa" style QMacStyle' "$output"
    fi
    if [ "$variant" = adjusted ]; then
        [ "$result" -eq 0 ]
        [ "$(grep -c 'list 1 dialog 1 button clicks 1 fileSelected 1' "$output")" -eq 4 ]
    else
        [ "$result" -eq 4 ]
        [ "$(grep -c 'list 1 dialog 0 button clicks 0 fileSelected 0' "$output")" -eq 4 ]
    fi
}

check_variant base base-default --default-order
check_variant pr pr-default --default-order
check_variant pr pr
check_variant adjusted adjusted
