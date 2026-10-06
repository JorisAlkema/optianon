#!/usr/bin/env bash
set -euo pipefail

root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
nauty_dir=${1:-"$root/build/deps/nauty27r3"}
nauty_dir=$(cd -- "$nauty_dir" && pwd)

if [[ ! -f "$root/reference/anonet/makefile" ]]; then
    echo 'Initialize ANO-NET with: git submodule update --init reference/anonet' >&2
    exit 1
fi

mkdir -p "$root/build"
source_dir=$(mktemp -d "$root/build/anonet-src.XXXXXX")
trap 'rm -rf -- "$source_dir"' EXIT

# Build committed sources; keep the submodule checkout unchanged.
git -C "$root/reference/anonet" archive HEAD | tar -x -C "$source_dir"
patch --batch --forward --dry-run -d "$source_dir" -p1 < "$root/reference/anonet-build.patch"
patch --batch --forward -d "$source_dir" -p1 < "$root/reference/anonet-build.patch"
make -C "$source_dir" NAUTYDIR="$nauty_dir" OUTPUTDIR="$root/build/anonet"
