#!/bin/sh
# original.sh LOG PICTURES: one run of the original in MAME's 48K Spectrum, with no sound.
# YAK_ROMS is the folder of MAME's ROM sets. PINESY is the emulator. original.lua has the other variables.
: "${PINESY:=/Applications/Pinesy.app/Contents/MacOS/Pinesy}"
: "${YAK_ROMS:?the folder that has the spectrum ROM set of MAME}"
here=$(cd "$(dirname "$0")" && pwd); mkdir -p "$here/../../build/test"
w=$(mktemp -d "$here/../../build/test/run.XXXXXX")
YAK_LOG=$1 YAK_PICTURES=$2 YAK_TAPE="$here/../../original/Yie Ar Kung Fu.tzx" SDL_VIDEODRIVER=dummy \
timeout -k 5 "${YAK_TIME:-55}" "$PINESY" -- spectrum -rompath "$YAK_ROMS" -video none -sound none -nothrottle \
 -skip_gameinfo -noplugins -autoboot_script "$here/original.lua" -autoboot_delay 0 -cfg_directory "$w" -nvram_directory "$w" \
 -snapshot_directory "$w" > "$w/out" 2>&1
grep -v '^$' "$w/out" | tail -3; rm -r "$w"
