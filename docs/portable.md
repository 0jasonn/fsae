# The portable build

The assembly in `src/gba` cannot run on a PC. `src/gba/portable` holds C++ versions of it, one file for each assembly file and with the
same name. They do the same as the assembly but do not have the same bytes, so the normal build does not use them: `ninja` still
builds the original ROM from the assembly.

| Command | What it does |
|---|---|
| `ninja` | The normal build, byte for byte the original ROM |
| `ninja portable` | `fsae_eur_portable.nds`: the same ROM with the files of `src/gba/portable` in place of their assembly |
| `python tools/portable_test.py` | Compares the C++ with the assembly (needs both builds) |

## State

| File | Routines | State |
|---|---:|---|
| `gba_objwork` | 8 | C++, all cases of the test agree |
| `gba_cell`, `gba_screen`, `gba_enemy`, `gba_object`, `gba_core`, `gba_actor`, `gba_misc` | about 420 | assembly |

The portable ROM has not been run in an emulator or on a console yet.

## How it is built

`tools/portable.py` takes the linker script of the normal build and swaps the object files. A C++ file gets exactly the space of its
assembly file, so nothing else in the ROM moves. The link fails when a file does not fit ("move current location backward"). The files are
compiled as Thumb code to keep them small.

`src/gba/portable/gba_bridge.s` is for the time in between: some assembly routines take their arguments in registers that C does not use
for that, and C++ calls them through an entry there. An entry goes away when its routine is C++.

## Converting a file

1. Look for code without a symbol. `symbols.txt` knows only some of the routines; the others are labels in the `.s` file, or have no label.
2. Look at every caller in the other assembly files. It may expect that a register survives the call, or read a second result from one. C++
   keeps only r4 to r11.
3. Find the arguments. A routine that reads r0 although its declaration has no parameter depends on what the caller left there. Give it the
   parameter in the header, and check with `tools/trymatch.py` that the callers still match.
4. Write what the routine does, not its instructions. Use the shared types. Keep the order of reads and writes where a function in between can
   change a value.
5. Add a generator of random cases to `tools/portable_test.py`. Break the C++ on purpose in a few places and see that the test fails.
6. Compile it for the PC as well (`g++ -m32 -c -Iinclude`).

Pointers are still stored in 32-bit fields in places (`QueueDma`), so the code needs a 32-bit PC build for now.

## The test

`tools/portable_test.py` runs each routine of both builds in a small ARM interpreter (`tools/arm_cpu.py`) with the same random memory and
arguments. The result, all bytes written and the calls to replaced routines have to agree. It lists instructions of the original that no case
reached. It does not test speed, interrupts or hardware.
