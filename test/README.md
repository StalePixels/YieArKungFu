# Tests

The original runs in MAME's 48K Spectrum, and this game in its Next. The tape must be in `original/`. `art/` must have the pictures, from `tools/art/`. Every run has no picture and no sound output.

| Variable | |
|---|---|
| `YAK_ROMS` | the folder of MAME's ROM sets, with `spectrum` |
| `YAK_HARNESS` | the folder of pinesy-harness |
| `YAK_IMAGES` | the folder for the SD card images of the runs |
| `YAK_BUILD` | `release` or `debug`: the NEX for the tests on the Next. `release` is the default |
| `YAK_GAME` | the full path of this folder, for the `.scn` files |
| `PINESY` | the emulator |

- `rules/rules.py [-k] [NAME ...]` compares `src/rules`, compiled for this computer, with the original after each pass. Each scenario has keys and changes of memory, and the rules get the original's random numbers. `-k` uses the logs that are there.
- `rules/time.py` fits the time of a pass to the logs of `rules.py`. It needs numpy.
- `next/next.py [--60] [NAME ...]` runs the NEX with the same scenarios. It gives the Next's random numbers to the rules on this computer and compares the state, shows the mean time of a pass beside the original's, and compares snapshots with the art, pixel for pixel, and the score and the button with their letters.
- `sound/sounds.py` compares the tunes and the noises with the original's, by the writes to the speaker and to the DACs.
- `boot/boot.scn` starts the NEX beside the tape. `boot/check.py RUN_FOLDER` compares Layer 2 with the loading screen.
- `boot/download.scn` starts it without the tape, at real speed, and it must download it. It needs the internet.
