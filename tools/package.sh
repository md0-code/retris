#!/usr/bin/env bash
set -euo pipefail
dist=$1
target=$2
shift 2
root=$(cd "$(dirname "$0")/.." && pwd)
version=$(cat "$root/src/VERSION")
mkdir -p "$dist/docs" "$dist/releases"
cp "$root/docs/THIRD_PARTY.md" "$root/docs/CHANGELOG.md" "$dist/docs/"
archive="Retris-$version-$target.tar.gz"
tar -czf "$dist/releases/$archive.new" -C "$dist" "$@" docs/THIRD_PARTY.md docs/CHANGELOG.md
mv -f "$dist/releases/$archive.new" "$dist/releases/$archive"
find "$dist/releases" -maxdepth 1 -type f -name "Retris-*-$target.tar.gz" ! -name "$archive" -delete
