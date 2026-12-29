#!/bin/sh
# look.sh NAME SECONDS PROBE [SCENARIO LINE ...]: one run of the game in the pinesy harness, with a Lua probe.
# YAK_HARNESS is the folder of pinesy-harness, and YAK_IMAGES the folder for its SD images. Prints the folder of the run.
: "${YAK_HARNESS:?the folder of pinesy-harness}"
here=$(cd "$(dirname "$0")" && pwd); root=$(cd "$here/../.." && pwd)
name=$1; seconds=$2; probe=$3; shift 3
mkdir -p "$root/build/test"; scn="$root/build/test/$name.scn"
cp "$root/original/Yie Ar Kung Fu.tzx" "$root/build/test/tape.tzx"
[ -n "$YAK_IMAGES" ] && export PINESY_HARNESS_IMAGES="$YAK_IMAGES"
{
    echo "put $root/build/${YAK_BUILD:-release}/YieArKungFu.nex /yak/yak.nex"
    # the harness has no names with spaces, so NextBASIC gives the tape its own
    echo "put $root/build/test/tape.tzx /yak/tape.tzx"
    echo 'autostart .cd "/yak"'
    echo 'autostart MOVE "tape.tzx" TO "Yie Ar Kung Fu.tzx"'
    echo 'autostart .nexload yak.nex'
    echo no-network
    echo mame -nothrottle
    echo "seconds $seconds"
    echo "timeout ${YAK_TIMEOUT:-70}"
    for l in "$@"; do echo "$l"; done
} > "$scn"
YAK_MAP="$root/build/${YAK_BUILD:-release}/tmp/YieArKungFu.map" PINESY_HARNESS_PROBE=$probe \
    python3 "$YAK_HARNESS/run.py" "$scn" > "$root/build/test/$name.out" 2>&1
sed -n 's/^run dir *//p' "$root/build/test/$name.out"
