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
