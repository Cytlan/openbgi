/*
 * This file is part of OpenBGI (https://openbgi.net).
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * blit_later.c - the blends whose arithmetic the later builds changed
 *
 * The builds from 1.614 on changed a few blends, and the builds from
 * 1.636 on several more: a pixel comes out one step apart from what the
 * earlier builds give.  Blit_SetArithmetic says which builds' arithmetic
 * the blitters use; these are the loops of the later ones, one pixel at
 * a time.  The earlier ones are the rows (blit_rows.c).
 *
 *   1.614       overlay and hard light at a level: the same weight on
 *               every colour byte; the blend at a level between two
 *               pictures with alpha
 *   1.616 line  the monochrome tint as well
 *   1.636 line  the tint; overlay and hard light; screen and dim from a
 *               picture with alpha; the erase of an alpha
 *
 * What is known of these comes from single pixels the builds were asked
 * for (docs/dev/versions.md, "The blends of the later builds").
 */
#include "blit_internal.h"

int gBlitArithmetic;

void Blit_SetArithmetic(int step)
{
	gBlitArithmetic = step;
}

// x / 255, rounded to the nearest
static inline int Div255(int x)
{
	x += 128;
	return (x + (x >> 8)) >> 8;
}

/* ARGB32 <- ARGB32 at a level, from 1.614 on.  As the earlier builds'
 * (blit_rows.c, Plain_OverAlphaLevel) in three places other:
 *   - the source's alpha is (a * inv + 1) >> 8: the colour bytes do not
 *     carry into it
 *   - the source's weight is sa * 255 / ra
 *   - the destination's weight is held to 255
 * So a source that scales to an alpha of 0 still takes one step from
 * every colour byte of the destination. */
void Later_OverAlphaLevel(Bmp_t* dst, const Bmp_t* src, int inv)
{
	int y, x, i;
	for(y = 0; y < src->h; y++)
	{
		const uint32_t* s = (const uint32_t*)ROW(src, y);
		uint32_t* d = (uint32_t*)ROW(dst, y);
		for(x = 0; x < src->w; x++)
		{
			uint32_t sv = s[x], dv = d[x], out = 0;
			unsigned sa, da, t, ra, fs, fd;
			if(!(sv & 0xff000000u))
				continue;
			sa = ((sv >> 24) * (unsigned)inv + 1) >> 8;
			da = dv >> 24;
			t = ((0x100 - sa) * da) >> 8;
			ra = t + sa;
			if(ra < 1)
				ra++;
			fs = sa * 255 / ra;
			fd = (t << 8) / ra;
			if(fd > 255)
				fd = 255;
			for(i = 0; i < 24; i += 8)
			{
				unsigned sc = (sv >> i) & 0xff, dc = (dv >> i) & 0xff;
				out |= (((sc * fs + dc * fd) >> 8) & 0xff) << i;
			}
			d[x] = out | (uint32_t)Sat8((int)ra) << 24;
		}
	}
}

// RGB32 <- RGB32 toward a colour: s + ((colour - s) * level >> 8) on B, G, R; the top byte becomes 0
void Later_Tint(Bmp_t* dst, const Bmp_t* src, uint32_t colour, int level)
{
	int y, x, i;
	for(y = 0; y < src->h; y++)
	{
		const uint32_t* s = (const uint32_t*)ROW(src, y);
		uint32_t* d = (uint32_t*)ROW(dst, y);
		for(x = 0; x < src->w; x++)
		{
			uint32_t sv = s[x], out = 0;
			for(i = 0; i < 24; i += 8)
			{
				int sc = (int)((sv >> i) & 0xff), cc = (int)((colour >> i) & 0xff);
				out |= (uint32_t)Sat8(sc + (((cc - sc) * level) >> 8)) << i;
			}
			d[x] = out;
		}
	}
}

/* The curve of overlay and hard light on one byte.  The 1.636 line
 * divides by 255 and drops the rest: 2sd / 255 below the middle, 255 -
 * 2(255 - s)(255 - d) / 255 above.  The builds before it shift
 * (blit_rows.c, OverlayLane). */
static inline int Curve(int sc, int dc, int sel)
{
	if(gBlitArithmetic >= BLIT_ARITH_636)
		return sel > 127 ? 255 - 2 * (255 - sc) * (255 - dc) / 255 : 2 * sc * dc / 255;
	if(sel > 127)
		return 255 - (((256 - sc) * (256 - dc)) >> 7);
	return (sc * dc) >> 7;
}

// RGB32 <- RGB32, overlay or hard light at full level: all four bytes replaced by the curve
void Later_OverlayFull(Bmp_t* dst, const Bmp_t* src, int bySource)
{
	int y, x, i;
	for(y = 0; y < src->h; y++)
	{
		const uint32_t* s = (const uint32_t*)ROW(src, y);
		uint32_t* d = (uint32_t*)ROW(dst, y);
		for(x = 0; x < src->w; x++)
		{
			uint32_t sv = s[x], dv = d[x], out = 0;
			for(i = 0; i < 32; i += 8)
			{
				int sc = (int)((sv >> i) & 0xff), dc = (int)((dv >> i) & 0xff);
				out |= (uint32_t)Sat8(Curve(sc, dc, bySource ? sc : dc)) << i;
			}
			d[x] = out;
		}
	}
}

/* RGB32 <- RGB32 at a level below 0x100.  1.614 to 1.622: d + ((ov - d)
 * * (level >> 1) >> 7) on B, G, R.  The 1.636 line: d + ((ov - d) *
 * level >> 8).  The top byte keeps d's value. */
void Later_OverlayLevel(Bmp_t* dst, const Bmp_t* src, int level, int bySource)
{
	int y, x, i, late = gBlitArithmetic >= BLIT_ARITH_636;
	for(y = 0; y < src->h; y++)
	{
		const uint32_t* s = (const uint32_t*)ROW(src, y);
		uint32_t* d = (uint32_t*)ROW(dst, y);
		for(x = 0; x < src->w; x++)
		{
			uint32_t sv = s[x], dv = d[x], out = dv & 0xff000000u;
			for(i = 0; i < 24; i += 8)
			{
				int sc = (int)((sv >> i) & 0xff), dc = (int)((dv >> i) & 0xff);
				int ov = Curve(sc, dc, bySource ? sc : dc);
				out |= (uint32_t)Sat8(late ? dc + (((ov - dc) * level) >> 8) : dc + (((ov - dc) * (level >> 1)) >> 7)) << i;
			}
			d[x] = out;
		}
	}
}

/* RGB32 <- ARGB32, overlay or hard light, the 1.636 line: d + ((ov - d)
 * * alpha * level >> 16), the shift rounding down; nothing for an alpha
 * of 0.  The top byte keeps d's value. */
void Later_OverlayAlpha(Bmp_t* dst, const Bmp_t* src, int level, int bySource)
{
	int y, x, i;
	for(y = 0; y < src->h; y++)
	{
		const uint32_t* s = (const uint32_t*)ROW(src, y);
		uint32_t* d = (uint32_t*)ROW(dst, y);
		for(x = 0; x < src->w; x++)
		{
			uint32_t sv = s[x], dv = d[x], out = dv & 0xff000000u;
			int w;
			if(!(sv & 0xff000000u))
				continue;
			w = (level > 0x100 ? 0x100 : level) * (int)(sv >> 24);
			for(i = 0; i < 24; i += 8)
			{
				int sc = (int)((sv >> i) & 0xff), dc = (int)((dv >> i) & 0xff);
				int ov = Curve(sc, dc, bySource ? sc : dc), part = (ov - dc) * w;
				out |= (uint32_t)Sat8(dc + (part >= 0 ? part >> 16 : -((-part + 0xffff) >> 16))) << i;
			}
			d[x] = out;
		}
	}
}

/* RGB32 <- ARGB32, screen, the 1.636 line: s' = s * w >> 8 with w =
 * alpha * level >> 8, then d + s' - (d * s' >> 8); nothing for an alpha
 * of 0.  The top byte keeps d's value. */
void Later_ScreenAlpha(Bmp_t* dst, const Bmp_t* src, int level)
{
	int y, x, i;
	for(y = 0; y < src->h; y++)
	{
		const uint32_t* s = (const uint32_t*)ROW(src, y);
		uint32_t* d = (uint32_t*)ROW(dst, y);
		for(x = 0; x < src->w; x++)
		{
			uint32_t sv = s[x], dv = d[x], out = dv & 0xff000000u;
			int w;
			if(!(sv & 0xff000000u))
				continue;
			w = ((int)(sv >> 24) * (level > 0x100 ? 0x100 : level)) >> 8;
			for(i = 0; i < 24; i += 8)
			{
				int s2 = ((int)((sv >> i) & 0xff) * w) >> 8, dc = (int)((dv >> i) & 0xff);
				out |= (uint32_t)Sat8(dc + s2 - ((dc * s2) >> 8)) << i;
			}
			d[x] = out;
		}
	}
}

/* RGB32 <- ARGB32, dimmed, the 1.636 line: (s * w >> 8) + d * (255 - a)
 * / 255 with w = a * inv >> 8, the alpha counted as 0 to 256 in w and
 * the quotient rounded; nothing for an alpha of 0.  The top byte keeps
 * d's value. */
void Later_DimAlpha(Bmp_t* dst, const Bmp_t* src, int inv)
{
	int y, x, i;
	for(y = 0; y < src->h; y++)
	{
		const uint32_t* s = (const uint32_t*)ROW(src, y);
		uint32_t* d = (uint32_t*)ROW(dst, y);
		for(x = 0; x < src->w; x++)
		{
			uint32_t sv = s[x], dv = d[x], out = dv & 0xff000000u;
			int a = (int)(sv >> 24), w;
			if(!a)
				continue;
			w = ((a + (a >> 7)) * inv) >> 8;
			for(i = 0; i < 24; i += 8)
			{
				int sc = (int)((sv >> i) & 0xff), dc = (int)((dv >> i) & 0xff);
				out |= (uint32_t)Sat8(((sc * w) >> 8) + Div255(dc * (255 - a))) << i;
			}
			d[x] = out;
		}
	}
}

/* The monochrome tint of the 1.616 line: with gray = (B * 28 + G * 151 +
 * R * 77) >> 8 and t = gray * colour >> 8, a byte becomes s + ((t - s) *
 * (level >> 1) >> 7); the top byte becomes 0. */
void Later_LumaTint(Bmp_t* dst, const Bmp_t* src, uint32_t colour, int level)
{
	int y, x, i, w = level >> 1;
	for(y = 0; y < src->h; y++)
	{
		const uint32_t* s = (const uint32_t*)ROW(src, y);
		uint32_t* d = (uint32_t*)ROW(dst, y);
		for(x = 0; x < src->w; x++)
		{
			uint32_t sv = s[x], out = 0;
			int gray = (int)((sv & 0xff) * 28 + ((sv >> 8) & 0xff) * 151 + ((sv >> 16) & 0xff) * 77) >> 8;
			for(i = 0; i < 24; i += 8)
			{
				int sc = (int)((sv >> i) & 0xff), t = (gray * (int)((colour >> i) & 0xff)) >> 8;
				out |= (uint32_t)Sat8(sc + (((t - sc) * w) >> 7)) << i;
			}
			d[x] = out;
		}
	}
}
