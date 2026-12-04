/*
 * This file is part of OpenBGI (https://openbgi.net).
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * blit_later.c - the blends whose arithmetic the later builds changed
 *
 * The builds from 1.614 on changed a few blends, and the builds from
 * 1.636 on several more: a pixel comes out one step apart from what the
 * earlier builds give.  Blit_SetArithmetic says which builds' arithmetic
 * the blitters use; these are the later ones.  Their loops are rows of
 * their own (blit_rows.c, "the blends of the later builds"), as fast as
 * the earlier builds' rows and with the same bytes from every kind.
 *
 *   1.614       overlay and hard light at a level: the same weight on
 *               every colour byte; the blend at a level between two
 *               pictures with alpha
 *   1.616 line  the monochrome tint as well
 *   1.636 line  the tint; overlay and hard light; screen and dim from a
 *               picture with alpha; the erase of an alpha
 *
 * What is known of these comes from the routines of 1.685.3 and from
 * pixels the builds were asked for (docs/dev/versions.md, "The blends of
 * the later builds").
 */
#include "blit_internal.h"

int gBlitArithmetic;

void Blit_SetArithmetic(int step)
{
	gBlitArithmetic = step;
}

int gBlitEarly;

void Blit_SetEarly(int step)
{
	gBlitEarly = step;
}

/* The add (sign 1) and subtract (sign -1) from a source with alpha, as
 * the builds up to 1.64 do them (fitted to the pixels of 1.29 to 1.64):
 *   onto a picture with alpha (add only)   c += s * a * level >> 16, alpha += a * level >> 8
 *   onto one without, 1.58 to 1.64         c += s * (a * level >> 8) >> 8
 * each held to 0 and 255. */
void Early_AddAlpha(Bmp_t* dst, const Bmp_t* src, int level, int sign)
{
	int y, x, i, toAlpha = dst->mode == PM_ARGB32;
	if(level > 0x100)
		level = 0x100;
	for(y = 0; y < src->h; y++)
	{
		const uint32_t* s = (const uint32_t*)ROW(src, y);
		uint32_t* d = (uint32_t*)ROW(dst, y);
		for(x = 0; x < src->w; x++)
		{
			uint32_t sv = s[x], dv = d[x], out = dv & 0xff000000u, w16 = (sv >> 24) * (uint32_t)level;
			for(i = 0; i < 24; i += 8)
			{
				uint32_t sc = (sv >> i) & 0xff;
				int add = (int)(toAlpha ? (sc * w16) >> 16 : (sc * (w16 >> 8)) >> 8);
				out |= (uint32_t)Sat8((int)((dv >> i) & 0xff) + sign * add) << i;
			}
			if(toAlpha)
				out = (out & 0x00ffffffu) | (uint32_t)Sat8((int)(dv >> 24) + (int)(w16 >> 8)) << 24;
			d[x] = out;
		}
	}
}

// every row of src onto dst through one of the rows
#define EACH_ROW(call) \
	do \
	{ \
		int y_; \
		for(y_ = 0; y_ < src->h; y_++) \
		{ \
			uint32_t* d = (uint32_t*)ROW(dst, y_); \
			const uint32_t* s = (const uint32_t*)ROW(src, y_); \
			call; \
		} \
	} while(0)

/* ARGB32 <- ARGB32, from 1.614 on: plain (inv 0x100) and at a level
 * (inv = 0x100 - level); inv 0 draws nothing.  From 1.636 on the pixels
 * go two at a time (Plain_OverAlphaLater has the rules). */
void Later_OverAlphaLevel(Bmp_t* dst, const Bmp_t* src, int inv)
{
	const BlitRows_t* rows = ROWS_FOR(inv <= 0x100);
	if(inv <= 0)
		return;
	EACH_ROW(rows->overAlphaLater(d, s, src->w, inv, gBlitArithmetic >= BLIT_ARITH_636));
}

// RGB32 <- RGB32 toward a colour, the 1.636 line
void Later_Tint(Bmp_t* dst, const Bmp_t* src, uint32_t colour, int level)
{
	const BlitRows_t* rows = ROWS_FOR(level >= 0 && level <= 0x100);
	EACH_ROW(rows->tintLater(d, s, src->w, colour, level));
}

// RGB32 <- RGB32, overlay or hard light at full level, the 1.636 line
void Later_OverlayFull(Bmp_t* dst, const Bmp_t* src, int bySource)
{
	const BlitRows_t* rows = BlitRows_Current();
	EACH_ROW(rows->overlayFullLater(d, s, src->w, bySource));
}

// RGB32 <- RGB32 at a level below 0x100, from 1.614 on; the 1.636 line has a curve and a weight of its own
void Later_OverlayLevel(Bmp_t* dst, const Bmp_t* src, int level, int bySource)
{
	const BlitRows_t* rows = ROWS_FOR(level > 0 && level < 0x100);
	EACH_ROW(rows->overlayLevelLater(d, s, src->w, level, bySource, gBlitArithmetic >= BLIT_ARITH_636));
}

// RGB32 <- ARGB32, overlay or hard light, the 1.636 line; a level above 0x100 counts as 0x100
void Later_OverlayAlpha(Bmp_t* dst, const Bmp_t* src, int level, int bySource)
{
	const BlitRows_t* rows = ROWS_FOR(level > 0);
	if(level > 0x100)
		level = 0x100;
	EACH_ROW(rows->overlayAlphaLater(d, s, src->w, level, bySource));
}

// RGB32 <- ARGB32, screen, the 1.636 line; a level above 0x100 counts as 0x100
void Later_ScreenAlpha(Bmp_t* dst, const Bmp_t* src, int level)
{
	const BlitRows_t* rows = ROWS_FOR(level > 0);
	if(level > 0x100)
		level = 0x100;
	EACH_ROW(rows->screenAlphaLater(d, s, src->w, level));
}

// RGB32 <- ARGB32, dimmed, as the 1.685.3 routine does it
void Later_DimAlpha(Bmp_t* dst, const Bmp_t* src, int inv)
{
	const BlitRows_t* rows = ROWS_FOR(inv >= 0 && inv <= 0x100);
	EACH_ROW(rows->dimAlphaLater(d, s, src->w, inv));
}

// the monochrome tint of the 1.616 line
void Later_LumaTint(Bmp_t* dst, const Bmp_t* src, uint32_t colour, int level)
{
	const BlitRows_t* rows = ROWS_FOR(level >= 0 && level <= 0x100);
	EACH_ROW(rows->lumaTintLater(d, s, src->w, colour, level));
}
