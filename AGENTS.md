# YieArKungFu

Yie Ar Kung Fu, a fighting game for the 48K Spectrum, as a program of its own for the Next.

A NEX program for the ZX Spectrum Next, written in C for z88dk with zsdcc. It uses
the framework at `lib/gitinit2gameshit` (the `sp_` functions).

## Where to read

- The framework's `README.md`, then `docs/tools.md` and `docs/getting-started.md`.
- One doc per library folder in the framework's `docs/`. Read a folder's doc
  before you call its functions: it gives each function's arguments, the MMU
  slots and registers it changes, the library functions it calls, and where it
  may be linked.

## How this project is built

- `Makefile` is the hand-written build. It includes `banks.mk`.
- `banks.mk` belongs to `sp.py`. Do not edit it; run `sp.py` to change it.
- `src/main.lst` lists the files compiled into main memory. Each bank has
  `src/<bank>/<bank>.lst`. Paths in a `.lst` are relative to the `.lst`.
  A line `@path.lst` takes in another list; `sp.py lib add` writes one for a
  library function with a list of its own (the framework's docs/tools.md).
- `make` builds `build/debug/YieArKungFu.nex`. `make release` builds `build/release/YieArKungFu.nex`,
  with zsdcc's slower, deeper register allocator search. Each type builds only
  what changed in its own folder: change type without `make clean`.

## Use sp.py, not hand edits

`sp.py` is `lib/gitinit2gameshit/tools/sp.py`. Run it from this directory.

- `sp.py bank add NAME NUMBER` makes a 16K bank and adds it to `banks.mk`.
  `sp.py bank add NAME PAGE --page` makes an 8K page instead.
- `sp.py bank list` shows main memory and the banks, with their files.
- `sp.py lib add FUNCTION BANK` adds a library function, and every library
  function it calls, to a list. `BANK` is a bank name, a bank number, a page
  name, or `main`. Read its warnings: they quote the doc rules about where the
  function may be linked.
- `sp.py core set VERSION` states the core version the project requires, for
  example 3.03.03. A framework folder that needs a newer core stops the build.
- `sp.py check` compiles every framework file.
- `sp.py size` lists the bytes that each bank and page uses and has free, after
  a build. With a bank or page name, or `main`, it lists what is in it.
- `sp.py trk compile SONG.spm --out FILE` compiles a song for the music player,
  the framework's `tracker` folder (`docs/tracker.md`).

Your own `.c` files go in the `.lst` of the bank, or of main memory, where they
belong. Code in a bank runs at 0xC000; call it from main memory with `sp_far16`
or `sp_far16_ptr`. Code in a page runs at 0xC000 too; call it with `sp_far8` or
`sp_far8_ptr` (see the framework's `docs/mem.md`).

## The original game

The program reads its graphics and data from the original files on the SD card.

**Nothing of the original goes into git, the NEX or a release zip**: no code, no
data, no picture made from it. `.gitignore` covers the original files and the
finished PNGs. Masks and palettes are tracked.

- `game.cfg` has the original files, their size and CRC32, the server, the
  start-up screen's text and colours, and the place of the loading screen.
  `tools/config.py` checks it and writes `src/config.h`.
- A `.z80` file is unpacked to RAM at start-up, from its `page` in `game.cfg` on.
  A place in it is a place in the unpacked memory, in every table, tool and call.
  `tools/originals.py` gives the tools those bytes.
- `src/spooge.h` has the memory plan, the results and the start-up.
- `src/disk/disk.h` is the interface for the game: load a group of pictures and
  its data, load a palette, find a picture, read any bytes of an original file.
- `gfx/pictures.json` has the tables of the pictures and the data.
  `tools/pack.py` writes `src/disk/pics.h` and `src/disk/regions.h` from it.
  `gfx/README.md` describes the tables, the masks and `tools/masks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h` or `src/disk/regions.h`: `make`
writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

RAM from page 48 up is the game's. `gfx/pictures.json` gives out the pages that
the original's data and pictures use, and `game.cfg` those of a `.z80`.
`src/spooge.h` has the ones below.

## How the game works

`docs/map.md` describes the original. The rules here come from it, with the same numbers and the same faults. The game never runs the original's code.

| Files | Where | What |
|---|---|---|
| `src/main.c` | main memory | the start-up, the load, then the rules, which never return |
| `src/rules/` | bank 16, and `state.c` in main memory | the rules: moves, the opponent, hits, the input, the games |
| `src/game/machine.c` | main memory | keys, random numbers, the original's bytes and texts, the calls to page `view` |
| `src/game/fighters.c` | main memory | the sprites and the time |
| `src/game/sound.c` | main memory | the noises and the tunes |
| `src/view/load.c` | page 31 | makes the scenes and the tiles at the start |
| `src/view/view.c` | page 31 | the scenes, the panel and the texts on Layer 2 |

`src/game/game.h` has the page plan and the layout of the game's own data. The game fits a Next with 1 MB. Everything loads at the start, and nothing reads the card after that.

**The rules** change the variables of `src/rules/rules.h`, and never the screen. The end of `rules.h` lists what they need from outside. `test/rules/host.c` has another version of those, for a computer. Tables come from the player's file with `orig_copy`. The one table in the source is that of the moves, which gives the address of a routine of the original its number in `moves.c`.

**Time.** The original has no pace of its own: a pass takes as long as its picture, and then it waits for an interrupt. `pass_time` in `fighters.c` works out that time from the frames and their places. A noise adds its own, because the original stands still for it. `picture` waits until this time is over, in whole fiftieths of a second, and then shows the new state. It counts in units of 64 T-states of a 48K Spectrum, and adds one frame of the display at each interrupt, so 50 Hz and 60 Hz have the same pace.

**Movement.** The original shows about nine pictures in a second. Here a fighter and a thing slide from the last place to the new one, a step in each frame of the display. A pose changes once in a pass, as in the original. The rules never see a slide.

**Sprites.** A frame of a fighter is up to 8 tiles of 16x16 pixels with 4 bits for each. Pattern RAM has two halves of 32 tiles for the fighters, and the marks after them. The next picture's tiles go to the half that is not shown, and all attributes change after an interrupt. Palette offset 0 is the player, 1 the opponent of the level, and 2 the marks. Level 9 has the player's tiles with colours of its own.

**Layer 2** has the scene, 256x192 at bank 9. What changes in the panel takes its background from the finished scene in pages 54 to 65. Indexes 0 to 31 are the common colours, and a scene has 32 to 226. The menu and the page before a fight are a scene with its colours at half their light. The letters are those of the Next's 48K ROM, which must be in MMU0.

**Sound.** The three noises are samples that `sounds_first` makes from the ROM's bytes, at 0x4000 in page 10. So MMU2 must have page 10 during a fight. A program of the zxnDMA sends them to the DACs at 15625 Hz while the game goes on. No other code may use the zxnDMA during a fight: the sprites go out with the CPU. Call `noise_stop` before a copy with it, or the copy goes at the speed of the samples. The program has no address over 64K, so it works on every core. The tunes play while nothing moves, with the CPU at 14 MHz and the interrupts off.

## The pictures

The original has its scenes packed and its fighters with a mask beside each row, so `gfx/pictures.json` has no pictures. For these:

1. `tools/art/scenes.py`, `fighters.py` and `loading.py` paint the PNGs in `art/`, from the player's file. `marks.py` has the fan, the star and the mark of a hit, which are our own.
2. `tools/pack_game.py` writes the masks of the scenes and the sprites, their colours and the places of the tiles to `data/game.bin`. Its first lines have the layout. `tools/masks.py make` writes the mask of the loading screen.
3. The `Makefile` puts `data/game.bin` after the program in the NEX. `src/view/load.c` reads it, brings the original's pictures to the same plain form as `pack_game.py`, and puts the masks over them.

`pack_game.py` and `load.c` must agree on the plain form. After a change of the number of tiles, change `TILE_COUNT` in `src/game/game.h`. After a change of the common colours in `scenes.py`, run `tools/masks.py palette common art/scenes/1.png`, and compare the names in `view.c`.

`art/` and `original/` are not in git. The painters make every PNG again.

## Rules for a change

- After a change in `src/rules/`, run `test/rules/rules.py`. After a change of pictures, sprites or time, run `test/next/next.py`. After a change of sound, `test/sound/sounds.py`. `test/README.md` has all of them.
- The stack is at the top of main memory, and no tool says when data grows into it: compare `__BSS_END_tail` with `__register_sp` in the link map.
- A window at 0x4000 (MMU2) hides the NextZXOS system variables. Close it before a file call.
- `tools/map/items.py` writes `tools/map/map.json`, and `tools/map/check.py` checks it against the file.
