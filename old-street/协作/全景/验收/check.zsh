#!/bin/zsh
# Run from the project root after make player. No saved-game or GPU calls.
set -u
setopt pipefail
ulimit -c 0
logs=.work/pan/qa
src=协作/全景
objects=.work/Game
flags=(-std=c++20 -Wall -Wextra -Wno-unused-parameter -O3 -fno-math-errno -ffp-contract=fast -mmacosx-version-min=13.0 -IGame)
if [[ "${instrumented:-0}" == 1 ]]; then
    logs=.work/pan/sanqa
    objects=.work/san/Game
    flags+=(-O1 -gline-tables-only -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
fi
mkdir -p "$logs"
bad=0
check_case(){
    local tag="$1"
    shift
    printf "%s " "$tag"
    if "$@" > "$logs/$tag.log" 2>&1;then
        echo 'PASS';tail -1 "$logs/$tag.log"
    else
        echo "FAIL ($?)";tail -4 "$logs/$tag.log";((bad++))
    fi
}
case_source(){
    local label="$1"
    local sources=("$src"/**/"$label".cpp(N) "$src"/验收/"$label".mm(N))
    local binary="$logs/$label"
    local links=("$objects"/*.o) options=() arguments=()
    case $label in
        StoolLens) options+=(-ITests);;
        PowerProbe) options+=(-DPOWER_PROBE_MAIN);;
        SurfaceRead) links=(-framework CoreFoundation -framework ImageIO -framework CoreGraphics)
            arguments=(Assets/Textures/*[CR].jpg);;
        AudioProbe|Checks) links=();;
        Controls) options+=(-fobjc-arc)
            links+=(-framework GameController -framework AppKit -framework Foundation);;
    esac
    if [ "$#sources" -ne 1 ];then echo "Missing or ambiguous source $label";((bad++));return;fi
    if ! clang++ $flags $options "$sources[1]" $links -o "$binary" >"$binary.build.log" 2>&1;then
        echo "$label FAIL compile";tail -12 "$binary.build.log";((bad++));return
    fi
    if [[ -s "$binary.build.log" ]];then head -4 "$binary.build.log";fi
    if [[ "$label" = StreetBays ]];then
        check_case Standalone "$binary"
        arguments=(--scene 协作/连锁/数据/Cells.log)
    fi
    check_case "$label" "$binary" "$arguments[@]"
}
if (( $# ));then cases=("$@")
else cases=(Walking StoolLens Specimens Earshot Order Handles Keepsake Mechanics Rinds Sustain Clutch Street Controls SurfaceRead StreetBays Feel BiteRunCheck Breakfall CrashChecks CameraTravel NeighbourCheck PowerProbe AudioProbe Checks)
fi
for label in $cases;do
    # Sustain measures real RSS, which would include ASan's quarantined objects.
    if [[ "$label" == Sustain && "${instrumented:-0}" == 1 ]];then
        echo "Sustain measured in release mode";continue
    fi
    case_source "$label"
done
echo "failed=$bad"
exit $bad
