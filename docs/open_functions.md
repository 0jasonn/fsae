# What is not decompiled yet

7 of the 5,449 ARM9 functions have no matching source. They are linked from the original binary, so the ROM is still exact. For each
of them there is C or C++ code that does the same; it is not in the repository, because it does not compile to the same bytes.

"Differs" counts the instructions that are not the same as in the ROM, for the best version with the project's compiler (dsi/1.2). "Most" means
that the code has another length, so everything behind the first difference is shifted.

| Function | Address | Size | Differs | What is missing |
|---|---|---:|---:|---|
| `RewCell` | `0x02021c28` | 460 | 3 | The form of one condition |
| `CARDi_ReadRomWithCPU` | `0x020a4144` | 284 | 5 | The registers of one loop |
| `ManualTocPanel_setup` | `0x020ba0d0` | 1,612 | 18 | The order of a few loads and stores |
| `func_02006968` (`double2hex`) | `0x02006968` | 1,196 | 8 | Another compiler build |
| `__pformatter` | `0x02007638` | 2,224 | most | Another compiler build |
| `func_02008eb4` (`wdouble2hex`) | `0x02008eb4` | 960 | 8 | Another compiler build |
| `func_02009980` (`__wpformatter`) | `0x02009980` | 2,404 | most | Another compiler build |

## RewCell

Changes a map cell and the cells around it. In stage 6 it tests whether the room is 0xb or 0xc. The ROM compares with both numbers one
after the other; every natural form that was tried (more than 250: `if`, `switch`, inline helpers) gives one range test.

One version is exact: a `switch` with an extra label `case 0xd:` on top of `default:`. The label has no effect, and `case 0xe:` in
its place is exact too, so nothing shows that the original had it. It is not used for that reason.

## CARDi_ReadRomWithCPU

Reads the cartridge ROM word by word (TwlSDK). The best version differs only in which registers the inner loop uses, and it
needs two compiler settings that the other files of the card library do not have. With the normal settings at least 29 instructions
differ. About 14,000 variants of the loop were tried.

## ManualTocPanel_setup

Builds the contents panel of the electronic manual. All differences are in the block that places the chapter caption
(`0x020ba224..0x020ba274`): the ROM reads the font pointer between making two temporary `Point` arguments, and every version so far reads
it before or after both. More than 3,000 forms were tried.

436 bytes of tables wait for this function, and so does joining the files of the contents panel (see
[shared_proposals.md](shared_proposals.md)).

## The four formatters of the C library

These are the cores of `printf` and `wprintf` and the two functions that print a `double` in hexadecimal. The source is not the
problem here:

- The two hexadecimal functions are exact with the compiler build dsi/1.6sp1, and not with the project's dsi/1.2.
- The other 12 files with C library functions are exact with dsi/1.2, and 8 of them are not with dsi/1.6sp1.
- None of the 25 builds that were tested gives both. The two cores are not exact with any of them; `__pformatter` is closest with dsi/1.6sp1:
  36 instructions differ, 30 of them because the stack frame is 4 bytes larger.

The library was probably built with a compiler between these two, which is not in the public collection. That is a conclusion
from the code, not a known fact. More work on the source will not help until such a build turns up.

# What is not C or C++

Two groups of functions are written in assembly in this repository:

- **201 functions in `src/gba`.** They come from the Game Boy Advance game, where they were assembly too. 201 is
  the number of functions in `symbols.txt`; with the routines inside them that have only a label there are about 430. C++ versions for a PC port
  are in `src/gba/portable` (see [portable.md](portable.md)).
- **About 125 functions inside `.c` and `.cpp` files** (`asm` functions, about 12 KB). The progress numbers count them as decompiled, because
  they stand in the source and match. 108 of them are in `src/sdk`: start-up code, BIOS calls, cache and interrupt control, memory copies and the
  arithmetic of the runtime. The other 17 are:
  - six helpers of the C++ and floating point runtime in `src/engine` (`ctx_asm.cpp`, `fp_compare.cpp`, `fp_pack.cpp`);
  - ten tag handlers of `TextRenderer` that load a field, compare it and return. No C++ form is known that keeps the unused comparison;
  - `Knife_Comm_WirelessManager_stepNextChannel`, which finds the next allowed radio channel. It is ordinary game code and could probably be
    written in C++.

# Data that stays in the ROM

Of 385,516 bytes of read-only and initialised data, 118,032 are in the source. The rest is linked from the original binary:

| Data | Bytes | Why |
|---|---:|---|
| Stage layouts (objects, rooms, floor tables) | 172,788 | Game content, taken from your own ROM |
| Shift-JIS and Unicode conversion tables | 75,980 | Library data |
| Sine and arctangent tables | 16,384 | Library data |
| About 25 small blocks | 2,332 | See below |

The small blocks are the tables of `ManualTocPanel_setup`, the texts of the four formatters, type information of the C++ runtime, a few tables whose
order within their file is not known, and some data that no code seems to read.
