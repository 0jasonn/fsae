# Naming policy

## Where names come from

1. **Original names come first.** `config/eur/original_names.tsv` lists the names and C++ signatures of about 3,100 functions, recovered
   from the debug build (the retail ROM has no symbols). They are used exactly as they are and are never replaced.
2. **Library names** for code that is clearly TwlSDK, NITRO-System or the C library (`OS_*`, `NNS_*`), when arguments, behaviour
   and position in the ROM agree.
3. **Minish Cap names** (the TMC decompilation) for the code taken over from the Game Boy Advance, where the role matches.
4. **Everything else is inferred from behaviour**, in the style of the module around it (`fileSelUIView_updateCursor`).

Every inferred name needs a reason that can be pointed to: what the code does, who calls it, a string, the same field in another struct.
**Without evidence the name stays `func_...`, `data_...` or `unk_...`**: a wrong name is worse than none. When a name is a guess,
the comment above it says `(Provisional name.)`.

## Files

- One file per class, module or actor, named after the functions it holds: `em09.cpp` for `em09_*`, `sndplayer.cpp` for the sound
  player. No numbered pieces and no address-only names.
- dsd needs a unique file name for every unit, without its folder and across `.c` and `.cpp`.
- The functions of a file stand in ROM order.

## Functions, variables and fields

- Locals, parameters and fields of a file's own `Vars_*` overlay get a descriptive name when they are written (`target`, `count`),
  never `r0` or `tmp`. `unk_` is for bytes nobody reads, or whose meaning is not known.
- Static functions that share an original name across files get the prefix of their file (`em09_seqSet`) or an address suffix.
- Names of compiler-made locals in `symbols.txt` (`@1906`) must stay.

## Shared names are changed centrally

`Entity` (`include/engine/entity.h`, original `OBJ_WORK_`), `PlayerData` (`include/engine/player.h`, original `PL_WORK_`), and any
function, global or type that more than one file uses are changed in one step with all their users:

- An implementer proposes the change (old name, new name, evidence) and goes on with the current name.
- The reviewer applies it with `tools/apply_renames.py` or `tools/rename_field.py`, compiles every file that uses it, builds, checks
  the ROM and commits it as one change.
- A function, global or type is declared once, in the header of its owner. Duplicate structs are merged.

## Language and linkage

- Game code is C-style C++ (`.cpp`), SDK and C library code is C99 (`src/sdk`, `.c`).
- Shared prototypes have the original parameter types (`OBJ_WORK_*` = `Entity *`, `unsigned char` = `u8`, `unsigned short` = `u16`,
  `long` = `s32`, `unsigned long` = `u32`). A definition whose types differ from the declaration gets another mangled name and
  does not link.
- Functions whose symbol is not mangled in the original (class methods as this project writes them, SDK functions) are `extern "C"`.
- `tools/build_commit.sh` puts the mangled names into `symbols.txt` (`tools/cxx_symbols.py`), links and checks the SHA1.

## Comments

- Every function has a short comment: what it does and why or when, as far as the code shows it. It does not repeat the name or
  the code line by line.
- A file starts with one to four lines that say what it holds, unless the comment of its only function says so.
- Odd code that the match needs (a cast, a repeated expression, the order of two stores) gets a note with the reason. Do not tidy such code
  without testing.
- No address lists, dates, work history or names of people: `symbols.txt` and git have them.
