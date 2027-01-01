# Matching tips

Patterns that came up repeatedly while matching game code with mwccarm (DSi 1.2, flags in `tools/configure.py`).
dsi/1.2, 1.2p1 to 1.3p1 give the same code as far as tested. The older builds (1.1, 1.1p1) and the later ones (1.6sp1, 1.6sp2) differ in
some functions; 2.0 does not match. Two functions of the C library match only with dsi/1.6sp1 (see [open_functions.md](open_functions.md)).

## Workflow

- `python tools/asm.py START [END]` prints dsd's disassembly for a function or address range.
- `python tools/trymatch.py file.cpp -d` compiles a file (`.cpp` as C++, `.c` as C99) and compares every function that
  `symbols.txt` knows with the base ROM, ignoring relocated bits. `-v dsi/1.1 dsi/1.6sp2 ...` compares compiler versions.
- `python tools/add_unit.py src/... FIRST LAST` adds a complete unit to `delinks.txt`; a unit must be contiguous and
  every function in it must match. Split around non-matching functions and keep the attempt outside the build.
- `sh tools/build_commit.sh "message"` rebuilds, checks the ROM SHA1 and commits.

## Codegen patterns

- **Store order is not source order.** Byte/word stores to independent fields are often emitted with the last one
  first, or with bitfield words (`spriteSettings`) moved before or after the byte stores. When only the store order differs,
  permute the statements (a small script over `itertools.permutations` finds it quickly).
- **The original writes straight into fields and reads them back.** Prefer
  `e->direction = Random() & 0x18; func(e, e->animationState = e->direction >> 3);` over locals; the compiler forwards the stored
  value. The reverse also happens: a value kept in a register across a call means the source had a local.
- **`u8` locals** fix many register-allocation differences (random values, loop counters, indices).
- **Declaration order of locals changes register allocation.** Declaring the loop counter first
  (`u8 i; ... for (i = 0; ...)`) often fixes swapped registers.
- An `and rX, rX, #0xff` before passing a value to a `u8` parameter means the value came from an `int` temporary.
- `int x = ...; int y = ...; f(e, x, y);` when each argument is fully computed before the next call.
- Argument order of the direction helpers varies (`CalculateDirectionToEntity(a, b)` is called both ways); check `r0`/`r1`.
- A conditional executed with `movne`/`strbne` before a branch over the other arm usually means the `if` tests the
  other condition (`if (x == 2) {...} else {...}`).
- Single shared `return FALSE` blocks come from structured `if/else` nesting rather than early returns.
- `(u16)(x - 0x1f7) <= 2` is the original range check for "x is within 1 of 0x1f8".
- `ABS(a) - ABS(b) <= 0` compiles to the `rsbmi`/`rsblt` pairs seen in follower code.

## Types

- `Entity` (`include/engine/entity.h`) holds the fields shared by all actors; from about 0x60 the layout depends on
  the actor, so each file overlays its own `Vars_*` struct with `VARS(type, e)`.
- Positions are 16.16 fixed point (`FixedPoint`) (`x`, `y`, `z`) at 0x30/0x34/0x38; most code uses the integer half.
- `spriteSettings` (0x1c) is a bitfield word; `include/engine/entity.h` names its fields.
- `_u32_div_f` (0x0200db54) is the runtime unsigned divide that `%`/`/` on unsigned values call.
- **Initialised local arrays** (`u16 ids[8] = {...}`) copy from a rodata table. Give the table its ROM name as a global
  `const` struct, copy it (`TelopIdList list = telopIdList;`), index `list.ids[i]`, and add the table's range as a
  `.rodata` line on the unit in `delinks.txt` (see `src/ui/message.cpp`).
- **trymatch checks ARM call targets**: a `bl` to the wrong function (or `_s32_div_f` where the original calls
  `_u32_div_f`) is reported as `call at +0x.. goes to X, the original calls 0x..`. Unsigned operands (`(u32)x % n`)
  give the unsigned divide helper.

## Patterns that closed near-misses (closer rounds, Nov 2026)
- Read a field back instead of keeping a local copy (`e->animationState ^= 2; e->direction = e->animationState << 3;`),
  and loop on the field itself (`for (i = 0; i < gameState.playerCount; i++)`).
- Increments first: `e->action++` before the other stores of a state change.
- Chained assignments fix store and register order: `a = b = c = i = 0;`, `count = x[2] = x[2] + 1;`.
- Bitfield stores in the original order instead of masking a word (`spriteSettings.draw`, then the others).
- If/else orientation matters: putting the `>=` case in the else branch changes predicated-instruction order.
- Operand order of `&`, `==` and `+` can decide the register order; try both.
- Pointer-typed parameters (`u8 *self`) schedule differently from `s32` plus a cast.
- mwcc merges identical case bodies into a branch to one copy; write the groups out separately when the ROM does.
- For short bodies an exhaustive search over statement orders (`tools/permuter.py`, `tools/pperm.py`) beats random permutation.
- Separate return blocks: when the ROM has one FALSE block and one TRUE block, write `if (a || b) return FALSE; return TRUE;`. Early returns or `&&` fold into predicated moves.
- `BOOL result = TRUE; ... if (!second) result = FALSE;` matches where a direct return does not.
- Reading rodata through a `const` declaration lets the scheduler hoist its load above stores; a non-const view keeps the load in place. A value can also need to be a `static` inside its function to get this effect (`nearRange` in `singleplay.cpp`), while the same value at file level is read later. Conversely, a const table in .data can make mwcc drop a store the ROM keeps (`tama0f_hitboxes`).
- A single local's type can flip register allocation across a whole function: `int diffX = (s16)(a - b)` gives signed behaviour without the side effects of an s16 local.
- Declaring a struct local mid-block (`VecFx32 v = {0,0,0};`) controls where its zero stores land.
- mwcc merges a case's trailing call into an identical call at the end of a following block only when that block is the last before the join.
- Two pool loads of the same symbol in one expression come from small `static inline` helpers (e.g. CellX/CellY around mapState); plain expressions are merged into one register.
- `cmp r,rA; cmpne r,rB` against hoisted constants is a `switch` with adjacent cases; `x == A || x == A+1` folds into a range check.
- Casting the address of a struct global (`((u32 *)&messageRequest)[2]`) makes it address-taken and changes scheduling in the whole function: the field has to exist in the struct.
- For a bitfield view of one element, cast the whole array to an overlay struct (`((View *)playerWork)[i].bits`); casting `&playerWork[i].field` breaks base-register sharing.
- A local copy of a rodata pair is one ldm/stm block when the table type is `struct { VecFx32 pos[2]; }`; two separate members are copied one at a time.
- A struct local declared with an initialiser mid-block is copied with ldm/stm; assigning to a struct declared at the top copies field by field.
- `sub r0, rX, #1` for -1, or a 0 kept in a callee-saved register, means a variable that is 0 on that path and assigned elsewhere too (mwcc does not propagate a variable with two definitions).
- Conditional bitfield constants (orreq/orrne on one word): `if (x) f.b = 2; else f.b = 3;`; a ternary gives moveq/movne plus a field insert.
- A truncation (lsl/lsr 16) of an argument that already comes from a u16 means the local is an `s32` holding a `(u16)` cast.
