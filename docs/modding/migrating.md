# From OpenBGI 1.0 to 1.1

What a mod made for OpenBGI 1.0 needs before it runs on 1.1. A mod
that uses none of OpenBGI's own instructions needs nothing.

## OpenBGI's own instructions begin with `C8`

| | 1.0 | 1.1 |
|---|---|---|
| First byte of an `obgi` instruction | `EF` | `C8` |
| `obgi.version` in a compiled program | `EF 00` | `C8 00` |

- The engine version 1.685 has an instruction of its own at `EF`. The
  family moved to a byte that no build of the original uses.
- Sources do not change. They name the instructions (`obgi.version`),
  never the byte.
- Compiled programs change. A program compiled by 1.0 stops in 1.1
  with "undefined instruction" at its first `obgi` instruction.

What to do:

1. Compile every program that uses an `obgi` instruction again, with
   the `openbgi bpc` or `openbgi asm` of 1.1
   ([programs.md](programs.md)).
2. Pack and hand out the patch again ([patches.md](patches.md)).

A listing or a source that writes the family by number (`0xef`, a
`.db 0xef, 0x02`) has to be edited: write `obgi.name` instead.

OpenBGI's launcher needs nothing. A changed launcher
([launcher.md](launcher.md)) needs nothing either: its sources are
compiled again at the first start of 1.1.

## Listings of 1.667 and 1.669 programs

`openbgi asm` of 1.0 read two instructions of these engines wrongly.
1.1 reads them as the engine does.

| Instruction | 1.0 | 1.1 |
|---|---|---|
| `12` | `jmp_rel LABEL`, a jump | `add_fp N`: the frame pointer moves by N |
| `1F` | `load_rel N` | `load_rel VALUE, SIZE`: N is VALUE * 4 + SIZE |

- A listing made by 1.0 that contains `jmp_rel` or `load_rel` does not
  assemble to the same program in 1.1. Disassemble the program again
  with 1.1.
- 1.0 stopped following a function at its `12`. Code behind it was
  listed as data. 1.1 lists it as code.
- The games of these engines that ran in 1.0 use neither instruction
  in the programs they run. They play as before.

## New in 1.1

Nothing here has to be done. A mod may use it.

| Addition | Page |
|---|---|
| The patch program `obgi._bp`: a patch sets the engine up without changing the game's programs | [obgi.md](obgi.md#the-patch-program) |
| `obgi.replace_font`, `obgi.force_proportional_font` | [obgi.md](obgi.md#fonts) |
| The engine version 1.685 (Subarashiki Hibi 15th) | [programs.md](programs.md) |

`obgi.version()` answers 4 in 1.1.
