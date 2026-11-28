#!/bin/sh
# unpack.sh DIR -- unpack all instance zips into DIR (one flat directory) and convert the graphs stored in DIMACS
# binary format (*.b) back to DIMACS text with the included translator.  Then check with: python3 verify.py DIR
set -e
[ -n "$1" ] || { echo "usage: sh unpack.sh DIR"; exit 1; }
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"; DIR=$(cd "$1" && pwd)
make -s -C "$HERE/translator"
for z in "$HERE"/*.zip; do unzip -q -j -o "$z" -d "$DIR"; done
for b in "$DIR"/*.b; do
  [ -e "$b" ] || continue
  "$HERE/translator/bin2asc" "$b" "${b%.b}" > /dev/null
  rm "$b"
done
echo "$(ls "$DIR" | wc -l) instances in $DIR"
