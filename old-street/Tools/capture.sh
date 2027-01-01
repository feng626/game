#!/bin/zsh
# Use a FIFO so an uncompressed multi-gigabyte frame sequence never lands on disk.
set -euo pipefail
cd "${0:A:h:h}"
make -j4 pictures
mkdir -p Playtest
tmpdir=$(mktemp -d .work/take-XXXXXX)
wide=${1:-1920}
high=${2:-1080}
side=${3:-0}
mode=${4:-v}
right=${5:-0}
movie="${6:-Playtest/OldStreet.mp4}"
echo "Capture in $tmpdir"
mkfifo -m 600 "$tmpdir/Game.bgra"
ffmpeg -v error -n -f rawvideo -pix_fmt bgra -s "${wide}x${high}" -framerate 60 -i "$tmpdir/Game.bgra" \
    -vf "scale=out_color_matrix=bt709,format=yuv420p" -colorspace bt709 -color_primaries bt709 -color_trc bt709 \
    -an -c:v libx264 -preset veryfast -threads 5 -crf 20 "$tmpdir/Video.mp4" &
encoder=$!
trap 'kill -TERM "$encoder" 2>/dev/null || true' EXIT
.work/replay "$tmpdir" "$wide" "$high" 4 "$mode" "$side" "$right"
wait "$encoder"
trap - EXIT
fade=$(stat -f %z "$tmpdir/Game.pcm" | awk '{printf "%.2f", ($1 / 384000)-.42}')
ffmpeg -v error -n -i "$tmpdir/Video.mp4" -f f32le -ar 48000 -ac 2 -i "$tmpdir/Game.pcm" \
    -map 0:v -map 1:a -c:v copy -af "afade=t=out:st=$fade:d=0.4" -c:a aac -b:a 192k -movflags +faststart -shortest \
    -metadata title="一口老街 · 发条天井" "$movie"
ffprobe -v error -show_entries format=duration,size -show_entries stream=codec_name,width,height,sample_rate,avg_frame_rate -of compact "$movie"
