#!/bin/bash
set -eu
cd "$(dirname "$0")"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
for i in test54 ui54;do
 gcc -fshort-wchar -Ignu/inc -Ignu/inc/x86_64 -fsanitize=undefined,address -no-pie -Werror=incompatible-pointer-types "$i.c" -o "$tmp/$i"
 ASAN_OPTIONS=detect_leaks=0 "$tmp/$i"
done
