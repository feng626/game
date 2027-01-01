#!/bin/zsh
set -euo pipefail
cd "${0:A:h:h}"
mkdir -p .work
make -j 4 player starts
app="${1:-OldStreet.app}"
if [[ -d "$app" && ! -f "$app/Contents/MacOS/OldStreet" ]]; then
    echo "目录已被占用，换个应用名再试" >&2
    exit 1
fi
mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources"
if [[ -f MacPlayer/AppIcon.icns && ! Tools/icon.mm -nt MacPlayer/AppIcon.icns ]]; then
    cp -X MacPlayer/AppIcon.icns .work/AppIcon.icns
elif [[ ! -f .work/AppIcon.icns || Tools/icon.mm -nt .work/AppIcon.icns ]]; then
    clang++ -std=c++20 -fobjc-arc -framework AppKit Tools/icon.mm -o .work/icon
    .work/icon
    mkdir -p .work/Street.iconset
    for size in 16 32 128 256 512; do
        sips -s format png -z $size $size .work/AppIcon.png --out ".work/Street.iconset/icon_${size}x${size}.png" >/dev/null
        sips -s format png -z $((2*size)) $((2*size)) .work/AppIcon.png --out ".work/Street.iconset/icon_${size}x${size}@2x.png" >/dev/null
    done
    iconutil -c icns .work/Street.iconset -o .work/AppIcon.icns
fi
cp -X MacPlayer/Info.plist "$app/Contents/Info.plist"
cp -X .work/OldStreet "$app/Contents/MacOS/OldStreet"
cp -X .work/AppIcon.icns Tools/Art/Prompts.md "$app/Contents/Resources/"
sed 's@Tools/Art/@@g' CREDITS.md > "$app/Contents/Resources/CREDITS.md"
cp -XpR -L Assets/. "$app/Contents/Resources/"
plutil -lint "$app/Contents/Info.plist"
codesign --force --sign - --timestamp=none "$app"
codesign --verify --strict "$app"
du -sh "$app"
