#!/bin/zsh
# One gameplay movie from the same Metal renderer, controls and audio engine as the player.
set -euo pipefail
cd "${0:A:h:h}"
movie="${1:-一口老街-实机试玩.mp4}"
if [[ -e "$movie" ]]; then echo "Output already exists: $movie" >&2; exit 2; fi
make -s -j4 pictures
mkdir -p .work/v5
tmpdir=$(mktemp -d .work/v5/film-XXXXXX)
echo "Capture in $tmpdir"
# Generate sample-exact sound and chapter times ahead of the encoder. The recorded
# pass generates both again. A byte-for-byte mismatch stops publication.
STILLS=7200 .work/replay "$tmpdir/edits" 640 360 4 f >"$tmpdir/prep.log"
test "$(stat -f %z "$tmpdir/edits/Game.pcm")" = 46080000
# Key by frame number. Rounding a chapter time through milliseconds can
# otherwise defer an IDR until the frame just after the cut.
keyframes=$(awk -F= '/^START=/{printf "%seq(n,%d)", count++ ? "+" : "expr:", $2}' "$tmpdir/edits/Chapters.txt")
mkfifo -m 600 "$tmpdir/Game.bgra"
ffmpeg -nostdin -v error -n -f rawvideo -pix_fmt bgra -s 1920x1080 -framerate 60 -i "$tmpdir/Game.bgra" \
    -f f32le -ar 48000 -ac 2 -i "$tmpdir/edits/Game.pcm" -f ffmetadata -i "$tmpdir/edits/Chapters.txt" \
    -map 0:v:0 -map 1:a:0 -map_metadata 2 -map_chapters 2 \
    -vf "scale=out_color_matrix=bt709:out_range=tv,format=yuv420p" -colorspace bt709 -color_primaries bt709 -color_trc bt709 \
    -c:v libx264 -preset medium -threads 5 -crf 18 -maxrate 32M -bufsize 44M -profile:v high -level:v 4.2 -g 120 -force_key_frames "$keyframes" \
    -af "afade=t=in:ss=0:d=0.095,volume=9.4dB,alimiter=limit=0.758:attack=6:release=105:level=0:latency=1,afade=t=out:st=118.83:d=1.16:curve=qsin" \
    -c:a aac -b:a 256k -movflags +faststart -video_track_timescale 60000 "$tmpdir/Result.mp4" &
encoder=$!
trap 'kill -TERM "$encoder" 2>/dev/null || true' EXIT
unset STILLS
.work/replay "$tmpdir" 1920 1080 4 f
wait "$encoder"
trap - EXIT
cmp "$tmpdir/edits/Game.pcm" "$tmpdir/Game.pcm"
cmp "$tmpdir/edits/Chapters.txt" "$tmpdir/Chapters.txt"
test "$(ffprobe -v error -select_streams v:0 -show_entries stream=nb_frames -of csv=p=0 "$tmpdir/Result.mp4")" = 7200
mv -n "$tmpdir/Result.mp4" "$movie"
ffprobe -v error -show_entries format=duration,size -show_entries stream=codec_name,width,height,sample_rate,avg_frame_rate -of compact "$movie"
