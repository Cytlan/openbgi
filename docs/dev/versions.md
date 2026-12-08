# Engine versions and profiles

The games use builds of the same engine from 1.00 (2002) to 1.685
(2025). One OpenBGI binary runs all of them. What differs between
builds is kept in an engine profile (`src/include/bgi/version.h`,
`o->engine.profile`), selected once at start.

## The builds

| Executable | Product name ("80 E8") | Linked | Engine version (build) | Compat | Compiler |
|---|---|---|---|---|---|
| BGI.exe (Platinum Wind) | - (marker file `PlatinumDisc1`) | 2002-11-19 | 1.00/265.5 | - | VC6 |
| BGI.exe (Sayorana Etranger) | - (marker file `SayoranaDisc1`) | 2002-11-23 | 1.00/266.1 | - | VC6 |
| BGI.exe (Lamb) | - (marker file `LambDisc1`) | 2003-07-01 | 1.08/297.25 | - | VC6 |
| (Purism Egoist) | PurismEgoist | 2004-04-04 | 1.29/337.2 | - | VC6 |
| (XPlayer) | XPlayer | 2005-05-09 | 1.52/377.9a | - | VC6 |
| NurseryRhymeTrial.exe | NurseryRhyme (trial) | 2005-08-02 | 1.58/389.2 | - | VC6 |
| NurseryRhyme.exe | NurseryRhyme | 2005-11-09 | 1.64/398.3 | - | VC6 |
| Itsusora.exe | ItsukaTodokuAnoSorani | 2007-01-11 | 1.66/428.6 | - | VC6 |
| Fortune-Arterial.exe | FortuneArterial (August) | 2008-01-05 | 1.69/438.1 | - | VC6 |
| tayutama.exe | Tayutama (trial; the reference of this reimplementation) | 2008-04-12 | 1.69/444.2 | - | VC6 |
| TayutamaFull.exe | Tayutama (the retail game, `Tayutama.exe` of the disc) | 2008-06-16 | 1.69/451.3 | - | VC6 |
| (product DCENG) | DCENG | 2008-12-03 | 1.69/461.10 | - | VC6 |
| TayutamaHD.exe | TayutamaHD | 2009-05-18 | 1.69/472.2 | - | VC6 |
| BGI.exe (Kira Kira Curtain Call, English edition) | KiraKiraCurtainCallENG | 2010-04-21 | 1.492.1 | 1.69 | VC6 |
| PrismRhythm.exe | PrismRhythm | 2010-04-27 | 1.494 | 1.69 | VC6 |
| (Dengeki Stryker, trial) | DengekiStrykerTV | 2011-04-25 | 1.521.2 | 1.69 | VC6 |
| DiamicDays.exe | DiamicDays | 2011-07-29 | 1.529.2 | 1.69 | VC6 |
| Gackoh.exe | Gackoh | 2012-01-10 | 1.535.1 | 1.69 | VC6 |
| Gackoh_HD.exe | Gackoh_HD | 2012-07-11 | 1.547 | 1.69 | VC6 |
| Heptagram.exe | HanairoHeptagram | 2012-10-12 | 1.553.3 | 1.69 | VC6 |
| magicha.exe | MagicalCharming! | 2013-05-14 | 1.573.2 | 1.71 | VC6 |
| sekachu.exe | SekaiToSekaiNoMannakaDe | 2014-01-20 | 1.588.3 | 1.72 | VS2010 |
| unmei.exe | UnmeisenjouNoPhi | 2014-10-13 | 1.599 | 1.72 | VS2010 (LTCG) |
| (Pure Connect) | PureConnect | 2015-05-07 | 1.610.1 | 1.72 | VS2010 |
| kodomo.exe | KodomoNoAsobi | 2015-11-09 | 1.616.3 | 1.72 | VS2010 (LTCG) |
| senmomo.exe | SenNoHatouTsukisomeNoKouki (trial) | 2016-09-01 | 1.636.1 | 1.72 | VS2010 (LTCG) |
| Tayutama2AS.exe | Tayutama2AS | 2017-04-05 | 1.640.10 | 1.72 | VS2010 (LTCG) |
| (Subarashiki Hibi HD) | SubarashikihibiHD | 2018-04-03 | 1.647 | 1.72 | VS2010 |
| (Amazing Grace) | AmazingGrace | 2018-11-05 | 1.647.2.1 | 1.72 | VS2010 |
| WakabaironoQuartet.exe | WakabaironoQuartet | 2019-05-17 | 1.653.3 | 1.72 | VS2017 |
| Nekotsuku.exe | NekoTsukuSakura | 2019-11-21 | 1.654.3 | 1.72 | VS2017 |
| yoake.exe | YoakemaeyoriRuriironaWin10 (August) | 2020-06-25 | 1.658.2 | 1.72 | VS2017 |
| yoake2.exe | YoakemaeyoriRuriironaPS2Win10 (August) | 2020-06-25 | 1.658.2 | 1.72 | VS2017 |
| yoake3.exe | YoakemaeyoriRuriironaMCWin10 (August) | 2020-06-25 | 1.658.2 | 1.72 | VS2017 |
| madokino.exe | MadoiShirokinoKamikakushi | 2020-11-04 | 1.659.2 | 1.72 | VS2017 |
| yumahorome.exe | Yumahorome | 2021-09-26 | 1.662.1 | 1.72 | VS2017 |
| arcana.exe | ArcanaAlchemia | 2022-08-19 | 1.667 | 1.72 | VS2017 |
| haruyome.exe | HarukaAonoHanayomeni | 2023-04-26 | 1.669.1 | 1.72 | VS2017 |
| (Amairo Chocolate 3) | AmairoChocolate3 | 2023-10-23 | 1.678 | 1.72 | VS2017 |
| BGI.exe (Subarashiki Hibi 15th) | Subarashikihibi15th | 2025-04-23 | 1.685.3 | 1.72 | 64-bit |

- "Compat" is the `Compatibility` of the executable's version resource.
- Profile names (`--engine=`, `--list-engines`) are the version without
  the minor build number: `1.69/444`, `1.69/451`, `1.69/472`, `1.529`.
- `1.00` and `1.08` are the oldest builds at hand (1.00/265.5 and
  266.1, 1.08/297.25). The two builds of 1.00 have the same opcodes and
  run on one profile. Their section below lists what differs.
- `1.29` and `1.52` are the next two (1.29/337.2 and 1.52/377.9a). Each
  has opcodes in another form than the build after it, and opcodes the
  build after it drops.
- A profile has the opcodes of its build and of every build that runs
  on it. A build that only adds opcodes to the one before it runs on
  that build's profile: 1.69/453 and 457 on `1.69/451`, 1.530 on
  `1.529`, 1.541 on `1.535`.
- `1.69/476` (builds 476.5, 480 and 482), `1.501` (build 1.501.2.1),
  `1.644` (build 1.644.1) and `1.656` (build 1.656.3) each change one
  or two instructions of the profile they would otherwise run on. The
  table "Changes between versions" names them.
- `1.521` is build 1.521.2 (the trial of Dengeki Stryker). It is 1.529
  in everything not seen to differ: it lacks eleven of its opcodes, and
  its `91 70` takes five values where 1.529 takes six.
- `1.69/461` is build 461.10 (product DCENG), `1.610` build 1.610.1
  (Pure Connect) and `1.678` the build of Amairo Chocolate 3. Each
  differs from both of its neighbours in what an instruction does or
  in an instruction it lacks, so none of them runs on a neighbour's
  profile.
- A build gets a profile of its own when it changes or drops an
  instruction of the build before. A build that only adds instructions
  runs on the profile of the build it extends.
- `1.647` is Subarashiki Hibi HD's build; `1.647.2` is build 1.647.2.1
  of Amazing Grace, which changes two instructions of 1.647.
- KiraKira (build 436.2) and Fortune Arterial (build 438.1) run on
  profile `1.69/438`; Sakura no Uta (1.614.1) on `1.614`. The games
  table knows them by their product names (`KiraKira`, `FortuneArterial`,
  `Sakuranouta`), and `KiraKiraFD`, `KiraKiraENG`, `DEARDROPSENG` and
  `GreenGreen` too. The three
  Yoake builds (1.658.2) run on `1.659`.
- The default profile is `1.69/444`, the build OpenBGI was first
  verified against.

## What a profile decides

| Item | Where |
|---|---|
| Which opcodes exist | `src/vm/opset.c` (generated), one bit mask per generation |
| Which handler variant serves an opcode | The `{op, fn, GEN_from, GEN_to}` lists in `src/vm/ops_*.c`, filled by `Vm_FillTable` |
| The tagged-pointer layout and the heap limit | The profile's numbers ([vm.md](vm.md)) |
| Behaviour switches inside services | `EngineGen_t` comparisons in the source ("from 1.529 on") |
| Whether the main window is shown at start-up | `Engine_Init` in `src/sys/engine.c`: up to 1.58 the window is shown once the profile is known. From 1.64 on it stays hidden until the boot program calls `80 64`. |

A script that uses an opcode its engine did not have gets the
original's "undefined instruction" error. An opcode the engine had but
OpenBGI lacks gets "not implemented", naming it.

| Builds | Offset bits | Heap limit |
|---|---|---|
| 1.00 .. 1.66 | 24 | 16 MB |
| 1.69 builds 438 .. 451 | 25 | 32 MB |
| 1.69 build 461 .. 1.669 | 26 | 64 MB |
| 1.678, 1.685 | 28 | 256 MB |

## openbgi.json

Profiles and known games are built in (`src/core/version.c`) and
written to `openbgi.json` at the first run. From then on the file is
read, so a profile can be changed or a game added without rebuilding.

Search order: `--games=` / `BGI_GAMES`, the game's folder, beside the
binary, the user's data folder. A file that cannot be written is
skipped unless it has `"staticConfig": true` at the top (then it is
used and never written). A file named on the command line is always
used.

| Top-level key | Content |
|---|---|
| `"openbgi"` | The version that wrote the file |
| `"profiles"` | `{"name", "generation", "compat", "tagShift", "tagCode", "tagData", "tagHeap", "dynFirst", "dynCount", "heapLimit", "bootCode", "bootData"}`. `generation` names a built-in profile and selects opcodes and switches; a number left out takes that generation's value. |
| `"games"` | `{"product", "profile", "hash"}` for known games; `{"directory", ...}` for what the launcher keeps ([launcher.md](launcher.md)) |
| `"launcher"` | The launcher's settings |
| `"input"` | Pad and touch settings, here or in a game's entry ([input.md](input.md)) |
| `"movies": "player"` | Use the system's movie player where there is one (Windows) |
| `"staticConfig": true` | Never write this file |

Built-in profiles and games missing from an older file are added in
memory when it is read.

## Detecting the game

`src/core/detect.c` looks at the game's own programs: `ipl._bp` and the
programs of `sysprg.arc`. The first step that decides wins.
`openbgi --detect GAME` prints all three.

1. **Product name.** Most boot programs from 1.529 on compare the
   result of "80 E8" (`sys.get_product_name`) with a literal and quit
   when it differs. That literal is the product name. If the games
   table has it with one profile, that profile is used. An unknown name
   is still what "80 E8" returns afterwards.
2. **Hash.** FNV-1a (64 bits) over `ipl._bp`, then the programs of
   `sysprg.arc` in order of their lower-cased names; each contributes
   its name, size and DSC-decoded bytes. The launcher records the hash
   of every game it starts. 1.00 and 1.08 have no product name: the
   games table knows their three games by this hash.
3. **Opcodes.** The programs are read as the disassembler reads them,
   and every build is scored: opcodes it lacks, arguments it would
   reject ("90 38", "91 38", "91 9A", "C0 1F" constants), the 1.667
   jump encoding. The closest build lacks the fewest and, among those,
   has the fewest opcodes the programs never use.

Step 3 is a heuristic. Of 31 games at hand it finds the exact profile
for 16 and the neighbouring one for 10. Add a game's product name or
hash to the table when it is wrong.

## Changes between versions

| Build | Change |
|---|---|
| 1.00 | The oldest build at hand. A program's header word at 0x0C holds two 16-bit sizes, the code part and the data part (0 from 1.08 on). Its handlers tell the scheduler 1 (the thread ends), 3 (restart) and 4 (quit); 1.08 has the later numbers, which OpenBGI's handlers use for every build. `6F` formats a text without a conversion. The background takes 0x7FFF (black) and 0x7FFE (white) where 1.08 on take 0x7000 and 0x7001. The icon selection leaves its choice under the click's x and y; 1.08 on leave it on top |
| 1.08 | A window is still sized in 32-pixel cells only (1 .. 32 across, 1 .. 24 down), as in 1.00; OpenBGI takes the later rule from 1.29 on. `90 1F` sets the matte colour that pictures loaded into 32-bit bitmaps were laid on; 1.29 has it at `90 0F` |
| 1.29 | `6F` takes the letter right behind the `%` (`d x X c s`), or a `.` and two characters for a number (`%.2d`); eight conversions; a format without a conversion writes nothing. `6D` lowers every byte, the second of a two-byte character too. `80 02` takes its limit modulo 0x8000, and a 0 there is a script error. `90 11` knows the pixel modes 0 to 3 only |
| 1.52 | 70 more opcodes (`6E`, `7F`, `92`, the `92` family, 22 of `91`); 12 dropped (`80 38`, `80 98`, `99`, `9C`, `9D`, `80 FE`, `80 FF`, `90 55`, `90 8E`, `90 8F`, `C0 14`, `C0 15`); 18 take or leave something else. `6F` also takes a space (`% 5d`) and formats a text without a conversion; `6D` knows the two-byte characters; `80 02` is 0 for a limit that is not positive ; a bitmap number may be up to 0xFFF (0x3FF up to 1.40) |
| 1.58 | `63`, `80 2D`, `80 2F` and 15 more opcodes; `92 1F` and `A0 13` dropped; 9 take or leave something else. `6F` takes one flag and a width (`%-5d`), and sixteen conversions |
| 1.64 | CompressedBG pictures (1.58 has none) |
| 1.66 | `67`, `FF`; `BGI.hvl`; `6F` takes `0` as a flag (`%05d`); `80 70` takes the size number 12 (0 to 11 before); the boot thread has the id 1 (2 before) |
| 1.69 | `42`, `74`, `75`; 25-bit pointer layout |
| 1.69/438 | Builds 436.2 and 438.1: 1.69/444 without `74`, `75`, `90 53`, `90 7A`, `90 91`, `90 B7`, `91 B8`, `91 BA`, and with the effect modes 0 to 7 only. Build 436.2 has no `80 ED..EF` either |
| 1.69/451 | The `81` family begins (`81 10`, `81 1F`); `80 39`, `80 6E`, `90 F4..F6`, `91 F0..F2`, `B0 03`, `B0 C0` |
| 1.69/461 | 26-bit pointer layout; the edit boxes (`B0 21`, `23`, `28`, `29`), `B0 02`, `80 2B`, `80 E9`, `81 11`, `81 3B`, `81 65`, `90 3A`, `91 1A`, `91 38`, `C0 18`. `B0 03` still gives nothing back |
| 1.69/472 | `43`, `50..54` (64-bit arithmetic), `7E`; `B0 03` tells whether the picture lies on the screen; `80 05`, `81 3A`, `90 07`, `90 F7`, `91 37`, `91 F4..F6`, `92 37`, `B0 1C`, `B0 C2` |
| 1.69/476 | Builds 476.5, 480 and 482: `47`, `77`, `80 27`, `80 53`, `90 36`, `91 16`, `91 36`, `91 F3`, `92 14`, `92 15`, `92 1A`, `C0 1F`; `92 37` dropped. Everything else as 1.492, but the global flags (`80 89..8B`) still raise script errors where the builds from 1.69/484 on give codes |
| 1.69/484 | Builds 484.3 and 486: the opcodes of 1.492 without `81 60`, `90 82`, `91 3E`, `91 3F`, `91 97`, `91 9B`, `91 F7`, `B0 C3`, `C0 29`. The last builds that blend every pixel of a sprite into the picture, also an opaque one: the weight is (alpha >> 1) / 128, so white comes out as `FD FD FD`. The builds 1.66 to 1.69/482 do the same. 1.492 on, and the builds before 1.66, copy a pixel of alpha `FE` or `FF` as it is |
| 1.492 | `47` (a * b / c), `81 3F` (path of the engine's program: [program_file.md](program_file.md)). Both come and go with the release, not with the version: `47` is in 1.69/482, both are in 1.492.1, in one of the two builds of 1.501 and in 1.530.4 (English releases), and in no other build up to 1.535. `77` is there from the first build of this profile on (1.69 build 476) |
| 1.494 | Scenario container; movies from archives (`92 F0`, `92 F2`); word wrap |
| 1.501 | `66`, `80 06`, `80 07`, `80 EA`, `81 0A`, `91 1D`, `91 55`, `A0 23`. `91 1D` has the modes 0 to 2 only (0 to 4 from 1.521 on) |
| 1.521 | `81` gets 11 opcodes (`0B..0F`, `14`, `1E`, `30`, `63`, `64`, `F2`); 23 more in `90`, `91`, `92` and `B0`; `80 3A` gives its result; what the row of 1.529 names, as far as not seen to differ |
| 1.529 | `81 31`, `81 E9` and 9 more opcodes; `91 70` takes six values (five in 1.521); priorities 0 .. 0xFFFF; second database layout; the gap of proportionally placed text is the same for every glyph (`91 99`, from 1.521) |
| 1.535 | The `D0` family (13 of its opcodes are in 1.530.4 already); `91 7B` takes five arguments (four before, six from 1.547); dynamic blocks from pools; clock can stop while inactive (`81 68`) |
| 1.547 | Kept script errors (`81 6A`, `81 6B`); a game's own pad keys (`81 1B`) |
| 1.573 | `BURIKO ARC20` archives; CompressedBG version 2; `44`, `76`; the clock ignores jumps |
| 1.588 | `64`, `65`, `E0`; `76` dropped; `D0 1C..1F` replaced; `60` copies overlapping ranges as if through a buffer (from build 1.584); a search through the folders (`80 24`, `80 25`) enters every folder beside the pattern's file part, where the builds before enter the folders the pattern matches (from build 1.584) |
| 1.599 | Borrower threads (`81 44`); a block of no bytes (`70`, `80 20`) is a script error |
| 1.610 | `80 9E`, `81 04`, `81 2F`, `81 36`, `81 37`, `81 6D..6F`, `90 CA`, `91 03`, `91 06`, `91 0B`, `92 97`; database "BURIKO GDB 3.00". `80 8B` gives 1 for a set flag (before: the flag's bit in its byte) |
| 1.614 | Build 1.614.1: 1.616 without `90 C2`, and with the monochrome tint of the builds before it |
| 1.616 | `80 EC..EF` dropped; `81 07`, `81 16`, `81 17`, `90 C2`, `90 CC`, `90 CD`; ten more `D0` opcodes. `90 13` fills a gray bitmap with the low byte of the colour (before, a gray bitmap takes no colour) |
| 1.622 | 27 more opcodes (`81 D0..D5`, `90 CE`, `92 9B`, `C0 1A`, `C0 1B`, 17 of `D0`). Of these only `C0 1A` and `C0 1B` have a handler here before 1.636. `90 15` writes the number of bytes it copied through its second operand, which was dropped before |
| 1.636 | `56..5F` (not 5C); 20 more `D0` opcodes; `80 EC..EE` return as plug-in DLL calls; `6F` takes a width without a flag (`%5d`), `%f` (a 16.16 fixed-point number) and any number of conversions, and a `%c` of the value 0 adds nothing |
| 1.640 | `81 B9`, `90 CF`, `92 1B`, `92 31`; `66` finds whole characters only. `90 11` refuses a bitmap of no width or height |
| 1.644 | `55`, `91 00`, `91 09`, `92 99`. `91 99` takes 0 (refused before). `91 F2` gives 4 for a bitmap with no texture (1 before) |
| 1.647 | `80 9F`, `81 48`; `80 B0..B6` are locks by handle; two more text functions (`91 9A` up to 0x80000005). The string instructions are those of 1.640 |
| 1.647.2 | `81 00`; `E0 90`, `92`, `94`, `96`; `67` with nothing to look for is a script error; `6D` lower-cases the full-width letters too (this build only) |
| 1.651 | Build 1.651.9: 1.653 without `D0 71` and `D0 7B`, with the arithmetic of the builds before it (it rounds; `44` sums in single precision) |
| 1.653 | `E0` family table; every string is judged by its bytes; `.bss` files; `6F` counts a width and a precision in characters, and its `%c` takes a UTF-16 unit; `6C` finds no kinsoku character in a Shift-JIS string; `6B` with its target as the second part is a script error, and so is a search through the folders (`80 24`, `80 25`) for a pattern without a folder part (all from build 1.652); `91 F4..F6` dropped |
| 1.654, 1.662 | `45`; `46`, `47` (another meaning than in 1.492) |
| 1.656 | `92 94`, `92 95`, `B0 C8`. `81 20` gives the length of the converted text (1 before) |
| 1.659.8 | Builds 1.659.8 and 1.660: 1.659 with four more types of gradient in `90 1B`: 2 and 3 blur down the columns, 4 and 5 along the rows and then down the columns; an even type pads with black, an odd one repeats the edge. Type 6 and above stay a script error. `90 46` keeps its two types. 1.660 adds `81 34` |
| 1.667 | Seventeen combined base instructions (`0F 12 18..1F 2C..2F 3B 3C 73`); `7F` family; the conditional jump `15` can carry its target; the `%c` of `6F` gives the low byte of its value again, a 0 included (from build 1.665) |
| 1.678 | Eleven more combined base instructions (`03 0D 0E 13 36 37`, `E3..E7`); 28-bit pointer layout with six pools; sixteen picture sizes; a division by zero gives 0x80000000 (`53`: 0x8000000000000000; in the builds before, `53` and `54` by zero are script errors, and `54` still is); a space in proportional text is as wide as the font makes it; 31 new family opcodes, six dropped; `09` stores and leaves nothing on the stack; `90 9A` gives a value |
| 1.685 | A 64-bit program. Twenty more combined base instructions (`3E 3F`, `E2`, `E8..FB` without `EB F3 F6`); `91 BC`, `91 BD`, `92 0F`, `D0 C0..C8` without `C3`; `53` of the smallest number by -1 is a script error (the number itself in every build before) |

Rules that follow:

- The base set `00..7E` only grows from 1.29 to 1.662. 1.667 is the
  first break and has a version switch in the VM core.
- 1.685 puts base instructions above the families (`E2..FB`). The
  byte of OpenBGI's own family is therefore a property of the
  generation (`Engine_ObgiByte`): `C8` in all of them.
- A reused number needs a per-generation handler entry: `80 63` (from
  1.69), `80 EC..EE` (from 1.636), `47`.
- Opcodes whose arguments changed have one handler per variant, for
  example `90 10`, `90 5A`, `80 80`, `91 38`, `91 7B`, `80 25`, `15`,
  `80 3A`, `09`.
- Removed opcodes: `80 63` (1.64), `90 8A..8D`, `91 8F` (1.66),
  `92 37` (1.492), `47`, `81 3F` (1.494), `76`, `D0 1C..1F` (1.588),
  `80 EC..EF` (1.616), `91 F4..F6` (1.653).

## The effect modes of the first builds

The first builds have fewer of the effect modes 0 to 9. A mode a build
has not ends the script with "An invalid effect mode [ n ] was
specified", in `90 18`, `90 56` and every other opcode that takes one.

| Builds | Modes | Numbered otherwise |
|---|---|---|
| 1.29 | 0 to 3 | 3 is the dim (later 5) |
| 1.52 | 0 to 4 | 3 is the multiply (later 4), 4 the dim (later 5) |
| 1.58 to 1.64 | 0 to 5 | |
| 1.66, 1.69/438 | 0 to 7 | |
| 1.69/444 on | 0 to 9 | |

- Neither 1.29 nor 1.52 has the subtraction.

## Modes that do not go together

`90 18` with a source and a target of modes that do not go together (a
gray source onto a 32-bit target) ends the script up to 1.636: "the
pixel modes differ". From 1.640 on nothing is drawn and it is no error.

## The scaled copy by build

`90 1C` and the other users of the smooth scaled copy
(`Blit_ScaleTo`) count in four ways. `Blit_SetScale` chooses.

| Builds | Places and steps | Fraction of a place |
|---|---|---|
| up to 1.501 | Cut to whole numbers | 7 bits |
| 1.521 to 1.622 | Rounded to the nearest | 7 bits |
| 1.636 to 1.651 | Rounded | 4 bits |
| 1.652 on | Cut | 4 bits |

- Build 1.651.9 is the last that rounds: the profile 1.651.

## The turned copy by build

`90 1D` and the turned background (type 10) turn about another middle
from 1.636 on. `Blit_SetTurn` chooses.

| Builds | Middle of the destination | Source point |
|---|---|---|
| up to 1.622 | `(w - 1) / 2`, `(h - 1) / 2` | As given |
| 1.636 on | `w / 2`, `h / 2` | Half a pixel further in x and y |

- At its own size and without a turn the picture stays in place either
  way. Turned by a half turn it moves one pixel right and down in the
  later builds; a row and a column of the destination stay empty.
- The builds that round the scaled copy's places (1.521 to 1.651) round
  the six of the turned copy too. In 1.521 to 1.622 the row step in y
  is cut: with it rounded, two pixels of a small picture turned by 45
  degrees come from the neighbouring source pixel.

## The blur by build

`90 1B`, the gradient background (`90 46`) and the effector's blur
average a window of `2 * level + 1` pixels along a row. `Blit_SetBlur`
chooses the arithmetic.

| Builds | The bytes in the sum | The average |
|---|---|---|
| up to 1.622 | Shifted down by 0, 1 or 2 bits as the window grows | `sum * (0x10003 / n) >> 16`, shifted back up |
| 1.636 on | Always shifted down by 1 bit | `sum * q >> 15` with `q = 65536 / n` rounded up |

- In the later builds a window over one colour gives that colour. In
  the earlier ones it gives a little less (`7F` for `80` at level 3).

## The displacement by build

`90 1A` without a level (level 256, smooth) halves the vector up to
1.622: a place has a fraction of 3 bits. From 1.636 on the vector is
taken whole: 4 bits (`Blit_SetDisplace`). At a level below 256 the
builds agree.

## `91 13` by build

- The place a pixel is taken from is worked out from the pixel's offsets
  from the centre with x and y exchanged: the place for (x, y) is the
  formula's for (y, x). OpenBGI had them straight.
- The map is empty (no pixel moves) when the cosine of the angle is
  zero or below: from a quarter turn to three quarters.
- A vector that does not fit 16 bits is held to the ends. The builds
  1.521 to 1.573 do not do that (`Vec_SetCut`): they make the place a
  64-bit whole number, keep its low 32 bits, and keep the low 16 bits
  of the vector. It shows at three quarters of a turn, where the
  places are far outside.
- The builds 1.521 to 1.651 hold the angle in single precision
  (`Vec_SetSingle`). A quarter turn is then a little more than a right
  angle and gives the empty map; three quarters give a cosine a little
  above zero and a map that is not empty.
- Checked on a square map with the centre in its middle only. Which of
  width and height, and which of the two centre values, goes with which
  offset is not known for other maps.

## The blends of the later builds

Some blends give a pixel one step apart from what the earlier builds give.
`Blit_SetArithmetic` says which builds' arithmetic the blitters use; the
blits are in `src/gfx/blit_later.c` and their rows in
`src/gfx/blit_rows.c`. The formulas come from the routines of 1.685.3
where the table says "read", and from single pixels the builds were
asked for by the probe otherwise; a fitted one holds as far as those
pixels go.

| From | Blend | The later builds | Before |
|---|---|---|---|
| 1.599 to 1.622 only | Half size (`90 C3`) | The mean of the four pixels, rounded down | The rounded-up mean of the rows, then of the columns |
| 1.521 | The multiply (effect 4) from a picture without alpha onto one with alpha | The colours as onto a picture without alpha; the target keeps its alpha (`Blit_SetMulOntoAlpha`) | Up to 1.501: nothing is drawn |
| 1.521 to 1.651 | `48`, `49` | The angle and the sine are held in single precision, then cut: 30 degrees give 0x8000 and the cosine of 60 degrees 0x7fff | Double precision: 0x7fff and 0x8000 |
| 1.521 to 1.651 | `90 1D`: the six numbers of the turned copy | The two starts are rounded, the four steps are cut | Before and after: all cut |
| 1.636 | Pairs of pixels | The routines take the pixels two at a time; the last pixel of an odd row has code of its own, and it can round another way. Read from the 1.685.3 routines: two pictures with alpha (effects 0 and 1) are blended in single precision in the pairs (`OverPair`) and in whole numbers in the last pixel. The originals multiply by the processor's approximate reciprocal there (RCPPS), whose last bits differ from processor to processor; OpenBGI divides exactly, so some pixels are one step from the originals of one machine or another; the erase onto a picture with alpha keeps the whole product only in the last pixel; the add passes over an alpha below 2 only in the last pixel | Up to 1.622 a pair and the last pixel agree in every test |
| 1.636 | `90 1A` to the nearest pixel (amount 0) at a level | `(v * level + 8) >> 12` (read from the 1.685.3 routine: the constant is 8) | `(v * level + 0x800) >> 12` |
| 1.29 | Dim (effect 3 of this build's scripts) at the level 0 | No copy: the routines run with the level 0, which blends by the alpha; from a picture without alpha onto one with alpha nothing is drawn (read from the 1.29 routine) | 1.52 on: the level 0 is a copy |
| 1.29 | `90 1D`, `90 1E` | The two gray instructions: `90 1D` (target, source) makes the gray picture of a bitmap, `90 1E` (bitmap) inverts a gray bitmap and leaves 1, or 0 when there is none or it is not gray. They are what `92 18` and `92 19` are later (read from the 1.29 handlers) | 1.52 on: the turned copy and the copy of a part |
| up to 1.52 | `90 18`, `90 19` at a place where nothing of the source meets the target | An error: "The specified output coordinates [ x , y ] fall outside destination bitmap [ n ]" (read from the handlers of 1.29 and 1.52; 1.64 has no such message) | 1.58 on: nothing is drawn, and it is no error |
| 1.52 to 1.64 | `90 56`, `90 57` with a slot that holds no bitmap | No error: the handlers know one error, the bad handle (read from the 1.64 handlers) | 1.66 on: "The specified bitmap [ n ] is invalid" |
| up to 1.52 | The multiply from a picture with alpha | Nothing is drawn: the routine has no case for it (read from the 1.52 routine) | 1.58 on: drawn |
| 1.58 to 1.64 | The multiply from a picture with alpha onto one without | With `c = alpha * level >> 8`: `d + (((s * d >> 8) - d) * c >> 8)` (read from the 1.64 routine) | 1.66 on: the 7-bit weight |
| 1.66 | Dim (effect 5) at the level 256 | The target is set to 0, whatever the two pictures are (read from the 1.66 routine; `Blit_SetDimClears`) | Every other build: the plain rule |
| 1.614 | The copy from a picture with alpha onto one without (also the dim at the level 0) | `s * k >> 7` with `k = alpha >> 1`, and 128 for 127: an opaque pixel keeps its colour | Up to 1.610: 127, so an opaque pixel loses a step |
| up to 1.64 | The add from a picture with alpha onto one with alpha (effect 2) | `c += s * a * level >> 16`, alpha `+= a * level >> 8` (`Early_AddAlpha`) | 1.66 on: the weight is 7 bits, `w = (a >> 1) * level >> 8` |
| 1.58 to 1.64 | The add and the subtract from a picture with alpha onto one without (effects 2, 3) | `c += s * (a * level >> 8) >> 8` | Before and after: the 7-bit weight |
| 1.614 | The add onto a picture with alpha: the alpha | `+= a * (level >> 1) >> 7`; a source alpha of 1 adds nothing | `+= 2 * w` |
| 1.614 | Two pictures with alpha, plain (effect 0) and at a level (effect 1) | The alphas in 16 bits: `sa = a * inv`, `t = (65536 - sa) * d.a >> 8`, alpha `(sa + t) >> 8`, colour `(s * (sa << 8) / ra + d * (t << 8) / ra) >> 8`; an opaque source at full level is copied (`Later_OverAlphaLevel`) | 8-bit alphas |
| 1.636 | `90 1B`, types 0 to 3, with the picture itself as the target | One running sum: the pixel that goes out of the window is read from the picture, where it is already blurred. With the edge repeated (types 1 and 3) the two ends of a line are taken once, before anything is written (read from the 1.685.3 routine) | The window of the untouched picture |
| 1.659.8 | `91 66` | Takes the gradient types 0 to 5 | 0 and 1 |
| 1.614 | The blend at a level between two pictures with alpha (effect 1), first reading: replaced by the row above | The source's alpha is `(a * inv + 1) >> 8`; its weight is `sa * 255 / ra`; the destination's weight is held to 255. A source that scales to an alpha of 0 still takes one step from the destination | The colour bytes carry into the scaled alpha; both weights are `x * 256 / ra` |
| 1.614 | Overlay and hard light at a level, no alpha | The weight `level >> 1` on every colour byte | At an odd level the blue and green bytes get a weight with its top bit set |
| 1.616 | The monochrome tint (filter kind 2, `91 1D` mode 2) | `s + ((t - s) * (level >> 1) >> 7)` with `t = gray * colour >> 8` | A table of what each luminance adds, added to `s * inv >> 8` |
| 1.636 | The tint (filter kind 0, effect `C1`) | `s + ((colour - s) * level >> 8)` | `(s * inv >> 8) + (colour * level >> 8)` |
| 1.636 | Overlay and hard light, no alpha | The curve, read from the 1.685.3 routine: above 127 `2 * (s + d) - 255 - (s * d >> 7)`, else `s * d >> 7`. White on middle gray gives 256. At a level: `d + ((ov - d) * level >> 8)` | Before 1.636: `255 - ((256 - s) * (256 - d) >> 7)` above 127; the weight is `level >> 1` of 128 |
| 1.636 | Overlay and hard light from a picture with alpha | The same curve, then `d + ((ov - d) * (alpha * level >> 4) >> 12)`: the weight is a table of 12 bits by alpha | The weight is `(alpha >> 1) * level >> 8` of 128 |
| 1.636 | Screen from a picture with alpha | `s' = s * w >> 8` with `w = alpha * level >> 8`, then `d + s' - (d * s' >> 8)` | `s' = s * w >> 7` with `w = (alpha >> 1) * level >> 8` |
| 1.614 | Dim from a picture with alpha onto one without | Read from the 1.685.3 routine: `d + ((s' - d) * k >> 7)` with `s' = s * inv >> 8` and `k = a >> 1`, but 128 for 127 (a table). An alpha below 2 draws nothing | Up to 1.610 the same without the 128 |
| 1.636 | The erase of an alpha (effect 7 into a picture with alpha) | `d.a * (0x10000 - a * level) >> 16` | `d.a * (0x100 - (a * level >> 8)) >> 8` |

- The build 1.614.1 has the overlay of 1.616 and still the old
  monochrome tint: the profile 1.614.
- These blends have fast rows of their own ([testing.md](testing.md#the-blitters-fast-rows)).
  Still one pixel at a time: the add and subtract of the builds up to
  1.64 (`Early_AddAlpha`), the multiply onto a picture with alpha, the
  multiply of 1.58 to 1.64, the erase of an alpha, and the alpha that
  the add leaves from 1.614 on.

## 1.29: the instructions under other numbers

1.29 (Purism Egoist) has many instructions under other numbers than
1.58, and a few in a form of its own. Each was read from the 1.29
handler and its routines, and matched with the handler of the later
build. The table of a profile holds the handler of the later number
(`ops_*.c`, the rows `GEN_1_29, GEN_1_29`). The disassembler and the
compilers know the 1.29 names (`src/asm/opnames.c`).

| 1.29 | Is | Later |
|---|---|---|
| `80 1A` | `key_trigger` | `80 1D` |
| `80 1B` | `input_poll`, with the left and right mouse buttons only | `80 1A` |
| `80 1C` | `mouse_move` | `80 1F` |
| `80 62` | `set_cursor_shape` | `80 66` (1.58), `80 67` |
| `80 6C` | `set_style_toggle`: F5 and Alt+Enter switch the screen (f 1) or not. 1.29 has no drag and drop and no list of keys | Like `80 62` with the list {F5} |
| `80 98`, `99`, `9C`, `9D` | The string tables: `strtab_clear`, `strtab_count`, `strtab_add`, `strtab_get` | `80 D8`, `D9`, `DC`, `DD` |
| `80 F7` | `check_com` (DirectSound 8) | `80 FE` |
| `80 FC` | `get_launcher_mode` | `80 FD` |
| `80 FE`, `80 FF` | The yes / no box and the notice box | `B0 81`, `B0 80` |
| `90 19` | `bmp_blit_mask` without the curve: 1.29's curve is the later one's 2 (`v = (gray << 2) + 0x100 - 5 * level`, read from its MMX loop) | `90 19` |
| `90 1A`, `90 1B` | `text`, `text_ex` | `92 1C`, `92 1D` |
| `90 1C` | `resample` | `91 1C` |
| `90 1D`, `90 1E` | `to_gray`, `invert_gray` | `92 18`, `92 19` |
| `90 43` | `bg_blend` without the curve: the wipe of curve 2 | `90 43` |
| `90 48` | `bg_show` | `90 4C` |
| `90 55`, `90 56` | `sprite_set`, `sprite_set_blend` | `90 56`, `90 58` |
| `90 8B` | `window_set_punch` with a third value: the level the items are cut out at (later always 1) | `90 8B` (1.58), `90 87` |
| `90 8C`, `90 8F` | `window_clear`, `window_get_cursor` | `91 8E`, `91 8F` (1.58) |
| `90 8E` | Draws a bitmap into the window's text layer (1.00 and 1.08: `90 8D`) | `91 8D` (1.58) |
| `90 9A` | The place of the cursor picture, one value: 0 the bottom right corner of the text area, else after the text | `90 9A` takes a mode and a place |
| `91 98` | `set_rich_params` without the character pitch (4 values) | `91 98` |
| `A0 12` .. `A0 15` | `bgm_pause`, `bgm_position`, `bgm_fade_volume`, `bgm_pan` | `A0 14` .. `A0 17` |
| `C0 10`, `C0 14`, `C0 15` | The particles of type A: `ptcl_group_a`, `ptcl_bitmap_a`, `ptcl_param_a`. 1.29 has no type B | `C0 20`, `C0 24`, `C0 25` |

- `80 18` and `80 19` of 1.29 make the layer key as `(prio << 24) |
  0xffffff`, the later builds as `(prio << 20) | 0xfffff`. OpenBGI uses
  the later key for every build: the order of the layers is the same for
  the priorities scripts give.
- `14` (`jmp`) to the address 0 is no error up to 1.52.
- A name of a later build that lands on a number 1.29 has in another
  form (`gfx0.bmp_stretch` is `90 1C` there) is reported as not defined
  by `bpasm` and `bpc`.

## 1.00 and 1.08: the instructions under other numbers

1.00 (Platinum Wind, Sayorana Etranger) and 1.08 (Lamb) were read the
same way as 1.29: each handler, and its routines, matched with the
handler of a later build. The rows `GEN_1_00, GEN_1_08` in `ops_*.c`
give the later handler. `kOther` in `src/core/version.c` keeps the
later form away from a number these builds have in another form.

| 1.00 / 1.08 | Is | Later |
|---|---|---|
| `79`, `7A` (1.00) | The text or the number in a box, under "Assertion", without the thread's context | `79`, `7A` |
| `7C` | The debugging overlay on or off (threads over the screen, F11 for their positions). OpenBGI draws none | - |
| `80 11` (1.00) | The skip held on without a key | `80 15` |
| `80 18`, `80 19` | `input_layer_push`, `pop` without the input swallow | `80 18`, `80 19` |
| `80 3F` (1.00) | Sets the install paths, then searches for the disc and asks for it until found or abandoned | - |
| `80 4C` (1.00) | `get_thread_id` | `80 46` |
| `80 59` | Adds to the thread's timer instead of setting it | - |
| `80 7C` .. `80 7F` (1.08) | The edit box | `B0 20`, `B0 24`, `B0 26`, `B0 27` |
| `80 94`, `80 95` | The message history: as later | `80 94`, `80 95` |
| `80 98`, `99`, `9C`, `9D` | The string tables, as 1.29 | `80 D8`, `D9`, `DC`, `DD` |
| `80 FF` | The notice box | `B0 80` |
| `90 17` (1.00) | `bmp_info`: an empty slot is a script error | `90 16` |
| `90 1F` | The matte colour of the loaded pictures | `90 0F` |
| `90 44` | `bg_show` | `90 4C` |
| `90 8D` | Draws a bitmap into the window's text layer (1.29: `90 8E`) | `91 8D` (1.58), `92 8D` |
| `90 8E` | `window_get_cursor` | `91 8F` (1.58) |
| `90 8F` (1.08) | `window_set_punch` | `90 8B` (1.58) |
| `90 90` | `text_out` without the rich text | `90 90` |
| `90 9A` | The place of the cursor picture: 0 the bottom right corner of the text area, else after the text (1.29 too) | `90 9A` takes a mode and a place |
| `90 B1` (1.00) | Draws the icons without waiting | `90 B4` |
| `90 F1` | Stops the movie without repainting | `90 F1` |
| `A0 21` (1.08) | Frees a sound effect; only the slots 0 .. 31 | `A0 22` |
| `B0 00` .. `B0 12` (1.08) | The child windows | `B0 10` .. `B0 22` (1.29) |

- Where 1.00 and 1.08 have an instruction in the form 1.29 has (`80 1A`,
  `80 1B`, `80 62`, `80 6C`, `90 43`, `90 55`, `90 8C` and more), they
  run 1.29's handler.
- A group of 1.00 and 1.08 only lists its objects; an object has no
  owner. `90 51` and `90 81` delete an object that is in a group, and
  `90 D0` makes a knob for one, where the later builds give a script
  error. `90 E8` takes an object that is in another group: OpenBGI moves
  it, the original lists it in both.
- A move or fade of 1.00 (`90 20` and its kin) runs to its end when its
  object is deleted meanwhile; it changes nothing more. 1.08 on stop
  with a script error.
- The installer's instructions of the launcher program (`80 F0`, `F1`,
  `F2`, `F8` of 1.00; `80 F2`, `F8` of 1.08) take other operands than
  the later ones and have no handler. Only `launcher._bp` holds them;
  it runs when the engine starts as the disc's launcher.
- `6F` of 1.00 pops every argument as a pointer, so a number prints as
  an address there. OpenBGI prints the number.
- The disassembler and the compilers use the later names
  (`src/asm/opnames.c` has no 1.00 or 1.08 names yet).
- The boot areas of 1.00 are smaller (stack 0x2000, code and data
  0x10000). OpenBGI gives 1.00 and 1.08 the larger areas of 1.29.

## Not implemented, or placeholders

`openbgi --list-missing GAME` prints the opcodes of a game's profile
that have no handler.

| Opcode | State |
|---|---|
| 1.00 | 18 opcodes have no handler: `80 12`, `13`, `31`, `38`, `39`, `54`, `B4`, the installer's `80 F0`, `F1`, `F2`, `F8`, and `90 04`, `70`, `71`, `74` .. `77`. No program of the two games uses them, `launcher._bp` aside |
| 1.08 | 12 opcodes have no handler: `80 38`, `80 FE`, the installer's `80 F2`, `F8`, `90 04`, `70`, `71`, `74` .. `77` and `B0 10`. No program of Lamb uses them, `launcher._bp` aside |
| 1.29 | 2 opcodes have no handler: `80 38` and `90 66`. No program of Purism Egoist holds them |
| 1.52 | 11 opcodes have no handler. 10 take or leave something else than in 1.58 (`80 62`, `80 F7`, `91 98`, `92 1C 1D 1E 1F`, `A0 12 14 15`); `A0 13` is in no later build |
| `81 B0`, `81 B7` (1.573 on) | Missing; used by `recoveryrip._bp` of one game |
| `5D`, `80 26`, `81 2C`, `81 2D`, `81 39`, `81 B8`, `81 E0`, `91 0A`, `91 69`, `91 BB`, `92 94`, `92 95`, `92 F6`, `C0 06` | Missing; system programs of some games from 1.573 on hold them |
| `90 5D` (1.588 on) | The 3-D sprite: rotations are ignored |
| `B0 8C` (1.610 on) | The list-selection dialog answers "cancelled" |
| `81 6C` (1.669) | The renderer's output size is stored only |
| `91 F0..F7`, `92 F2..F5` | Video textures: frames decode, no player ([bfmovie.md](bfmovie.md)) |
| `80 EC..EE` (1.636 on) | Plug-in DLLs: answered as "no such plug-in" |
| `77` (1.678 on) | The debugging window's counters read 0. No handler in the older generations |
| `91 0A` (1.678 on) | A switch of the picture routines: answered, nothing changes. No handler in the older generations |
| 1.678, 1.685 | 202 and 213 opcodes have no handler. The programs of Subarashiki Hibi 15th (1.685) use none of them |
| `91 99` with 0 (1.667 on) | The original then places a glyph by the font's own widths. Here the glyphs get no gap |
| UTF-8 strings without `81 00` (1.653 on) | The original reads a UTF-8 string as UTF-8 in either mode. Here only after `81 00` or `obgi.text_encoding(1)` |

## Text: two rules by version

| Rule | Up to | From |
|---|---|---|
| Gap of a proportionally placed glyph (rich layout and its measure) | 1.494: by the glyph's ink width, wide for a narrow glyph (`Font_GapFor2`) | 1.529: glyph cell width divided by the divisor of `91 99`. The divisor is 6 until a program sets another (`Text_PropGap`) |
| Width of a space in proportional text | 1.669: half the font size | 1.678: the font's own advance of the space |
| Encoding of a string | 1.640: Shift-JIS | 1.653: judged by its bytes for every string (`TextSniff`). No byte above 0x7F: single bytes. Well-formed UTF-8: UTF-8. Else Shift-JIS |

- A glyph's advance in proportional text is its ink width, plus the
  gap, plus the character pitch. Half the gap lies before the ink.
- The engines 1.529 to 1.662 were not read for the gap rule beyond
  1.529 itself. 1.667 and 1.685 were read.
- The space rule was read in 1.685 only. 1.678 gets it because it runs
  as 1.685 in everything not seen to differ. Earlier builds may have it.
- OpenBGI judges a string from the character it is reading, not from
  the string's start. The result differs only for a string that mixes
  both encodings.

The full list of opcodes by version: [opcodes.md](opcodes.md).

## The combined base instructions

From 1.667 on the compiler folds common sequences of base instructions
into one instruction. The programs of 1.685 are made mostly of these.
The handlers are in `src/vm/ops_super.c`.

Operands, in the order they follow the opcode:

| Operand | Bytes | Meaning |
|---|---|---|
| L | 2 | A local reference: bits 0..13 the offset below the frame pointer, bits 14..15 the size code |
| n | 2 | A local offset |
| u | 2 | An offset added to a pointer |
| h | 2 | A signed number |
| s | 1 or more | A number as signed LEB128 |
| x | 1 or more | The same with a size code in bits 0..1; the number is the rest |
| w | 4 | An address or a number |
| r | 2 | A code target, counted from the instruction's own offset |
| b | 1 | A byte |

A size code of 2 is a 32-bit element, 1 a signed 16-bit one, any other
a signed byte. "local" is the value of the local that L names.

| Code | Name | Operands | Stack | Does |
|---|---|---|---|---|
| `0F` | `store_local` | L | v -> | local = v |
| `12` | `add_fp` | s | | Frame pointer += s: room for a function's locals |
| `15` | `jcc` | b, r when b has bit 3 | v -> | Jump when v meets condition b & 7. Without bit 3 the target is popped first, as before 1.667 |
| `18` | `load_abs` | w | -> v | The variable at address w (bits 0..29; size code in bits 30..31) |
| `19` | `push_local` | L | -> v | local |
| `1A` | `push_local_add` | L s | -> v | local + s |
| `1B` | `push_local_index` | L s | v -> v | local * s + v |
| `1C` | `push_local_shl` | L b | -> v | local << b; >> -b with the sign when b is negative |
| `1D` | `mul_local` | L | v -> v | local * v |
| `1E` | `div_local` | L | v -> v | v / local |
| `1F` | `load_rel` | x | ptr -> v | The element at ptr + x |
| `2C` | `add_imm` | s | v -> v | v + s |
| `2D` | `mul_imm` | s | v -> v | v * s |
| `2E` | `muladd_imm` | s | b, a -> v | a * s + b |
| `2F` | `div_imm` | s | v -> v | v / s |
| `3B` | `jcmp` | b r | a, b -> | Compare a with b, jump |
| `3C` | `shift_imm` | b | v -> v | v << b; >> -b with the sign when b is negative |
| `03` | `push_n` | count, values | -> values | Push count + 1 numbers (s each) |
| `0D` | `store_imm` | x | ptr -> | The element at ptr = x |
| `0E` | `set_local` | n x | | The local at n = x |
| `13` | `jmp_rel` | r | | Jump |
| `36` | `cmp_imm` | b s | v -> v | The comparison b of v and s |
| `37` | `jcmp_imm` | b r s | a -> | Compare a with s, jump |
| `3E` | `store_op` | b | ptr, a, b -> | The element at ptr = a op b |
| `3F` | `store_op_imm` | b s | ptr, a -> | The element at ptr = a op s |
| `E2` | `store_locals` | count, L each | values -> | Pop into count + 1 locals, the top of the stack into the first |
| `E3` | `push_locals` | count, L each | -> values | Push count + 1 locals in their order |
| `E4` | `load_local_rel` | L x | -> v | The element at local + x |
| `E5` | `load_local_index` | L x | base -> v | The element at base + local * x |
| `E6` | `store_local_add` | L x | ptr -> | The element at ptr = local + x |
| `E7` | `store_local_index` | L x | ptr, v -> | The element at ptr = local * x + v |
| `E8` | `select_local` | L | c, b, a -> | local = c ? b : a |
| `E9` | `store_at_local` | L u | v -> | The element at local + u = v |
| `EA` | `store_imm_at_local` | L u s | | The element at local + u = s |
| `EC` | `copy` | s | dst, src -> | Copy s bytes |
| `ED` | `copy_local` | n s | dst -> | Copy s bytes from the locals at n |
| `EE` | `call_rel` | r | | Call |
| `EF` | `call_abs` | w | | Call the function whose address the variable at w holds |
| `F0` | `set_abs_add` | w L s | | The variable at w = local + s |
| `F1` | `set_local_add` | n L s | | The local at n = local + s |
| `F2` | `set_at_local_add` | n u L s | | The element at (the local at n) + u = local + s |
| `F4` | `set_local_index_abs` | n w L h | | The local at n = w + local * h |
| `F5` | `set_local_index` | n n h L h | | The local at the first n = the local at the second + h + local * h |
| `F7` | `push_at_local_index` | L u h | v -> v | (The element at local + u) * h + v |
| `F8` | `push_index_abs` | w n h | -> v | w + (the local at n) * h |
| `F9` | `push_index` | n h n h | -> v | The local at the first n + h + (the local at the second n) * h |
| `FA` | `load_index_abs` | w L h | -> v | The element at w + local * h |
| `FB` | `load_index_local` | n L h | -> v | The element at (the address of the local at n) + local * h |

- The first block is that of 1.667, the second that of 1.685.
- In `E9`, `EA`, `F0..F7`, `FA` and `FB` the local is read as 32 bits.
  The size code of L is the size of the element read or written.
- Comparisons (`36`, `37`, `3B`, and `3E` / `3F` with bit 5 of their
  byte): 0 `==`, 1 `!=`, 2 `<`, 3 `<=`, 4 `>=`, 5 `>`, 6 `&`, 7 `|`,
  8 both non-zero, 9 either non-zero.
- `37` and `3B` jump when the comparison does not hold. With bit 7 of
  the byte they jump when it holds.
- Operations of `3E` and `3F` (bits 0..4 of the byte; bits 6..7 are
  the size code): 0 `+`, 1 `-`, 2 `*`, 3 `/`, 4 `%`, 5 `&`, 6 `|`,
  7 `^`, 8 `<<`, 9 `>>` without the sign, 10 `>>` with it.
- `03` with bit 7 of the count byte pushes one value of 1, 2, 4 or 8
  bytes (bits 0..1 of the byte), and nothing when a bit of 2..6 is
  set. The assembler writes this form `push_raw`.
- A division by zero gives -1 up to 1.669 and 0x80000000 from 1.678 on.
- `73` of 1.667 has no handler. No program at hand uses it.
