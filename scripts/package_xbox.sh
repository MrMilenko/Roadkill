#!/bin/sh
# Makes the original Xbox's test zip from build/xbox/default.xbe (make -C port/xbox):
#   ./scripts/package_xbox.sh
# -> dist/Roadkill-<version>-xbox-test.zip (+ .sha256) holding Roadkill/ with default.xbe,
#    README.txt, roadkill.ini, import_disc.py, convert_music.py, an empty data/ with
#    instructions, LICENSE.txt and THIRD_PARTY.txt. No game or SDK files.
set -e
cd "$(dirname "$0")/.."
xbe=build/xbox/default.xbe
[ -f "$xbe" ] || { echo "package_xbox: no $xbe (make -C port/xbox)"; exit 1; }
version=${ROADKILL_VERSION:-$(git describe --tags --always --dirty 2>/dev/null || echo dev)}
# the XBE must be the version being packaged (its log names it)
strings "$xbe" | grep -qx "$version" || { echo "package_xbox: $xbe is not $version: rebuild it"; exit 1; }
stage=dist/xbox
dir=$stage/Roadkill
rm -rf "$stage" && mkdir -p "$dir/data"
cp "$xbe" "$dir/"
cp packaging/xbox/README.txt packaging/xbox/roadkill.ini "$dir/"
cp packaging/xbox/DATA_README.txt "$dir/data/PUT_YOUR_GAME_FILES_HERE.txt"
cp LICENSE "$dir/LICENSE.txt"
cp scripts/convert_music.py scripts/import_disc.py "$dir/"
{
    echo "Roadkill $version for the original Xbox includes:"
    echo
    echo "SDL2x (SDL 2.32.10 for the original Xbox), zlib license:"
    echo "https://github.com/libsdl-org/SDL/blob/release-2.32.10/LICENSE.txt"
    echo
    echo "------------------------------------------------------------------------"
    echo "Indeo 3 / Indeo 4 video decoders from FFmpeg 7.1, LGPL-2.1-or-later."
    echo "Source: https://github.com/MrMilenko/Roadkill/tree/main/third_party/indeo"
    echo
    cat third_party/indeo/LICENSE
    echo
    echo "------------------------------------------------------------------------"
    echo "dr_mp3 v0.7.4 and dr_flac v0.13.4 (https://github.com/mackron/dr_libs),"
    echo "public domain (Unlicense) or MIT No Attribution."
} > "$dir/THIRD_PARTY.txt"
# the console's tools read CR LF
for f in "$dir"/*.txt "$dir"/*.ini "$dir"/data/*.txt; do sed -i.bak 's/$/\r/' "$f" && rm "$f.bak"; done
zip=Roadkill-$version-xbox-test.zip
(cd "$stage" && rm -f "../$zip" && zip -qrX "../$zip" Roadkill)
(cd dist && shasum -a 256 "$zip" > "$zip.sha256")
echo "dist/$zip"
