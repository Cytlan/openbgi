/*
 * This file is part of OpenBGI (https://openbgi.net).
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * blit_rows.c - the rows of the commonest blits: in word lanes and
 *               four pixels at a time (blit_simd.h), and the choice
 *               between them; interface in bgi/gfx/bitmap.h (BlitRows_t)
 *
 * A game's frame is mostly these: a sprite over the picture (the alpha
 * copy), the same at a level (the blend), a scene change (the blend
 * without alpha, the cross fade) and light (the add).  blit.c walks the
 * rows of a blit and calls one of these for each.
 *
 * kBlitRowsPlain holds the word-lane loops, which run anywhere.
 * kBlitRows holds the SSE2 or NEON loops of this build, or the plain
 * ones again where it has neither.  kBlitRowsAvx2 (blit_rows_avx2.c)
 * holds the same loops eight pixels at a time, for an x86 processor
 * with AVX2.  All give the same bytes for every row: tests/blitrows.c
 * compares them, and tests/blitgold.c holds the blitters to the sums of
 * the first, lane-by-lane code.
 *
 * The blitters call the rows of BlitRows_Current: the build's, until an
 * engine has looked at the processor (BlitRows_Choose).
 *
 * A fast loop takes the pixels in fours or eights and leaves the rest of
 * a row to the next smaller loop.  Each says what it asks of its
 * arguments; blit.c calls the plain loop when an argument is outside
 * that.
 */
#include "blit_internal.h"
#include "blit_simd.h"

// ---- word lanes --------------------------------------------------------------------------------

// RGB32 <- ARGB32: d += (s - d) * (a >> 1) >> 7 for pixels with alpha >= 2; the top byte keeps d's value
static void Plain_AlphaCopy(uint32_t* d, const uint32_t* s, int n)
{
	int x;
	for(x = 0; x < n; x++)
	{
		uint32_t sv = s[x], dv = d[x];
		if(!(sv & 0xfe000000u))
			continue;
		d[x] = (dv & 0xff000000u) | Lerp7(dv, sv, sv >> 25);
	}
}

// RGB32 <- ARGB32 at a level: d += (s - d) * w >> 7 with w = ((a >> 1) * inv) >> 8, alpha >= 2 only
static void Plain_BlendAlpha(uint32_t* d, const uint32_t* s, int n, int inv)
{
	int x;
	for(x = 0; x < n; x++)
	{
		uint32_t sv = s[x], dv = d[x];
		if(!(sv & 0xfe000000u))
			continue;
		d[x] = (dv & 0xff000000u) | Lerp7(dv, sv, ((sv >> 25) * (uint32_t)inv) >> 8);
	}
}

// 32-bit <- 32-bit without alpha: every colour byte becomes s + ((d - s) * l2 >> 7); the top byte is the source's
static void Plain_BlendPlain(uint32_t* d, const uint32_t* s, int n, int l2)
{
	int x;
	for(x = 0; x < n; x++)
	{
		uint32_t sv = s[x];
		d[x] = (sv & 0xff000000u) | Lerp7(sv, d[x], (uint32_t)l2);
	}
}

/* RGB32 <- the cross fade of two ARGB32 rows: with va, vb the alphas
 * scaled by inv and ra their mix by `ratio`, the colour is the mix of
 * a * va and b * vb plus d * (256 - ra) / 256; nothing where ra is 0 */
static void Plain_Crossfade(uint32_t* d, const uint32_t* pa, const uint32_t* pb, int n, int ratio, int inv)
{
	int x;
	for(x = 0; x < n; x++)
	{
		uint32_t av = pa[x], bv = pb[x], dv = d[x];
		int va = ((int)(av >> 24) * inv) >> 8; // table 1: (alpha * inv) >> 8
		int vb = ((int)(bv >> 24) * inv) >> 8;
		int ra = va + (((vb - va) * ratio) >> 8); // alpha lane of the lerp
		int i, out, wd;
		if(ra == 0)
			continue;
		wd = 0x100 - ra;
		out = 0;
		for(i = 0; i < 24; i += 8)
		{
			int ac = (int)((av >> i) & 0xff), bc = (int)((bv >> i) & 0xff);
			int dc = (int)((dv >> i) & 0xff);
			int a1 = (ac * va) >> 8, b1 = (bc * vb) >> 8;
			int c = a1 + (((b1 - a1) * ratio) >> 8);
			c += (dc * wd) >> 8;
			out |= Sat8(c) << i;
		}
		d[x] = (uint32_t)out;
	}
}

/* 32-bit <- ARGB32, added: d += Sat8((s * w) >> 7) with w = ((a >> 1) *
 * level) >> 8 (a >> 1 from level 0x100 on), alpha >= 2 only.  An ARGB32
 * destination (withAlpha) adds min(255, 2 * w) to its alpha. */
static void Plain_AddAlpha(uint32_t* d, const uint32_t* s, int n, int level, int withAlpha)
{
	int x;
	for(x = 0; x < n; x++)
	{
		uint32_t sv = s[x], dv = d[x], out;
		int a = (int)(sv >> 25), w;
		if(!(sv & 0xfe000000u))
			continue;
		w = level >= 0x100 ? a : (a * level) >> 8;
		out = AddSat4(dv & 0x00ffffffu, Scale3(sv, (uint32_t)w, 7));
		if(withAlpha)
			out |= (uint32_t)Sat8((int)(dv >> 24) + Sat8(w << 1)) << 24;
		else
			out |= (int)(dv & 0xff000000u);
		d[x] = (uint32_t)out;
	}
}

// 32-bit <- RGB32, added: d += ((s * level) >> 8) | top on the four bytes, saturated, where the source is not black; level <= 0x100
static void Plain_AddPlain(uint32_t* d, const uint32_t* s, int n, int level, uint32_t top)
{
	int x;
	for(x = 0; x < n; x++)
	{
		uint32_t sv = s[x];
		if(sv & 0x00ffffffu)
			d[x] = AddSat4(d[x], Scale3(sv, (uint32_t)level, 8) | top);
	}
}

const BlitRows_t kBlitRowsPlain = {"none", Plain_AlphaCopy, Plain_BlendAlpha, Plain_BlendPlain, Plain_Crossfade, Plain_AddAlpha, Plain_AddPlain};

#if BLIT_SIMD

// ---- four pixels at a time ---------------------------------------------------------------------

#define ROWS_TAIL kBlitRowsPlain
#include "blit_rows.inc"

const BlitRows_t kBlitRows = {BLIT_SIMD_NAME, Fast_AlphaCopy, Fast_BlendAlpha, Fast_BlendPlain, Fast_Crossfade, Fast_AddAlpha, Fast_AddPlain};

#else

const BlitRows_t kBlitRows = {"none", Plain_AlphaCopy, Plain_BlendAlpha, Plain_BlendPlain, Plain_Crossfade, Plain_AddAlpha, Plain_AddPlain};

#endif

// ---- which of them ---------------------------------------------------------------------------

/* The rows the blitters call.  The blitters know no engine, and the
 * choice is one for the processor the program runs on: it is the
 * program's, not an engine's.  Until an engine chooses (BlitRows_Choose)
 * they are the build's. */
static const BlitRows_t* gRows = &kBlitRows;

const BlitRows_t* BlitRows_Current(void)
{
	return gRows;
}

static int SameName(const char* a, const char* b)
{
	for(; *a && *b; a++, b++)
		if((*a | 0x20) != (*b | 0x20))
			return 0;
	return *a == *b;
}

int BlitRows_Choose(int avx2, const char* atMost)
{
	// from the plainest to the widest; the last that may run is the best
	const BlitRows_t* have[3];
	int n = 0, i;
	have[n++] = &kBlitRowsPlain;
	if(kBlitRows.alphaCopy != kBlitRowsPlain.alphaCopy)
		have[n++] = &kBlitRows;
	if(avx2 && kBlitRowsAvx2.name && n == 2)
		have[n++] = &kBlitRowsAvx2;
	gRows = have[n - 1];
	if(!atMost || !atMost[0])
		return 1;
	for(i = 0; i < n; i++)
		if(SameName(atMost, have[i]->name))
		{
			gRows = have[i];
			return 1;
		}
	return 0;
}
