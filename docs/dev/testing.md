# Testing

What checks a change, and how to watch a game without a desktop.

## Checks

| Command | Checks |
|---|---|
| `make test` | The unit tests of `tests/` (one program per area, `obj/<platform>-<arch>/tests/test_*`), and that the launcher's sources compile |
| `make PLATFORM=win32 test` | The same, built with MinGW and run under wine |
| `make check` | Every source compiles with `-pedantic` |
| `make check-core` | The core compiles as strict ISO C99 without any host header, links with `tests/core.c` and runs ([embedding.md](embedding.md)) |
| `make check-lib` | The library exports exactly the functions of `openbgi.h`; `examples/minihost.c` plays a small game with it |
| `make check-libretro` | The core exports exactly libretro's functions and plays a small game in a frontend without a window (`tools/retrofront.c`) |
| `make check-win`, `check-macos`, `check-wasm` | The platform back ends compile against stand-in headers (`tools/win32stub/`, `macstub/`, `wasmstub/`); the macOS one's Objective-C with clang |
| `make test SAN=address` | The unit tests under the address sanitizer |
| `python3 tools/mkchdfix.py obj/<platform>-<arch>/tests/test_chd` | Not a check: makes `tests/chdfix.inc`, the CHD files `tests/chd.c` reads, again with MAME's `chdman` (after the image the test writes changed) |

A change should pass `make test`, `make check`, `make check-core` and
`make check-lib` at least, with no compiler warning.

The unit tests cover: the assembler and the compilers, the codecs
(DSC, CompressedBG, BW sound, BF_Movie), the blitters against
reference pictures, archives, zip and disc images, the file layer,
game detection, fonts and the text engine, the VM's base instructions
and OpenBGI's own, the sound library, input mapping (touch, pad), the
dump and pack tools, the host tables, the Win32 string conversions,
icons, the reader of the shader files, the picture drawn through OpenGL
and through OpenGL ES (compared on Mesa's EGL; skipped where there is
none), the performance display, and the core driven through
`openbgi.h` alone.

## The performance display

`src/sys/perf.c`, `src/include/bgi/perf.h`. The engine measures its own
run and says what it found: as a panel over the picture, and as a line
on standard error every five seconds.

| Turned on by | Where |
|---|---|
| The row "Performance display" of the settings over a game | Hosts that say a surface |
| `"perf": "on"` in the `"launcher"` object of `openbgi.json` | Any host. The row writes it |
| `BGI_PERF=1` in the environment | Any host, for that run |

| Host | Shows |
|---|---|
| One that said a surface | The panel in the screen layer, and the line |
| Any other | The line |

    openbgi: perf: 59.9 fps, 24.1 drawn; frame 16.6 ms, longest 33.4; engine 3.2 ms, longest 12.0, 19 %; memory 182 MB (most 190), bitmaps 64 MB; sound 3 voices, 42 to 58 ms ahead, 0 dropped, 128 starved; disk 1234 KB/s, 14 reads, 3.1 ms

| Figure | Is |
|---|---|
| `fps` | Calls of `OpenBGI_RunFrame` a second: the host's loop |
| `drawn` | Those of them whose picture changed |
| `frame` | From one call's start to the next one's: the mean, and the longest |
| `engine` | From a call's start until the engine has its picture: the mean, the longest, and its share of the time. The screen layer and the host's own drawing come after it and are not in it |
| `memory` | What the process holds, from the host (`OpenBGI_Machine_t.processMemory`), and the most so far. Linux and Android say it. Elsewhere: `not known` |
| `bitmaps` | The pixels of the engine's bitmaps. A part of the memory |
| `voices` | Sounds that play now |
| `ms ahead` | Sound that is mixed and not yet read by the host: the least and the most at a frame's end. Near 0 means the output is about to run dry |
| `dropped` | Sound frames mixed that found no room in the ring |
| `starved` | Sound frames the host asked for and the ring did not have: silence was played. A host that asks for more than it plays (the test host does) shows a large number |
| `disk` | Read from files through the host: the rate, the reads and the time spent in them |

- The panel shows the same figures of the last half second, and two
  graphs: the last 240 frames' periods (green up to a sixtieth of a
  second, yellow up to a thirtieth, red beyond; lines at both), and the
  memory over the last minute.
- The panel is painted twice a second, not with every frame, and only
  that part of the layer is handed over again.
- Its texts are English only.
- An engine that has it off pays one test a frame and one a read.
- A run for a first picture of the launcher's and the settings' own
  engine never have it on.
- The last line of the panel is the engine itself: `OpenBGI 1.0  SIMD
  NEON  threads 1 of 8`. The log has it once, when the display comes on.
- `BGI_PERF=2` adds to the log what had the picture painted again in
  those five seconds, a line each: how often, the object's class and
  priority, the rectangle's size and where it was last. `the whole
  picture` counts the full repaints; `others` what found no room among
  16 lines.
- `BGI_PERF=2` also says where the engine's time went in those five
  seconds, for all passes together and for the longest one:

  | Part | What it is |
  |---|---|
  | `loading` | `LoadFile` on the engine's thread: a file read and unpacked. The count is the files. |
  | `painting` | The compositor painting what changed. The count is the paintings. |
  | `mixing` | The mixer run on the engine's thread. |
  | `waiting for helpers` | The engine's thread waiting for a job of the helper threads. |
  | `the rest` | The programs, text drawn into windows, pictures made from loaded files, everything else. |

- `sound: N frames mixed by the reader` is the sound the host's audio
  thread mixed itself because the engine's thread was busy. 44100
  frames are a second.
- `file cache: N of M MB` is the game's own cache of loaded files. It is
  part of the process's memory and grows until it is full.
- `unpacked files: N of M MB kept, K loads answered from them` is the
  engine's cache in front of `LoadFile` (`--unpack-cache`). M follows
  the machine's memory.
- `tests/perf.c` runs it on clocks the test moves.

## The blitters' fast rows

`src/gfx/blit_rows.c`, `src/gfx/blit_rows.inc`, `src/gfx/blit_simd.h`,
`src/gfx/blit_rows_avx2.c`, `src/gfx/blit_sample.h`. The rows of the commonest blits exist in
word lanes, and four pixels at a time with the processor's vector
instructions. An x86 build has them a third time, eight pixels at a
time, for processors with AVX2.

| Build | Fast rows |
|---|---|
| x86, 64-bit | SSE2; AVX2 on a processor that has it |
| x86, 32-bit | The same. None when built with `X86_SSE2=0` ([building.md](building.md)) |
| ARM, 64-bit | NEON |
| ARM, 32-bit | NEON when the compiler has it on (Android's has) |
| The browser, anything else | None |

The build decides which rows exist. The engine chooses among them when
it starts (`BlitRows_Choose`, called by `Engine_CreateCore`):

| Setting | Rows |
|---|---|
| Nothing | The widest the processor runs |
| `BGI_SIMD=NAME` in the environment | Those named: `none`, `sse2`, `neon` or `avx2` |
| `--simd=NAME` on the command line | The same. It wins over the environment |

- AVX2 is used when CPUID says the processor has it and the system
  keeps the 256-bit registers of a thread (`Cpu_HasAvx2`). The first
  comes from the host's `cpuid`. The second is read with `XGETBV`.
- A host without `cpuid` gets the build's rows.
- A name that is not there to run is reported on the standard error
  output. The widest rows are used then.
- The choice holds for the whole program. The blitters know no engine,
  and all engines of a program run on the same processor. An engine
  beside a game's (the settings, a first picture) does not choose.
- Before any engine has chosen, the rows are the build's.

| Row loop | The blit |
|---|---|
| Alpha copy | A picture with alpha onto the screen: sprites, the message window (effect `0x00`) |
| Blend with alpha | The same at a level: a sprite that fades (`0x01`, `0x20`) |
| Blend without alpha | Two pictures without alpha, mixed (`0x01`, `0xF0`) |
| Cross fade | Two pictures with alpha, mixed onto the screen: one sprite turning into another |
| Add with alpha, add without alpha | Light (`0x02`, `0x21`) |
| Subtract | Shade from a picture with alpha (`0x03`, `0x22`) |
| Multiply with alpha, multiply without alpha | (`0x04`, `0x23`) |
| Screen with alpha, screen without alpha | (`0x06`, `0x24`) |
| Dim with alpha, dim without alpha | A picture toward black (`0x05`, `0xC0`) |
| Tint | A picture toward a colour (`0xC1`, the filters) |
| Blend at a level; dim with the alpha kept | The second step of a turned or scaled picture |
| The smooth samples of a line | The first step of a turned or scaled picture: zooms, drifting layers |
| Over with both alphas; the same at a level | A picture with alpha onto another picture with alpha: what is drawn into a sprite's or a window's own picture (`0x00`, `0x01`) |
| Cross fade to; the same with alpha | Two pictures mixed into a third: a sprite between two of its pictures, before it is drawn |
| Gray wipe; gray wipe to | A sprite shown through a gray pattern, onto the screen or into a picture |
| Through gray | A background shown through a gray map (background type 4), parameters 0 to 7 |
| Colour through gray; the same with alpha | A glyph: a colour with a gray picture as its alpha |
| Masked | The rain screen |
| A row of a scaled picture; two rows mixed | The smooth scaled copy: the stretched background (type 9), `90 1C` |
| Overlay: full, at a level, with alpha | Overlay and hard light (`0x08`, `0x09`, `0x26`, `0x27`) |
| Colour added; tint with the alpha kept | Filter kind 1, `91 1D` modes 3 and 4 |
| Toward the picture XOR a colour | Filter kind 3, `91 1D` mode 1 |
| Tint by luminance | Filter kind 2, `91 1D` mode 2 |
| Tint through gray | A filter with a gray picture |
| A row through vectors | The smooth displacement: the effector, background type 6, `90 1A` |
| The end of the blur | The box blur: the effector, background type 7, `90 1B` |

Some blits have no row of their own and call one of the rows above:

| Blit | Row |
|---|---|
| The mosaic at a level (background type 11) | Cross fade to |
| The vertical scale of the frame (`Blit_XformVscale`) | Two rows mixed |
| The skew of a sprite (`Blit_Skew`), rows not shifted to the left | Two rows mixed |
| The rotation without smoothing (`Blit_Rotate`: background type 10, `90 1D`) | The nearest samples of a line |
| Filter kind 1 with a black colour | Dim without alpha |

Every other blit is a word-lane or byte loop as before. So are the
nearest samples of a turned picture, the blend of a picture without
alpha onto one with alpha, the dim between two pictures with alpha, the
background's gray map with parameters 8 to 15, the rotation with
smoothing, the displacement without smoothing, and the scalers of
`blit_scale.c`.

The box blur draws a row in two steps (`BoxBlur` in `blit_displace.c`):

1. The sums of the window for every pixel. The four sums of a pixel are
   four lanes of one 64-bit word, and the window slides with one
   addition and one subtraction of such words. This step is plain C.
2. The averages from the sums. This step is the row.

The smooth scaled copy draws a row in two steps (`Scale_Smooth` in
`blit_rotate.c`): a source row sampled along x, then two such rows
mixed.

- The places along x are the same for every destination row. A sampled
  source row is kept and used for every destination row that needs it.
- The picture is drawn in pieces of 256 pixels across, so that the two
  kept rows stay in the processor's cache.

Four of these rows divide by an alpha for each pixel: the two "over",
the cross fade with alpha, and the colour through gray with alpha.

- The fast rows divide two floats and cut the result off (`V_Div32` in
  `blit_simd.h`). For the sizes here this is the whole number the
  integers give.
- 32-bit ARM has no such instruction. There the lanes are divided one
  after the other; the rest of the row is the same.
- `test_blitrows` runs these four over every pair of alphas, and the
  cross fade at every ratio.

The blends of the later builds ([versions.md](versions.md#the-blends-of-the-later-builds))
have nine rows of their own, at the end of `BlitRows_t`.

- Their sums hold signed numbers. Where a product does not fit 16
  bits, the two factors are shifted up and the high half of the product
  is taken (`V_MulHi16`). The comment above `Fast_TintLater` has the
  rule.
- One of them, the blend of two pictures with alpha from 1.636 on
  (`overAlphaLater` with pairs), is done in single precision, as the
  original does it. `blit_simd.h` has the float lanes for it (`VecF`,
  `VF_Mul` and so on). Each name is one IEEE operation, and the plain
  loop does the same operations one number at a time, so the bytes are
  the same.
- No two of these operations may be joined into one (a fused
  multiply-add). The plain loop casts through `double` to prevent it;
  the fast rows keep each step in a statement of its own. The build
  uses `-std=c99`, under which the compilers join nothing across
  statements.
- `test_blitrows` runs this row, and the whole-number one of 1.614 to
  1.622, over every pair of alphas at every level, on a row of odd
  length.

A turned or scaled picture is drawn in two steps for each piece of 256
pixels of a row (`Xform_Rows` in `blit_xform.c`): the samples, then the
blend of the samples onto the destination.

- The smooth samples are much faster with AVX2 only. With SSE2 they
  are about as fast as the plain loop: fetching four pixels for each
  sample costs what the arithmetic saves.

- All forms give the same bytes. `test_blitrows` compares each fast
  form with the plain one over 40 000 random rows a loop: every length
  from 0 to 70, any alignment, every level. The AVX2 rows are compared
  where the test runs on a processor that has AVX2.
- `test_blitgold` holds the blitters to the sums the first code gave,
  with each kind of rows in turn.
- `test_blitrows time` prints what a 1920 x 1080 pass of each loop
  takes with each kind of rows. It prints two tables: onto a picture of
  the same size, and onto a band of six rows, which is how a frame is
  painted.
- `make OPT="-O2 -g -DBGI_NO_SIMD"` builds without the fast rows.
  `make X86_AVX2=` builds without the AVX2 rows.
- The performance display names the rows in its last line (`SIMD AVX2`),
  after the version and before the threads a frame is painted on.

To add a fast row:

1. Move the row of the blit from `blit.c` into `blit_rows.c` as a
   `Plain_` function. Add its pointer to `BlitRows_t`
   (`src/include/bgi/gfx/bitmap.h`).
2. Write the `Fast_` function in `blit_rows.inc` with the names of
   `blit_simd.h`. They are the same in SSE2, NEON and AVX2, so one
   function serves all three. Step by `VEC_PIXELS`, and give the rest
   of the row to `ROWS_TAIL`. Add both names to `BLIT_ROWS` in
   `blit_internal.h`, which fills every table.
3. Say in a comment which values of its arguments it takes. In `blit.c`
   choose the table with `ROWS_FOR(condition)`.
4. Add the loop to `tests/blitrows.c`.
5. If `tests/blitgold.c` has no case for the blit, add one and print the
   sums with `test_blitgold print` before the loop is changed.

To run the NEON rows without an ARM machine, with a cross compiler and
QEMU's user mode:

```
aarch64-linux-gnu-gcc -std=c99 -O3 -static -Iinclude -Isrc/include -Isrc/gfx \
    -D_POSIX_C_SOURCE=200809L -o test_blitrows_arm64 tests/blitrows.c src/gfx/blit_rows.c \
    src/gfx/blit_rows_avx2.c
qemu-aarch64 ./test_blitrows_arm64
```

## Threads

`src/gfx/compositor.c` (`WorkerPool_t`). A frame is cut into bands, and
the bands are jobs. With threads from the host
(`OpenBGI_Host_t.threads`) the jobs are shared: the engine's thread and
its helpers each take the next job until none is left.

| Setting | Threads |
|---|---|
| Nothing | One for each processor (`OpenBGI_Machine_t.cpuCount`), 32 at most |
| `BGI_THREADS=N` in the environment | N |
| `--threads=N` on the command line | N. It wins over the environment |
| A host without the table; the browser; a run for a first picture; the settings' own engine | 1 |

- The core starts no thread of its own: it may include only ISO C
  headers. The POSIX and Win32 back ends give the table (pthreads;
  critical sections and semaphores).
- A run wakes as many helpers as it has jobs to share. A frame of one
  job wakes none.
- The count of threads changes no pixel: jobs never overlap, and each
  paints the same whoever takes it. The band size does change a few
  pixels of a turned or scaled sprite, as it did in the original.
- A machine that names no cache sizes (every ARM machine) has bands of
  32 768 pixels where there are threads, and one job a rectangle on one
  thread, as before.
- A draw method must write nothing but its band. The map's cache is the
  one thing that was written at a first draw: it is brought up to date
  before the jobs start (`Map_Prepare`).
- An effector, and a background that reads the screen, still make the
  frame one job (`Compositor_CanBand`).
- The performance display shows the count: `threads 8 of 8`.
- `tests/pool.c` runs the pool with 1 to 8 threads. The test host uses
  threads only when `BGI_THREADS` is set, so its pictures can be
  compared: `BGI_THREADS=1` against `BGI_THREADS=8`.
- The sound does not wait for the engine's thread. A read that finds
  the ring short mixes the missing frames itself, on the host's audio
  thread (`OpenBGI_AudioRead`), whatever the engine's thread is at. The
  engine's next run mixes that much less.
- The voices and their streams are behind a lock of the host's. The
  engine's thread holds it wherever it touches one (`SndOut_Enter`,
  `SndOut_Leave`: the sound library's calls, the fade timer, the mixer's
  own run, a movie's decoder). Long work stays outside the lock: a
  file is read and a sound effect decoded before the lock is taken.
- The mixer reads no file: every sound is in memory. A host without the
  threads table only reads, as in 1.0.
- A movie's sound is the exception. Its decoder is asked on the engine's
  thread only, so the reader leaves it out of what it mixes: a movie's
  sound still waits for the engine's thread.
- `tests/sndout.c` checks that the reader mixes sample for sample, that
  it waits while the engine's thread is at a voice, and that the lock
  is let go when an error leaves such work.
- A background load (the wait objects of `src/wait/wait_load.c`: a
  picture, a sound effect, a movie sequence) reads its file on the
  engine's thread and has it unpacked on a helper (`bgi/async.h`, two
  threads of the host's). The program waits on its wait object
  meanwhile and the machine goes on, as with the original's loader
  thread. `LoadFile_Unpack` knows no engine; the DSC unpacker takes a
  generator state of its own there. A host without threads unpacks at
  once, as in 1.0.
- `make test SAN=thread` runs the tests under the thread sanitizer.
  `test_gl` reports races inside Mesa's own threads there; they are not
  the engine's.

## The test host

`make headless` builds `bin/linux/openbgi-headless-<arch>`: the engine
with no window, on a clock of its own. It runs a game for a set time,
with scripted input, and writes pictures of its frames and a summary
of its sound. A run is deterministic: the clock starts at 0 and moves
only between frames, the date is fixed, and the sound is mixed on the
clock's grid.

    openbgi-headless [options] [--] <the engine's command line>

    openbgi-headless --run=60000 --every=3000 --input=title.txt --shots=pictures GAME
    openbgi-headless --run=60000 --every=3000 --input=title.txt --compare=pictures --shots=new GAME

| Option | Meaning |
|---|---|
| `--run=MS` | How long the game runs on the host's clock (30000) |
| `--step=MS` | How far the clock moves after a frame (1) |
| `--refresh=HZ` | The display's refresh rate (60); 0: no wait for the vertical blank |
| `--every=MS` | A picture every MS (1000; 0: none) |
| `--shots=DIR` | Write the pictures as `DIR/<ms>.png` |
| `--compare=DIR` | Compare pictures and sound with an earlier run; exit code 1 on a difference |
| `--input=FILE` | The player's input, from a script |
| `--wav=FILE` | Write the sound as a WAVE file |
| `--targets` | Also record what a click reaches at each picture |
| `--reload=N` | Run N more times in the same process, on a restarted and on a new engine in turn; each must equal the first |
| `--preview=FILE` | Make the launcher's first picture of the game and nothing else |

The input script has one action per line, `MS ACTION [ARGUMENTS]`.
`FROM-TO/EVERY` repeats an action. `#` starts a comment.

    # the first choice of the title, then the text clicked on
    12000 click 70 35
    20000-60000/1500 click 400 300

| Action | Does |
|---|---|
| `key K`, `down K`, `up K` | A key press (100 ms), or press and release separately |
| `click X Y`, `rclick X Y`, `move X Y` | The mouse, in the picture's pixels |
| `wheel N` | N notches, positive away from the player |
| `resize W H` | A new client size for a resizable window |
| `type TEXT` | Typed text, UTF-8 |
| `tap X Y`, `longpress X Y`, `tap2 X Y` | Touch gestures |
| `swipe X Y X2 Y2 [MS]`, `drag ...`, `scroll2 X Y DY [MS]` | Moving touches |
| `touch ID down\|move\|up\|cancel X Y`, `touchscale PPI` | Single contacts; the screen's density |
| `pad C`, `paddown C`, `padup C` | A pad control: `south`, `east`, `west`, `north`, `l1`, `r1`, `l2`, `r2`, `l3`, `r3`, `select`, `start`, `guide`, `up`, `down`, `left`, `right` |
| `stick left\|right X Y [MS]` | A stick at X Y (-100 .. 100) |
| `action A` | A pad action directly: `confirm`, `cancel`, `skip`, `backlog`, `forward`, `keyboard`, `up`, `down`, `left`, `right` |

With the sanitizer:

    make headless SAN=address
    BGI_DATA=/tmp/data bin/san/openbgi-headless-x86_64 --run=30000 --reload=3 game.zip

The test host speaks English on every machine. Without a game it runs
the launcher, with the `openbgi.json` that `BGI_GAMES` names.

## Watching the scripts

`BGI_TRACE`, `BGI_OPSTAT` and the other switches are listed in
[vm.md](vm.md). The debugger: [../modding/debugger.md](../modding/debugger.md).
`BGI_MSGBOX_STDERR=1` prints message boxes to standard error and takes
their default button, so an unattended run never blocks.
