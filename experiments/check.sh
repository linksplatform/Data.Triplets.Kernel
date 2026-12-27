#!/usr/bin/env bash
set -eu
export LD_LIBRARY_PATH="$(dirname "$1")"
dir=$(mktemp -d)
trap 'rm -r "$dir"' EXIT
cd "$dir"
mkdir db.links
status=0
"$1" 2>error || status=$?
if [[ $status != 1 ]] || ! grep -q OpenLinks error; then
    cat error >&2
    exit 1
fi
rmdir db.links
"$1"
