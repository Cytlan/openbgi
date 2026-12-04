/*
 * This file is part of OpenBGI (https://openbgi.net).
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * blit_modes.c - the arithmetic blend modes of Bmp_BlitEffect
 * (src/include/bgi/gfx/bitmap.h):
 *
 *   0x03 / 0x22  Blit_Sub   saturating subtract         (ARGB32 -> RGB32)
 *   0x04 / 0x23  Blit_Mul   multiply                    (RGB32, ARGB32, GRAY8)
 *   0x06 / 0x24  Blit_Fx06  screen                      (RGB32, ARGB32 -> RGB32)
 *   0x07 / 0x25  Blit_Fx07  alpha erase                 (ARGB32 -> RGB32/ARGB32)
 *   0x08 / 0x26  Blit_Fx08  overlay (destination picks) (RGB32, ARGB32 -> RGB32)
 *   0x09 / 0x27  Blit_Fx09  hard light (source picks)   (RGB32, ARGB32 -> RGB32)
 *
 * The 0x2x numbers are the same routines called with 0x100 - level.  Every
 * routine repeats the MMX code of the original step by step: 16-bit lanes,
 * a weight table indexed by the top seven bits of the source alpha
 * ("a7" = alpha >> 1), pmullw/psraw 7 or pmulhw and packuswb.  The weight
 * tables are
 *
 *   level <  0x100 : w[a7] = (a7 * level) >> 8           (0 .. 126)
 *   level >= 0x100 : w[a7] = a7                           (the identity table)
 *
 * with the alpha lane always weighted 0, so the top byte of an RGB32
 * destination keeps its old value.  Other mode combinations than the ones
 * listed draw nothing, as does a level of 0.
 */
#include "blit_internal.h"

// ========================================================================
// 0x03 subtract
// ========================================================================

/* RGB32 <- ARGB32: for every source pixel with alpha >= 2
 *   t   = (s * w) >> 7           per lane (B, G, R; alpha lane 0)
 *   d   = sat_sub(d, t)          per byte (psubusb), top byte unchanged */
static void Sub32(Bmp_t* dst, const Bmp_t* src, int level)
{
	const BlitRows_t* rows = ROWS_FOR(level > 0);
	int y;
	if(gBlitEarly == 2)
	{
		Early_AddAlpha(dst, src, level, -1);
		return;
	}
	for(y = 0; y < src->h; y++)
		rows->subAlpha((uint32_t*)ROW(dst, y), (const uint32_t*)ROW(src, y), src->w, level);
}

// effects 0x03 / 0x22: subtract the alpha-weighted source from an RGB32 destination; ARGB32 sources only
void Blit_Sub(Bmp_t* dst, const Bmp_t* src, int level)
{
	if(level == 0)
		return;
	if(src->mode == PM_ARGB32 && dst->mode == PM_RGB32)
		Sub32(dst, src, level);
}

// ========================================================================
// 0x04 multiply
// ========================================================================

/* RGB32 <- RGB32, all four lanes
 *   d + (((s - 256) * (level >> 1)) * (2 d)) >> 16        (pmulhw)
 * which is d + (s - 256) * d * level / 65536, i.e. s * d / 256 at full level */
static void Mul32_Plain(Bmp_t* dst, const Bmp_t* src, int level)
{
	const BlitRows_t* rows = BlitRows_Current(); // (any level)
	int y;
	for(y = 0; y < src->h; y++)
		rows->mulPlain((uint32_t*)ROW(dst, y), (const uint32_t*)ROW(src, y), src->w, level);
}

/* RGB32 <- ARGB32: for alpha >= 2,
 *   d + ((((s * d) >> 8) - d) * w) >> 7        (B, G, R; top byte -> d) */
static void Mul32_Alpha(Bmp_t* dst, const Bmp_t* src, int level)
{
	const BlitRows_t* rows = ROWS_FOR(level > 0);
	int y;
	for(y = 0; y < src->h; y++)
		rows->mulAlpha((uint32_t*)ROW(dst, y), (const uint32_t*)ROW(src, y), src->w, level);
}

// GRAY8 <- GRAY8: d = (d * s) / 255 (the level is ignored)
static void Mul8(Bmp_t* dst, const Bmp_t* src)
{
	int y, x;
	for(y = 0; y < src->h; y++)
	{
		const uint8_t* s = ROW(src, y);
		uint8_t* d = ROW(dst, y);
		for(x = 0; x < src->w; x++)
			d[x] = (uint8_t)((d[x] * s[x]) / 255);
	}
}

/* Effects 0x04 / 0x23: multiply the destination by the source, mixed in by
 * `level`.  RGB32 <- RGB32, RGB32 <- ARGB32 (weighted by the alpha) and
 * GRAY8 <- GRAY8 (always at full strength). */
static int gMulOntoAlpha;

// whether the multiply from a picture without alpha draws onto one with alpha: the builds from 1.521 on
void Blit_SetMulOntoAlpha(int on)
{
	gMulOntoAlpha = on;
}

void Blit_Mul(Bmp_t* dst, const Bmp_t* src, int level)
{
	if(level == 0)
		return;
	switch(src->mode)
	{
		case PM_RGB32:
			if(dst->mode == PM_RGB32)
				Mul32_Plain(dst, src, level);
			else if(dst->mode == PM_ARGB32 && gMulOntoAlpha)
			{
				/* from 1.521 on (read from the 1.685.3 routine): with h = level >> 1 each colour is
				 * d + (((s * d >> 8) - d) * h >> 7), the shift rounding down; the target keeps its alpha */
				int x, y, i, h = (level > 0x100 ? 0x100 : level) >> 1;
				for(y = 0; y < src->h; y++)
				{
					const uint32_t* sp = (const uint32_t*)ROW(src, y);
					uint32_t* d = (uint32_t*)ROW(dst, y);
					for(x = 0; x < src->w; x++)
					{
						uint32_t out = d[x] & 0xff000000u;
						for(i = 0; i < 24; i += 8)
						{
							int dc = (int)((d[x] >> i) & 0xff), part = ((((int)((sp[x] >> i) & 0xff) * dc) >> 8) - dc) * h;
							out |= (uint32_t)(dc - ((-part + 127) >> 7)) << i; // (part is never above 0)
						}
						d[x] = out;
					}
				}
			}
			break;
		case PM_ARGB32:
			if(dst->mode == PM_RGB32 && gBlitEarly == 2)
			{
				/* 1.58 to 1.64 (read from the 1.64 routine): with c = alpha * level >> 8 each colour is
				 * d + (((s * d >> 8) - d) * c >> 8), the shift rounding down; an alpha of 0 draws nothing */
				int x, y, i;
				if(level > 0x100)
					level = 0x100;
				for(y = 0; y < src->h; y++)
				{
					const uint32_t* sp = (const uint32_t*)ROW(src, y);
					uint32_t* d = (uint32_t*)ROW(dst, y);
					for(x = 0; x < src->w; x++)
					{
						uint32_t out = d[x] & 0xff000000u;
						int c = (int)((sp[x] >> 24) * (uint32_t)level) >> 8;
						if(!(sp[x] & 0xff000000u))
							continue;
						for(i = 0; i < 24; i += 8)
						{
							int dc = (int)((d[x] >> i) & 0xff), part = ((((int)((sp[x] >> i) & 0xff) * dc) >> 8) - dc) * c;
							out |= (uint32_t)(dc - ((-part + 255) >> 8)) << i; // (part is never above 0)
						}
						d[x] = out;
					}
				}
			}
			else if(dst->mode == PM_RGB32 && gBlitEarly != 1) // (up to 1.52 the multiply has no case for a source with alpha)
				Mul32_Alpha(dst, src, level);
			break;
		case PM_GRAY8:
			if(dst->mode == PM_GRAY8)
				Mul8(dst, src);
			break;
		default:
			break;
	}
}

// ========================================================================
// 0x06 screen
// ========================================================================

// RGB32 <- RGB32, four lanes, s' = (s * level) >> 8 (the sum of one lane: d + s' - ((d * s') >> 8), saturated)
static void Screen32_Plain(Bmp_t* dst, const Bmp_t* src, int level)
{
	const BlitRows_t* rows = ROWS_FOR(level > 0 && level <= 0x100);
	int y;
	for(y = 0; y < src->h; y++)
		rows->screenPlain((uint32_t*)ROW(dst, y), (const uint32_t*)ROW(src, y), src->w, level);
}

// RGB32 <- ARGB32: alpha >= 2, s' = (s * w) >> 7, alpha lane 0
static void Screen32_Alpha(Bmp_t* dst, const Bmp_t* src, int level)
{
	const BlitRows_t* rows = ROWS_FOR(level > 0);
	int y;
	for(y = 0; y < src->h; y++)
		rows->screenAlpha((uint32_t*)ROW(dst, y), (const uint32_t*)ROW(src, y), src->w, level);
}

// effects 0x06 / 0x24: screen (d + s - d * s) onto an RGB32 destination from an RGB32 or ARGB32 source
void Blit_Fx06(Bmp_t* dst, const Bmp_t* src, int level)
{
	if(level == 0 || dst->mode != PM_RGB32)
		return;
	if(src->mode == PM_RGB32)
		Screen32_Plain(dst, src, level);
	else if(src->mode == PM_ARGB32 && gBlitArithmetic >= BLIT_ARITH_636 && level > 0)
		Later_ScreenAlpha(dst, src, level);
	else if(src->mode == PM_ARGB32)
		Screen32_Alpha(dst, src, level);
}

// ========================================================================
// 0x07 alpha erase
// ========================================================================

/* RGB32 <- ARGB32: pixels with alpha != 0 are darkened by
 *   v = 0x100 - ((a * level) >> 8);  d = (d * v) >> 8   (B, G, R; top -> 0) */
static void Erase32_To1(Bmp_t* dst, const Bmp_t* src, int level)
{
	int y, x, i;
	for(y = 0; y < src->h; y++)
	{
		const uint32_t* s = (const uint32_t*)ROW(src, y);
		uint32_t* d = (uint32_t*)ROW(dst, y);
		for(x = 0; x < src->w; x++)
		{
			uint32_t sv = s[x], dv = d[x], out = 0;
			int v;
			if(!(sv & 0xff000000u))
				continue;
			v = 0x100 - (((int)(sv >> 24) * level) >> 8);
			for(i = 0; i < 24; i += 8)
				out |= (uint32_t)(((int)((dv >> i) & 0xff) * v) >> 8) << i;
			d[x] = out;
		}
	}
}

/* ARGB32 <- ARGB32: only the destination alpha is
 * reduced, by the (level-scaled) source alpha: d.a = (d.a * v) >> 8 with
 * v = 0x100 - ((a * level) >> 8), or 0x100 - a at full level; the builds
 * from 1.636 on keep the whole product for the last pixel of an odd row:
 * d.a * (0x10000 - a * level) >> 16 */
static void Erase32_To2(Bmp_t* dst, const Bmp_t* src, int level)
{
	int y, x;
	for(y = 0; y < src->h; y++)
	{
		const uint8_t* s = ROW(src, y);
		uint8_t* d = ROW(dst, y);
		for(x = 0; x < src->w; x++, s += 4, d += 4)
		{
			int a = s[3], v;
			if(!a)
				continue;
			// (read from the 1.685.3 routine: the pixels go two at a time through the rule below; only the
			// last pixel of an odd row keeps the whole product)
			if(gBlitArithmetic >= BLIT_ARITH_636 && (src->w & 1) && x == src->w - 1)
			{
				d[3] = (uint8_t)((d[3] * (0x10000 - a * (level > 0x100 ? 0x100 : level))) >> 16);
				continue;
			}
			v = level < 0x100 ? 0x100 - ((a * level) >> 8) : 0x100 - a;
			d[3] = (uint8_t)((d[3] * v) >> 8);
		}
	}
}

/* Effects 0x07 / 0x25: erase the destination by the source's alpha -
 * darken the colour of an RGB32 destination, reduce the alpha of an ARGB32
 * one.  ARGB32 sources only. */
void Blit_Fx07(Bmp_t* dst, const Bmp_t* src, int level)
{
	if(level == 0 || src->mode != PM_ARGB32)
		return;
	if(dst->mode == PM_RGB32)
		Erase32_To1(dst, src, level);
	else if(dst->mode == PM_ARGB32)
		Erase32_To2(dst, src, level);
}

// ========================================================================
// 0x08 overlay and 0x09 hard light
// ========================================================================

/* Both effects put the "multiply below the middle, screen above" curve
 * on every lane; the destination's lane chooses for the overlay, the
 * source's for the hard light.  The loops are rows (blit_rows.c). */

// full level, RGB32 <- RGB32: all four lanes replaced by the curve
static void Overlay32_Full(Bmp_t* dst, const Bmp_t* src, int bySource)
{
	const BlitRows_t* rows = BlitRows_Current();
	int y;
	for(y = 0; y < src->h; y++)
		rows->overlayFull((uint32_t*)ROW(dst, y), (const uint32_t*)ROW(src, y), src->w, bySource);
}

// 0 < level < 0x100, RGB32 <- RGB32: d + ((ov - d) * w) >> 7, the weights as the row says
static void Overlay32_Level(Bmp_t* dst, const Bmp_t* src, int level, int bySource)
{
	const BlitRows_t* rows = BlitRows_Current();
	int y;
	for(y = 0; y < src->h; y++)
		rows->overlayLevel((uint32_t*)ROW(dst, y), (const uint32_t*)ROW(src, y), src->w, level, bySource);
}

// RGB32 <- ARGB32, alpha >= 2: d + ((ov - d) * w) >> 7 on B, G, R; the top byte keeps d's value
static void Overlay32_Alpha(Bmp_t* dst, const Bmp_t* src, int level, int bySource)
{
	const BlitRows_t* rows = ROWS_FOR(level > 0);
	int y;
	for(y = 0; y < src->h; y++)
		rows->overlayAlpha((uint32_t*)ROW(dst, y), (const uint32_t*)ROW(src, y), src->w, level, bySource);
}

// the dispatch shared by 0x08 (bySource 0) and 0x09 (bySource 1): RGB32 destinations only
static void Overlay(Bmp_t* dst, const Bmp_t* src, int level, int bySource)
{
	if(level == 0 || dst->mode != PM_RGB32)
		return;
	if(src->mode == PM_RGB32)
	{
		if((uint32_t)level >= 0x100u)
		{
			if(gBlitArithmetic >= BLIT_ARITH_636)
				Later_OverlayFull(dst, src, bySource);
			else
				Overlay32_Full(dst, src, bySource);
		}
		else if(gBlitArithmetic >= BLIT_ARITH_614)
			Later_OverlayLevel(dst, src, level, bySource);
		else
			Overlay32_Level(dst, src, level, bySource);
	}
	else if(src->mode == PM_ARGB32)
	{
		if(gBlitArithmetic >= BLIT_ARITH_636 && level > 0)
			Later_OverlayAlpha(dst, src, level, bySource);
		else
			Overlay32_Alpha(dst, src, level, bySource);
	}
}

// effects 0x08 / 0x26: overlay - the destination lane chooses multiply or screen
void Blit_Fx08(Bmp_t* dst, const Bmp_t* src, int level)
{
	Overlay(dst, src, level, 0);
}

// effects 0x09 / 0x27: hard light - the source lane chooses multiply or screen
void Blit_Fx09(Bmp_t* dst, const Bmp_t* src, int level)
{
	Overlay(dst, src, level, 1);
}
