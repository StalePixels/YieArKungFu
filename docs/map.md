# Map of the original

Yie Ar Kung Fu, for the 48K Spectrum, as the tape image `Yie Ar Kung Fu.tzx` has it. `tools/map/map.json` lists every item of the file with its place. `tools/map/check.py` decodes them all and names the bytes that are in no item. `tools/map/items.py` writes the list.

Addresses are those of the running game. A place in the file is 1927 + (address - 0x4000).

## The tape

The tape has Speedlock 1. After a BASIC loader and two groups of tones comes one long block of pure data, with its flag byte in a block of its own before it. The data is plain: 48128 bytes that load from 0x4000 to 0xFBFF, then a checksum. The first 6912 bytes are the loading screen.

The game starts at 0x6A80. It moves 0x800 bytes from 0xF400 to 0x5D00, which is the start of the first packed scene, and goes on at 0xB7AA with the menu. At 0xF400 it then keeps the 96 lines of the screen that are behind the fighters.

## Scenes

Levels 1 to 4 have the falls, and levels 5 to 9 the temple.

**The falls** are packed: 6144 bytes of pixels in the order of the screen, from 0xF400 and then from 0x6500, and 768 colours at 0x6993. A byte n with bit 7 repeats the next byte n - 127 times. Without bit 7, n + 1 bytes follow.

**The temple** has 19 rows of 32 tiles at 0x6B00, from row 5 of the screen down. Bits 0 to 6 are the number of a tile at 0x6D60, 8 bytes each, and bit 7 mirrors it. The colours are packed at 0x7160.

## Fighters

A record has everything about a fighter. The player's is at 0x772E. The table at 0xB8F4 has 4 bytes for each level from 1 on: the address of the opponent's record, the passes that his blow takes, and his pace. Level 9 has the player's record.

| Offset | |
|---|---|
| 0 | the address of his table of frames |
| 2, 3 | how many actions he takes from when he is near, and when he is far |
| 4 | the address of his table of routines |
| 6 | the address of his boxes, 8 bytes for each frame |
| 8 | the actions: those for near, then those for far. The player's list is by the entries of the controls |

A frame has its height, its width in bytes and the lines above it. Then each row has its mask and then its pixels. The player's pixels are (screen AND mask) OR pixels, those of an opponent (screen OR pixels) AND mask. So on level 9, the player's dark trousers are light.

The left side of a frame is x. One who looks to the left is mirrored in a width of 48 pixels. y is how high he is: the top line of the frame is 128 - (y - 0x3F), and 0x3F is the ground.

Frames 0 and 1 are the walk, 2 is the fall. A blow with action n has frame n + 3.

## A pass

1. The opponent goes on with what he does, or decides something new.
2. The player goes on, or the controls are read.
3. They turn to each other. The distance is that of their x.
4. Hits.
5. The picture. It waits for an interrupt.
6. The noises, the opponent's first. The game stands still for them.
7. What a hit brings.

Nothing else paces it. A pass takes 5 to 6 fiftieths of a second, more with a noise. `test/rules/time.py` fits its time: 121600 T-states, 2015 for each row of the player and 1790 for each row of the opponent, more for one who looks left or whose x is no multiple of 8, for the rows where both boxes meet, and for a decision.

## Actions

0xFF is to stand. Below 0x80 it is a blow: a step of 4 pixels to the front, and frame n + 3 for 3 passes, or for the opponent's own number of passes. From 0x80 it is a routine of the record's table:

| Routine | |
|---|---|
| 0xEC0C, 0xECA4 | walks left, right: 4 pixels in a pass. An opponent walks up to the player: he goes on while the distance is 0x2C or more, takes one step at 0x14 or more, and backs off to 0x10 when he is nearer |
| 0xEAA4 | a kick in a low leap: frame 4, y 0x47, 3 passes |
| 0xEADE | the same on the ground, frame 5 |
| 0xEAF2 | a kick in a high leap: frame 6 with y 0x47, 3 passes with y 0x4F where it counts, and one with y 0x47 |
| 0xEB3D | a kick upwards, frame 0x13 |
| 0xEB6F, 0xEB88, 0xEB8F | a jump back, straight up, or forward, in 15 passes: 8 pixels each, with the heights at 0xEDC5. Only to the side that he looks to |
| 0xEB51 | crouches, frame 0x15, while the stick stays |
| 0xF0D4 | Buchu flies: 8 pixels in a pass, 40 passes at most, and he does not turn |
| 0xF139 | a fan, in the lines at 0xF1FC. Bit 7 there means that it comes back |
| 0xF241, 0xF25D | a star at row 0x11, or at row 0x15 |

After a blow, the player keeps its pose while the stick stays. Any other way of the stick makes him stand for a pass first.

A thing flies 8 pixels in a pass. While one is in the air, its owner walks instead of throwing.

## The opponent

He decides each time that his pace has counted down. The number is the refresh register XOR a byte of the ROM, from an address that goes up by 1 each time. The remainder of it by the count picks the action: from the near list below a distance of 0x40, from the far list otherwise. Each fifth decision is to walk instead.

From stage 10 on, his pace and the length of his blows are half of the table's, and 1 at least.

## Hits

Byte 6 of a frame's boxes has two parts. The high four bits are the heights that its blow has, 0 for none. The low four bits are the heights that the frame stops. Byte 7 is how far the blow reaches. Bytes 0 to 5 are where the body is, two for each height, the top one first: the high four bits times 4 are the far end and the low four bits times 4 the near end, both inside.

A blow hits when the distance less its reach is in one of the two ranges of its height, nothing stops it, and it counts at that moment. Things come first, then the opponent's blow, then the player's.

The mark of a hit stays for 10 interrupts. Then both start again. A fighter has 8 points of energy.

**Faults:**

- A thing looks at the lowest ranges, whatever its height.
- When the opponent's blow misses, the player's blow is looked up with the last range instead of its own height, and so is what stops it.

## Score and lives

The table at 0xAE6E has two digits for each blow from frame 4 on: thousands and hundreds. A game starts with 5 lives. A life more comes when the digit of the ten thousands is 2, 4, 6, 8 and 0.

**Faults:**

- The digit that brings the next life is not set back for a new game.
- The last life stays on the panel when the game is over.

With two players, the other one plays after each life that is lost. After level 9 comes level 1, and the stage counts on.

## Controls

A table has the row and the bit of the button, then 8 ways of 5 bytes: row, bit, and three entries of the player's actions, for no button, the button as a punch and the button as a kick. The first way that is down counts. The tables are at 0x786C for the keys, 0x7840 for Kempston and 0x7814 for Sinclair.

The keys are Q W E, A D, Z X C for the eight ways and S for the button. SPACE changes between punch and kick, when it comes up again. CAPS SHIFT stops the game and SPACE lets it go on. Both together end it.

## Sounds

The speaker is bit 4 of port 0xFE. The CPU makes every sound.

**Noises.** Each goes through bytes of the ROM from address 0, and bit 4 of each is the speaker for 72 + 16n T-states:

| Noise | When | Bytes | n |
|---|---|---|---|
| 1 | a blow or a routine starts, but not a walk | 100 | from 1, up by 2 |
| 2 | a hit | 200 | from 1, up by 1 |
| 3 | a jump, a flight, a thing | 100 | from 255, down by 2 |

**Tunes** are at 0x7274 for the start of a fight, 0x72AD for a win and 0x72E6 for a life that is lost. The first byte is how many notes. A note has a pitch p in 2 bytes, waves w and times t. The ROM's BEEPER plays 2w + 1 halves of a wave of 4p + 120 T-states each, then 2w + 1 of 4(2p + 15) + 120, t times. About 330 T-states of silence follow each call. After each note the game waits for an interrupt.

## Texts

The texts at 0xAD42 and the names at 0x6A40 end with bit 7 of their last character, and a byte with bit 7 is before the first. A text can start with 0x16, a row and a column. They are in the ROM's own letters.

## Not used

The table of Star's frames has 8 entries and entry 6 leads to texts. The table of Nuncha's has 8, and the last two lead to code. No action has them. `check.py` lists the ranges that nothing reads.
