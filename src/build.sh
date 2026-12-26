#!/bin/bash
set -eu
export SOURCE_DATE_EPOCH=1798243200
cd "$(dirname "$0")"
g=$PWD/gnu
make -C gnu/gnuefi crt0-efi-x86_64.o libgnuefi.a
make -C gnu/lib -j4
cd refind-0.14.2
for t in libeg mok gzip EfiLib refind;do
make -C $t MAKEWITH=GNUEFI EFIINC="$g/inc" GNUEFILIB="$g/gnuefi" EFILIB="$g/lib" EFICRT0="$g/gnuefi" -j4
done
