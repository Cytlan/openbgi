/*
 * This file is part of OpenBGI (https://openbgi.net).
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * blit_rows_avx2.c - the fast rows eight pixels at a time, for the x86
 *                    processors that have AVX2; interface in
 *                    bgi/gfx/bitmap.h (kBlitRowsAvx2)
 *
 * The loops are those of blit_rows.c (blit_rows.inc) with the names of
 * blit_simd.h on 32 bytes.  This file alone is compiled for AVX2 (the
 * Makefile gives it -mavx2 in an x86 build); nothing of it runs unless
 * BlitRows_Select found that the processor and the system can.  What is
 * left of a row goes to the four-pixel loops.
 */
#define BLIT_SIMD_WIDE
#include "blit_internal.h"
#include "blit_simd.h"

#if BLIT_SIMD && VEC_PIXELS == 8

#define ROWS_TAIL kBlitRows
#include "blit_rows.inc"

const BlitRows_t kBlitRowsAvx2 = {BLIT_SIMD_NAME, Fast_AlphaCopy, Fast_BlendAlpha, Fast_BlendPlain, Fast_Crossfade, Fast_AddAlpha, Fast_AddPlain};

#else

// (a build without them: BlitRows_Select never picks the rows of this name)
const BlitRows_t kBlitRowsAvx2 = {NULL, NULL, NULL, NULL, NULL, NULL, NULL};

#endif
