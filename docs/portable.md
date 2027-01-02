# The portable build

The assembly in `src/gba` cannot run on a PC. `src/gba/portable` holds C++ versions of it: `gba_NAME.cpp`, or several
files `gba_NAME_TOPIC.cpp`, for `gba_NAME.s`. They do the same as the assembly but do not have the same bytes, so the normal build does not use them: `ninja` still
builds the original ROM from the assembly.

| Command | What it does |
|---|---|
| `ninja` | The normal build, byte for byte the original ROM |
| `ninja portable` | `fsae_eur_portable.nds`: the same ROM with the files of `src/gba/portable` in place of their assembly |
| `python tools/portable_test.py` | Compares the C++ with the assembly (needs both builds) |
| `python tools/asm_contract.py gba_NAME` | Lists what the assembly callers of each routine expect from it: registers, second results, flags |

## State

| File | Routines | State |
|---|---:|---|
| `gba_objwork` | 8 | C++, all cases of the test agree |
| `gba_cell` | 42 | C++, all cases of the test agree: map lookups, flight of the boomerang, hit tests, check slots, yuka |
| `gba_screen` | 15 | C++, all cases of the test agree: background copy, sorting and drawing of the sprites, throw of the boomerang |
| `gba_enemy` | 61 | C++, all cases of the test agree: enemy main function, movement, knockback, hazards, line of sight, placement |
| `gba_object` | 56 | C++, all cases of the test agree: overlap tests, animation, gravity, sounds, pushing, main function and normal action of the players |
| `gba_actor` | 67 | C++, all cases of the test agree: items, lifting, floor, knockback, animations and boots of the players |
| `gba_core`, `gba_misc` | about 220 | assembly |

The portable ROM has not been run in an emulator or on a console yet.

## How it is built

`tools/portable.py build` compiles the C++ (as Thumb code, to keep it small), assembles what is left and links everything with the linker
script of the normal build. Nothing else in the ROM moves:

- The C++ of a file takes the space of its assembly. Neighbouring files that are C++ share their space (the first five). `gba_actor` stands
  alone between two assembly files and has only 4 bytes left, so its bridge lies with the first five. The same holds for the tables. The link fails when the code does not fit ("move current location backward").
- A C++ file may have code and tables (`.rodata`, `.data`), but no variables of its own (`.bss`).
- A name that the assembly still needs and no C++ defines gets a trap instead. The build lists those and makes no ROM until the list is empty.

The files `src/gba/portable/gba_bridge*.s` are for the time in between, because some assembly routines pass values in registers that C does not use for
that. When the bridge defines `NAME_asm`, all the assembly that is left calls `NAME_asm` instead of `NAME`. So `NAME` is the C++ function (or
the C entry of an assembly routine) and `NAME_asm` is what the assembly sees. An entry goes away when both sides are C++.

Some routines of the players do not return to their caller but to the caller of that one: they have started a new action, which has already
run, so the old one must not go on. In C++ they return `TRUE` and the caller returns at once (`PlCheckNewState`, `PlRunFloorHandler`,
`PlCheckLedgeJump`, `PlUpdateBootsDash`). The bridge turns this into the jump that the assembly expects, and `callPlayerRoutine` and
`callFloorHandler` do the opposite for C++ that calls assembly. All of this goes away with the last assembly file.

Calls and pointers in the assembly have to be written with names. One that is written as a number (`.word`, `.byte`) still goes to the old
address when the code behind it moves. The test looks for those ("FAIL stale"). A routine
that starts with `.short` or `.word` lines is data for the linker, so its address comes out without the Thumb bit: write its first instruction out.

## Converting a file

1. Look for code without a symbol. `symbols.txt` knows only some of the routines; the others are labels in the `.s` file, or have no label.
2. Look at every caller in the other assembly files. It may expect that a register survives the call, read a second result from one, or use
   the flags. C++ keeps only r4 to r11. `tools/asm_contract.py gba_NAME` lists this, with a routine and a register it shows the way to the
   first use. It is careful: through jump tables it also names registers that nobody uses.
3. Find the arguments. A routine that reads r0 although its declaration has no parameter depends on what the caller left there. Give it the
   parameter in the header, and check with `tools/trymatch.py` that the callers still match.
4. Write what the routine does, not its instructions. Use the shared types. Keep the order of reads and writes where a function in between can
   change a value.
5. Add a generator of random cases to a file in `tools/portable_tests`, `"NAME:asm"` for routines that assembly calls. Break the C++ on purpose in a few places and see that the test fails.
6. Compile it for the PC as well (`g++ -m32 -c -Iinclude`).

To work on a file without touching the repository's sources, put it in a folder and run `tools/portable_test.py --dir FOLDER`. It builds into
that folder, with its `gba_*.cpp` and `gba_*.s` on top of the others, and also runs its `test_*.py`.

Pointers are still stored in 32-bit fields in places (`QueueDma`), so the code needs a 32-bit PC build for now.

Some oddities of the original are kept on purpose, with a comment in the code. Things that a PC build has to look at:

- `GetCellKind` with a position left of or above the map reads memory in front of the map. `PlFloorStairsHorizontal` passes such a cell index
  without cutting it to 16 bits. On the ARM the C++ reads the same address as the assembly, on a PC it will not.
- `DrawEntities`, when the OAM is full: the original goes on with a pointer that is one byte too low and the sprite of the object before, makes a
  shadow from that and can change `drawFlags` of the object. The C++ does the same on the ARM. A PC build should draw no shadow then (see
  `drawSprite`).
- `UpdateBgScreens` swaps entries of the map when `mapState.offsetX` is an odd number of entries; it seems to be always 0.
- `InitObjFromEntry` with the list format (`PLACE_LIST`) passes the object as the number of the list, which cannot work. Formats 5 to 7 do not exist.
- `wallMasksByDirection` has 32 entries, a direction from 0x20 on reads behind it. The memory there is not the same in both builds.
- `PlNormal`, when the player makes a stroke in the water: the original looks for the flags of the player at the address of the sound queue.
  Some strokes do not move the player in their first frame because of that. A PC build should use the player (see `walk`).
- `PlNormal`, when the time under water is over: the original tests the button A in a register that holds the speed (see `swim`).
- `UpdateWallFlagsFlying` sets the bits of the side walls one too low on diagonals.
- The boomerang reads behind `boomerangProbeOffsets` if its direction were above 31. Not seen to happen.

One thing is different on purpose: `CalculateAngle` of a vector nearly straight up and a bit to the left gives 0, the original 0x100. The
callers then read behind the end of the sine table there.

## The test

`tools/portable_test.py` runs each routine of both builds in a small ARM interpreter (`tools/arm_cpu.py`) with the same random memory and
arguments. The result, all bytes written and the calls to replaced routines have to agree. For `NAME:asm` the registers and flags that the assembly
callers use have to agree too, and whether the routine returned to its caller or to the caller of that one. It lists instructions of the original that no case
reached. The tables of the finished files have to have the same contents
("FAIL table"). A run with all cases takes about three minutes on four processors, `-n 0.3` one minute. The last line says
how many routines and tables were compared; without it the run did not finish. It does not test speed, interrupts or hardware.
