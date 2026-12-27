#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
(cd Patriot && sha256sum --check SHA256.txt)
tar -xzf Patriot/GNU/source63.tar.gz -C "$tmp"
cp -R src/. "$tmp/"
(cd "$tmp" && bash tests.sh && bash build.sh)
mkdir -p build
cp "$tmp/refind-0.14.2/refind/refind_x64.efi" build/refind_x64.efi
sha256sum build/refind_x64.efi
echo "Patriot 6.4 test build complete. This file is not the Windows installer payload."
