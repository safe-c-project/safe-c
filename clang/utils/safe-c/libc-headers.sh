#!/bin/bash
# C library headers for checking Safe C against libcs whose headers carry no bounds annotations, on any host:
#   bash libc-headers.sh glibc      prints a sysroot     (clang -target aarch64-linux-gnu --sysroot DIR)
#   bash libc-headers.sh musl       prints an include dir (clang -nostdlibinc -isystem DIR)
#   bash libc-headers.sh picolibc   prints an include dir (the embedded libc; newlib's headers are its ancestor)
# Fetched once. Pinned by checksum: a header change is a change to what the gates check.
set -euo pipefail
R=$(cd "$(dirname "$0")/../../.." && pwd)
lib=${1:-glibc}
D=$R/build.noindex/libc/$lib
case $lib in
  glibc) out=$D; probe=$D/usr/include/stdio.h; debs=(
    "b8411b504a468c19a2acf4ff38a2015997853d078138afac76ff89c9599794b2 main/g/glibc/libc6-dev_2.39-0ubuntu8.12_arm64.deb"
    "e9fe154b8357bfdba61fe4f95690be4aaccdc8fe14e08571dc396633185a170f main/l/linux/linux-libc-dev_6.8.0-151.151_arm64.deb");;
  musl) out=$D/usr/include/aarch64-linux-musl; probe=$out/stdio.h; debs=(
    "56e4fa8e6fcd2825ca9e262e8807d2038d4a0e91274bd51fce1653b219f5ae92 universe/m/musl/musl-dev_1.2.4-2_arm64.deb");;
  picolibc) out=$D/usr/lib/picolibc/aarch64-linux-gnu/include; probe=$out/stdio.h; debs=(
    "bd72df27869912e8e09d61af489f8d78b50f14178dca82dbb72efa068325bd2b universe/p/picolibc/picolibc-aarch64-linux-gnu_1.8.6-2_all.deb");;
  *) echo "unknown libc $lib (glibc, musl, picolibc)" >&2; exit 1;;
esac
if [ ! -f "$probe" ]; then
  mkdir -p "$D/debs"
  for e in "${debs[@]}"; do
    sum=${e%% *}; path=${e#* }; f="$D/debs/$(basename "$path")"
    # The pool drops a version once a newer one ships; Launchpad keeps every file for good.
    [ -f "$f" ] || curl -sfL -o "$f" "http://ports.ubuntu.com/ubuntu-ports/pool/$path" ||
      curl -sfL -o "$f" "https://launchpad.net/ubuntu/+archive/primary/+files/$(basename "$path")" ||
      { echo "could not download $(basename "$path")" >&2; exit 1; }
    echo "$sum  $f" | shasum -a 256 -c --quiet - >&2
    x=$(mktemp -d)
    (cd "$x" && ar x "$f" && tar xf data.tar.* -C "$D")
    rm -rf "$x"
  done
fi
echo "$out"
