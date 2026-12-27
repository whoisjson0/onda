#!/bin/bash
# One frame as a PNG. Usage: ./still.sh 1:18.5 [pass]
# pass: 1 = 3D model, 2 = flat colour, 3 = strokes, 4 = finished (default)
set -eo pipefail
cd "$(dirname "$0")"
[ -n "$1" ] || { echo "Give a time, for example: ./still.sh 1:18.5"; exit 1; }
if [ "$(uname -m)" = arm64 ] || [ "$(uname -m)" = aarch64 ]; then CPU=-mcpu=native; else CPU=-march=native; fi
[ film -nt film.c ] || cc -O3 $CPU -ffast-math -w film.c -o film -lm
N=$(echo "$1" | awk -F: '{print int((NF>1 ? $1*60+$2 : $1)*24)}')
[ "$N" -lt 2864 ] || { echo "The film ends at 1:59."; exit 1; }
./film 1920 1080 "${2:-4}" "$N" $((N + 1)) 1 | ffmpeg -v error -y -f rawvideo -pix_fmt rgb24 -s 1920x1080 -i - -frames:v 1 "frame_${N}_pass${2:-4}.png"
echo "frame_${N}_pass${2:-4}.png"
