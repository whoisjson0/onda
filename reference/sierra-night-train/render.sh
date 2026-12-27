#!/bin/bash
# Renders the whole film. Usage: ./render.sh [output height, default 720]
# Safe to stop: run it again and finished pieces are kept.
set -eo pipefail
cd "$(dirname "$0")"
OUT_H=${1:-720}
case "$OUT_H" in 480) OUT_W=854;; 720) OUT_W=1280;; 1080) OUT_W=1920;; *) echo "Use 480, 720 or 1080"; exit 1;; esac
# Drawn a third larger, then scaled down, so edges come out smooth
H=$((OUT_H * 4 / 3)); W=$(( (OUT_W * 4 / 3 + 1) / 2 * 2 ))
command -v ffmpeg >/dev/null || { echo "Needs ffmpeg: brew install ffmpeg"; exit 1; }
if [ "$(uname -m)" = arm64 ] || [ "$(uname -m)" = aarch64 ]; then CPU=-mcpu=native; else CPU=-march=native; fi
cc -O3 $CPU -ffast-math -w film.c -o film -lm
CORES=$(sysctl -n hw.perflevel0.physicalcpu 2>/dev/null || nproc 2>/dev/null || echo 4)
P=parts_$OUT_H; mkdir -p "$P"; export W H OUT_W OUT_H P
one() {
  f=$(printf "%s/%02d.mp4" "$P" "$1"); [ -s "$f" ] && exit 0
  ./film "$W" "$H" 4 "$2" "$3" 1 | ffmpeg -v error -y -f rawvideo -pix_fmt rgb24 -s "${W}x${H}" -r 24 -i - \
    -vf "scale=$OUT_W:$OUT_H:flags=area:out_color_matrix=bt709:out_range=tv,format=yuv420p" \
    -c:v libx264 -preset veryfast -crf 19 -threads 1 -g 48 \
    -colorspace bt709 -color_primaries bt709 -color_trc bt709 "$P/tmp_$1.mp4"
  mv "$P/tmp_$1.mp4" "$f"; echo "shot $1 done"
}
export -f one
./film 320 180 4 -n | awk '{print NR, $1, $2}' | xargs -P "$CORES" -L 1 bash -c 'set -o pipefail; one "$@" || exit 255' _
(cd "$P"; for f in [0-9]*.mp4; do echo "file '$f'"; done > list.txt)
ffmpeg -v error -y -f concat -safe 0 -i "$P/list.txt" -c copy -movflags +faststart "Sierra Night Train ${OUT_H}p.mp4"
echo "Done: Sierra Night Train ${OUT_H}p.mp4"
