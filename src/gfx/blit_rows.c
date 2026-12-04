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
 * rows of a blit and calls one of these for each.  The other blitters
 * do the same for their rows: the per-pixel modes, a turned picture's
 * samples, the blits with an alpha on both sides and those through a
 * gray picture.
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
#include "blit_sample.h"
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

/* pmullw + psraw 7 on one lane: the low 16 bits of the product, shifted
 * arithmetically */
static inline int Mul7Lane(int a, int w)
{
	return (int)(int16_t)(uint16_t)(a * w) >> 7;
}

// one lane of  d + s' - ((d * s') >> 8)  with 16-bit saturation (psubsw)
static inline int ScreenLane(int dc, int s2)
{
	int v = dc + s2 - ((dc * s2) >> 8);
	return v < -32768 ? -32768 : v > 32767 ? 32767 : v;
}

/* RGB32 <- ARGB32, subtracted: for every source pixel with alpha >= 2
 * d = sat_sub(d, (s * w) >> 7) on B, G, R with the pixel's weight w
 * (AlphaWeight); the top byte keeps d's value */
static void Plain_SubAlpha(uint32_t* d, const uint32_t* s, int n, int level)
{
	int x, i;
	for(x = 0; x < n; x++)
	{
		uint32_t sv = s[x], dv = d[x], out = dv & 0xff000000u;
		int w;
		if(!(sv & 0xfe000000u))
			continue;
		w = AlphaWeight(sv, level);
		for(i = 0; i < 24; i += 8)
		{
			int t = Sat8((int)((sv >> i) & 0xff) * w >> 7);
			int dc = (int)((dv >> i) & 0xff) - t;
			out |= (uint32_t)(dc < 0 ? 0 : dc) << i;
		}
		d[x] = out;
	}
}

/* RGB32 <- RGB32, multiplied, all four lanes:
 *   d + (((s - 256) * (level >> 1)) * (2 d)) >> 16        (pmulhw)
 * which is d + (s - 256) * d * level / 65536, i.e. s * d / 256 at full level */
static void Plain_MulPlain(uint32_t* d, const uint32_t* s, int n, int level)
{
	int l2 = level >> 1, x, i;
	for(x = 0; x < n; x++)
	{
		uint32_t sv = s[x], dv = d[x], out = 0;
		for(i = 0; i < 32; i += 8)
		{
			int sc = (int)((sv >> i) & 0xff), dc = (int)((dv >> i) & 0xff);
			int p = (int16_t)((sc - 256) * l2); // fits: >= -32768
			int hi = (p * (dc << 1)) >> 16;     // signed high word
			out |= (uint32_t)Sat8(dc + hi) << i;
		}
		d[x] = out;
	}
}

/* RGB32 <- ARGB32, multiplied: for alpha >= 2,
 *   d + ((((s * d) >> 8) - d) * w) >> 7        (B, G, R; top byte -> d) */
static void Plain_MulAlpha(uint32_t* d, const uint32_t* s, int n, int level)
{
	int x, i;
	for(x = 0; x < n; x++)
	{
		uint32_t sv = s[x], dv = d[x], out = dv & 0xff000000u;
		int w;
		if(!(sv & 0xfe000000u))
			continue;
		w = AlphaWeight(sv, level);
		for(i = 0; i < 24; i += 8)
		{
			int sc = (int)((sv >> i) & 0xff), dc = (int)((dv >> i) & 0xff);
			int m = (sc * dc) >> 8; // (s<<4 * d<<4) >> 16
			out |= (uint32_t)Sat8(dc + Mul7Lane(m - dc, w)) << i;
		}
		d[x] = out;
	}
}

// RGB32 <- RGB32, screen, four lanes: d + s' - ((d * s') >> 8) with s' = (s * level) >> 8
static void Plain_ScreenPlain(uint32_t* d, const uint32_t* s, int n, int level)
{
	int x, i;
	for(x = 0; x < n; x++)
	{
		uint32_t sv = s[x], dv = d[x], out = 0;
		for(i = 0; i < 32; i += 8)
		{
			int s2 = ((int)((sv >> i) & 0xff) * level) >> 8;
			out |= (uint32_t)Sat8(ScreenLane((int)((dv >> i) & 0xff), s2)) << i;
		}
		d[x] = out;
	}
}

// RGB32 <- ARGB32, screen: alpha >= 2, s' = (s * w) >> 7; the top byte keeps d's value
static void Plain_ScreenAlpha(uint32_t* d, const uint32_t* s, int n, int level)
{
	int x, i;
	for(x = 0; x < n; x++)
	{
		uint32_t sv = s[x], dv = d[x], out = dv & 0xff000000u;
		int w;
		if(!(sv & 0xfe000000u))
			continue;
		w = AlphaWeight(sv, level);
		if(w >= 0 && w <= 128)
		{ // (the weighted colour stays a byte: its three lanes at once, and a sum that is never negative)
			uint32_t s2 = Scale3(sv, (uint32_t)w, 7);
			for(i = 0; i < 24; i += 8)
			{
				uint32_t dc = (dv >> i) & 0xff, sc = (s2 >> i) & 0xff, v = dc + sc - ((dc * sc) >> 8);
				out |= (v > 255 ? 255 : v) << i;
			}
			d[x] = out;
			continue;
		}
		for(i = 0; i < 24; i += 8)
		{
			int s2 = ((int)((sv >> i) & 0xff) * w) >> 7;
			out |= (uint32_t)Sat8(ScreenLane((int)((dv >> i) & 0xff), s2)) << i;
		}
		d[x] = out;
	}
}

// RGB32 <- RGB32, dimmed: d = (s * inv) >> 8 per colour byte, top byte -> 0
static void Plain_Dim(uint32_t* d, const uint32_t* s, int n, int inv)
{
	int x;
	for(x = 0; x < n; x++)
		d[x] = Scale3(s[x], (uint32_t)inv, 8);
}

// RGB32 <- ARGB32, dimmed: d += ((s * inv >> 8) - d) * (a >> 1) >> 7 for alpha >= 2; the top byte keeps d's value
static void Plain_DimAlpha(uint32_t* d, const uint32_t* s, int n, int inv)
{
	int x;
	for(x = 0; x < n; x++)
	{
		uint32_t sv = s[x], dv = d[x];
		int a = (int)(sv >> 25), i, out = (int)(dv & 0xff000000u);
		if(!(sv & 0xfe000000u))
			continue;
		if(inv > 0)
		{ // (the dimmed colour stays a byte: three lanes at once)
			d[x] = (dv & 0xff000000u) | Lerp7(dv, Scale3(sv, (uint32_t)inv, 8), (uint32_t)a);
			continue;
		}
		for(i = 0; i < 24; i += 8)
		{
			int sc = (int)((sv >> i) & 0xff), dc = (int)((dv >> i) & 0xff);
			int sd = (sc * inv) >> 8;
			out |= Sat8((((sd - dc) * a) >> 7) + dc) << i;
		}
		d[x] = (uint32_t)out;
	}
}

/* RGB32 <- RGB32, tinted: ((s * inv) >> 8) + ((colour * level) >> 8) per
 * colour byte (saturated) with inv = 0x100 - level, top byte -> 0 */
static void Plain_Tint(uint32_t* d, const uint32_t* s, int n, uint32_t colour, int level)
{
	int inv = 0x100 - level, x;
	int cb = (int)((colour & 0xff) * (unsigned)level) >> 8;
	int cg = (int)(((colour >> 8) & 0xff) * (unsigned)level) >> 8;
	int cr = (int)(((colour >> 16) & 0xff) * (unsigned)level) >> 8;
	for(x = 0; x < n; x++)
	{
		uint32_t sv = s[x];
		d[x] = (uint32_t)Sat8((int)(((sv & 0xff) * (unsigned)inv) >> 8) + cb) | (uint32_t)Sat8((int)((((sv >> 8) & 0xff) * (unsigned)inv) >> 8) + cg) << 8 | (uint32_t)Sat8((int)((((sv >> 16) & 0xff) * (unsigned)inv) >> 8) + cr) << 16;
	}
}

// RGB32 <- RGB32 at a level: d + ((s - d) * inv >> 8) on B, G, R; the top byte keeps d's value
static void Plain_BlendOver(uint32_t* d, const uint32_t* s, int n, int inv)
{
	int x;
	for(x = 0; x < n; x++)
		d[x] = (d[x] & 0xff000000u) | Lerp8(d[x], s[x], (uint32_t)inv);
}

// 32-bit <- 32-bit, dimmed with its alpha kept: the colour bytes at inv / 256, the top byte the source's (d may be s)
static void Plain_DimKeep(uint32_t* d, const uint32_t* s, int n, int inv)
{
	int x;
	for(x = 0; x < n; x++)
	{
		uint32_t sv = s[x];
		d[x] = (uint32_t)(((sv & 0xff) * inv) >> 8) | (uint32_t)((((sv >> 8) & 0xff) * inv) >> 8) << 8 | (uint32_t)((((sv >> 16) & 0xff) * inv) >> 8) << 16 | (sv & 0xff000000u);
	}
}

/* n samples of a 32-bit picture along a line: the first at (x, y), each
 * next one (dx, dy) further, all 16.16 and wrapping as 32-bit sums do
 * (blit_sample.h) */
static void Plain_SampleSmooth(uint32_t* out, int n, const Bmp_t* src, int32_t x, int32_t y, int32_t dx, int32_t dy)
{
	int i;
	for(i = 0; i < n; i++)
	{
		XformPos_t p;
		p.x = (int32_t)((uint32_t)x + (uint32_t)i * (uint32_t)dx);
		p.y = (int32_t)((uint32_t)y + (uint32_t)i * (uint32_t)dy);
		out[i] = Xform_SamplePixel(src, p);
	}
}

// the same with the nearest pixel; 0 outside the picture
static void Plain_SampleNearest(uint32_t* out, int n, const Bmp_t* src, int32_t x, int32_t y, int32_t dx, int32_t dy)
{
	int i;
	for(i = 0; i < n; i++)
	{
		XformPos_t p;
		p.x = (int32_t)((uint32_t)x + (uint32_t)i * (uint32_t)dx);
		p.y = (int32_t)((uint32_t)y + (uint32_t)i * (uint32_t)dy);
		Xform_Nearest(src, p, &out[i]);
	}
}

// ---- with both alphas ------------------------------------------------------------------------

/* ARGB32 <- ARGB32: "over" with the destination alpha.  With sa, da the
 * two alphas, t = (256 - sa) * da / 256 is the remaining destination
 * weight, ra = sa + t the resulting alpha and the colour is
 * (s * sa + d * t) / ra; a source alpha of 0xff copies, 0 skips. */
static void Plain_OverAlpha(uint32_t* d, const uint32_t* s, int n)
{
	int x;
	for(x = 0; x < n; x++)
	{
		uint32_t sv = s[x], dv = d[x];
		unsigned sa = sv >> 24, da, t, ra, fs, fd;
		int i, out;
		if(!(sv & 0xff000000u))
			continue;
		if(sa == 0xff)
		{
			d[x] = sv;
			continue;
		}
		da = dv >> 24;
		t = ((0x100 - sa) * da) >> 8; // remaining destination weight
		ra = t + sa;                  // resulting alpha
		fs = (sa << 8) / ra;
		fd = (t << 8) / ra;
		out = (int)(ra << 24);
		for(i = 0; i < 24; i += 8)
		{
			unsigned sc = (sv >> i) & 0xff, dc = (dv >> i) & 0xff;
			out |= (int)(((sc * fs + dc * fd) >> 8) & 0xff) << i;
		}
		d[x] = (uint32_t)out;
	}
}

/* ARGB32 <- ARGB32 at a level: as Plain_OverAlpha with the source alpha
 * scaled by inv / 256 (the original multiplies the whole pixel by inv and
 * takes the high dword, so the colour bytes carry into the alpha) */
static void Plain_OverAlphaLevel(uint32_t* d, const uint32_t* s, int n, int inv)
{
	int x;
	for(x = 0; x < n; x++)
	{
		uint32_t sv = s[x], dv = d[x], out;
		unsigned sa, da, t, ra, fs, fd;
		int i;
		if(!(sv & 0xff000000u))
			continue;
		// mul by inv, high dword: (A * inv) >> 8 including the carry
		// from the colour bytes
		sa = (unsigned)(((uint64_t)sv * (unsigned)inv) >> 32);
		da = dv >> 24;
		t = ((0x100 - sa) * da) >> 8;
		ra = t + sa;
		if(ra < 1)
			ra++;
		fs = (sa << 8) / ra;
		fd = (t << 8) / ra;
		out = 0;
		for(i = 0; i < 24; i += 8)
		{
			unsigned sc = (sv >> i) & 0xff, dc = (dv >> i) & 0xff;
			out |= (((sc * fs + dc * fd) >> 8) & 0xff) << i;
		}
		out |= (uint32_t)Sat8((int)ra) << 24;
		d[x] = out;
	}
}

// RGB32: tmp = a + (b - a) * ratio >> 8 on all four bytes
static void Plain_CrossfadeTo(uint32_t* d, const uint32_t* pa, const uint32_t* pb, int n, int ratio)
{
	int x;
	for(x = 0; x < n; x++)
	{
		uint32_t av = pa[x], bv = pb[x];
		int i, out = 0;
		for(i = 0; i < 32; i += 8)
		{
			int ac = (int)((av >> i) & 0xff), bc = (int)((bv >> i) & 0xff);
			out |= Sat8(ac + (((bc - ac) * ratio) >> 8)) << i;
		}
		d[x] = (uint32_t)out;
	}
}

/* ARGB32: the two weights are the alphas times (0x100 - ratio) and ratio;
 * the new alpha is their sum's high byte, and the colours are mixed by
 * w = (wa << 7) / sum (0 .. 0x80); a sum of 0 gives 0 */
static void Plain_CrossfadeToAlpha(uint32_t* d, const uint32_t* pa, const uint32_t* pb, int n, int ratio)
{
	int inv = 0x100 - ratio, x;
	for(x = 0; x < n; x++)
	{
		uint32_t av = pa[x], bv = pb[x];
		unsigned wa = (av >> 24) * (unsigned)inv, wb = (bv >> 24) * (unsigned)ratio;
		unsigned sum = (wa + wb) & 0xffffu; // 16-bit lane
		int i, out, w;
		if(sum == 0)
		{
			d[x] = 0;
			continue;
		}
		w = (int)((wa << 7) / sum); // 0..0x80
		out = (int)(((sum >> 8) & 0xff) << 24);
		for(i = 0; i < 24; i += 8)
		{
			int ac = (int)((av >> i) & 0xff), bc = (int)((bv >> i) & 0xff);
			out |= Sat8(bc + (((ac - bc) * w) >> 7)) << i;
		}
		d[x] = (uint32_t)out;
	}
}

// ---- through a gray picture --------------------------------------------------------------------

// d + (s - d) * w >> 7 on B, G, R (pmullw + psraw 7; the products stay within 16 bits here); the top byte keeps d's
static inline uint32_t Mix7(uint32_t dv, uint32_t sv, int w)
{
	uint32_t out = dv & 0xff000000u;
	int i;
	for(i = 0; i < 24; i += 8)
	{
		int sc = (int)((sv >> i) & 0xff), dc = (int)((dv >> i) & 0xff);
		out |= (uint32_t)Sat8(dc + (((sc - dc) * w) >> 7)) << i;
	}
	return out;
}

/* RGB32 <- ARGB32 through a GRAY8 pattern: with v the clamped distance
 * below the threshold, the pixel is blended in with weight
 * ((v * alpha) >> 9) * inv >> 8 */
static void Plain_Wipe(uint32_t* d, const uint32_t* s, const uint8_t* g, int n, int thr, int mode, int inv)
{
	int x;
	for(x = 0; x < n; x++)
	{
		int v = thr - (g[x] << mode), idx;
		if(v <= 0)
			continue;
		if(v > 0x100)
			v = 0x100;
		idx = (v * (int)(s[x] >> 24)) >> 9; // 0 .. 0x7f
		d[x] = Mix7(d[x], s[x], (idx * inv) >> 8);
	}
}

// ARGB32 = src with alpha * clamp(thr - (g << mode), 0, 0x100) >> 8
static void Plain_WipeTo(uint32_t* d, const uint32_t* s, const uint8_t* g, int n, int thr, int mode)
{
	int x;
	for(x = 0; x < n; x++)
	{
		int v = thr - (g[x] << mode);
		if(v < 0)
			v = 0;
		if(v > 0x100)
			v = 0x100;
		d[x] = (s[x] & 0xffffffu) | ((((s[x] >> 24) * (uint32_t)v) << 16) & 0xff000000u);
	}
}

// RGB32 <- ARGB32 where the mask byte is non-zero, for alpha >= 2: d + ((s - d) * ((a7 * inv) >> 8)) >> 7
static void Plain_Masked(uint32_t* d, const uint32_t* s, const uint8_t* g, int n, int inv)
{
	int x;
	for(x = 0; x < n; x++)
	{
		uint32_t sv = s[x];
		if(!g[x] || !(sv & 0xfe000000u))
			continue;
		d[x] = Mix7(d[x], sv, ((int)(sv >> 25) * inv) >> 8);
	}
}

/* RGB32 <- RGB32: v = (gray << param) + base; v <= 0 keeps d, v >= 0x100
 * takes s, otherwise d + (s - d) * (v >> 1) >> 7 */
static void Plain_ThroughGray(uint32_t* d, const uint32_t* s, const uint8_t* g, int n, int base, int param)
{
	int x;
	for(x = 0; x < n; x++)
	{
		int v = (g[x] << param) + base;
		if(v <= 0)
			continue;
		if(v >= 0x100)
			d[x] = s[x];
		else
			d[x] = Mix7(d[x], s[x], v >> 1);
	}
}

// RGB32 <- a colour: d += (c - d) * (g >> 1) >> 7 where g >= 2
static void Plain_ColourGray(uint32_t* d, const uint8_t* g, int n, uint32_t colour)
{
	int x;
	for(x = 0; x < n; x++)
		if(g[x] >> 1)
			d[x] = Mix7(d[x], colour, g[x] >> 1);
}

// ARGB32 <- a colour: "over" with alpha g, as Plain_OverAlpha
static void Plain_ColourGrayAlpha(uint32_t* d, const uint8_t* g, int n, uint32_t colour)
{
	int x;
	for(x = 0; x < n; x++)
	{
		unsigned sa = g[x], da, t, ra, fs, fd;
		int i, out;
		if(!sa)
			continue;
		if(sa == 0xff)
		{
			d[x] = (colour & 0xffffffu) | 0xff000000u;
			continue;
		}
		da = d[x] >> 24;
		t = ((0x100 - sa) * da) >> 8;
		ra = t + sa;
		fs = (sa << 8) / ra;
		fd = (t << 8) / ra;
		out = (int)(ra << 24);
		for(i = 0; i < 24; i += 8)
		{
			unsigned cc = (colour >> i) & 0xff, dc = (d[x] >> i) & 0xff;
			out |= (int)(((cc * fs + dc * fd) >> 8) & 0xff) << i;
		}
		d[x] = (uint32_t)out;
	}
}

// ---- a scaled picture --------------------------------------------------------------------------

/* n samples of a row of w pixels: the place's whole part is held to
 * 0x7fff and compared without a sign, so a place below 0 is outside; a
 * pixel outside reads as 0.  The fraction has 7 bits; all four bytes are
 * mixed: b + (a - b) * (128 - fx) >> 7. */
static void Plain_ScaleRow(uint32_t* out, int n, const uint32_t* row, int w, uint32_t x, uint32_t dx)
{
	int k, i;
	for(k = 0; k < n; k++, x += dx)
	{
		unsigned ux = x >> 16;
		int wa = 128 - (int)((x & 0xfe00) >> 9), v = 0;
		uint32_t pa, pb;
		if(ux > 0x7fff)
			ux = 0x7fff;
		pa = ux < (unsigned)w ? row[ux] : 0;
		pb = ux + 1 < (unsigned)w ? row[ux + 1] : 0;
		for(i = 0; i < 32; i += 8)
		{
			int a = (int)((pa >> i) & 0xff), b = (int)((pb >> i) & 0xff);
			v |= ((((a - b) * wa) >> 7) + b) << i;
		}
		out[k] = (uint32_t)v;
	}
}

// two such rows mixed, all four bytes: b + (a - b) * wa >> 7
static void Plain_MixRows(uint32_t* d, const uint32_t* pa, const uint32_t* pb, int n, int wa)
{
	int x, i;
	for(x = 0; x < n; x++)
	{
		int v = 0;
		for(i = 0; i < 32; i += 8)
		{
			int a = (int)((pa[x] >> i) & 0xff), b = (int)((pb[x] >> i) & 0xff);
			v |= Sat8((((a - b) * wa) >> 7) + b) << i;
		}
		d[x] = (uint32_t)v;
	}
}

// ---- overlay and hard light --------------------------------------------------------------------

/* The core of both effects: the "multiply below the middle, screen above"
 * curve on one lane; `sel` is the lane that chooses (d for overlay, s for
 * hard light).  The high branch is 255 - ((256 - s)(256 - d) >> 7), which
 * can reach -1 and is then saturated to 0 by packuswb. */
static inline int OverlayLane(int sc, int dc, int sel)
{
	if(sel > 127)
		return 255 - (((256 - sc) * (256 - dc)) >> 7);
	return (sc * dc) >> 7;
}

// full level, RGB32 <- RGB32: all four lanes replaced by the curve
static void Plain_OverlayFull(uint32_t* d, const uint32_t* s, int n, int bySource)
{
	int x, i;
	for(x = 0; x < n; x++)
	{
		uint32_t sv = s[x], dv = d[x], out = 0;
		for(i = 0; i < 32; i += 8)
		{
			int sc = (int)((sv >> i) & 0xff), dc = (int)((dv >> i) & 0xff);
			out |= (uint32_t)Sat8(OverlayLane(sc, dc, bySource ? sc : dc)) << i;
		}
		d[x] = out;
	}
}

/* level < 0x100, RGB32 <- RGB32
 *   d + ((ov - d) * w) >> 7   with the lane weights built from
 *   level * 0x80008000 + (level >> 1), i.e.
 *     lanes B, G : (level >> 1) + ((level & 1) << 15)
 *     lane  R    :  level >> 1
 *     lane  A    :  0
 * For odd levels the B and G weights have bit 15 set, which the signed
 * multiply treats as negative; the original shows this artefact and so
 * does this code (Mul7Lane truncates to 16 bits like pmullw). */
static void Plain_OverlayLevel(uint32_t* d, const uint32_t* s, int n, int level, int bySource)
{
	int w[4], x, i;
	w[0] = w[1] = (level >> 1) + ((level & 1) << 15);
	w[2] = level >> 1;
	w[3] = 0;
	for(x = 0; x < n; x++)
	{
		uint32_t sv = s[x], dv = d[x], out = 0;
		for(i = 0; i < 4; i++)
		{
			int sc = (int)((sv >> (8 * i)) & 0xff), dc = (int)((dv >> (8 * i)) & 0xff);
			int ov = OverlayLane(sc, dc, bySource ? sc : dc);
			int v = (int)(int16_t)(dc + Mul7Lane(ov - dc, w[i])); // paddw wraps
			out |= (uint32_t)Sat8(v) << (8 * i);
		}
		d[x] = out;
	}
}

// RGB32 <- ARGB32, alpha >= 2: d + ((ov - d) * w) >> 7 on B, G, R; the top byte keeps d's value
static void Plain_OverlayAlpha(uint32_t* d, const uint32_t* s, int n, int level, int bySource)
{
	int x, i;
	for(x = 0; x < n; x++)
	{
		uint32_t sv = s[x], dv = d[x], out = dv & 0xff000000u;
		int w;
		if(!(sv & 0xfe000000u))
			continue;
		w = AlphaWeight(sv, level);
		for(i = 0; i < 24; i += 8)
		{
			int sc = (int)((sv >> i) & 0xff), dc = (int)((dv >> i) & 0xff);
			int ov = OverlayLane(sc, dc, bySource ? sc : dc);
			out |= (uint32_t)Sat8(dc + Mul7Lane(ov - dc, w)) << i;
		}
		d[x] = out;
	}
}

// ---- the filters -------------------------------------------------------------------------------

// s + add per colour byte, saturated; the alpha byte is carried over
static void Plain_AddColour(uint32_t* d, const uint32_t* s, int n, const int* add)
{
	int x, i;
	for(x = 0; x < n; x++)
	{
		uint32_t sv = s[x];
		int out = (int)(sv & 0xff000000u);
		for(i = 0; i < 3; i++)
			out |= Sat8((int)((sv >> (8 * i)) & 0xff) + add[i]) << (8 * i);
		d[x] = (uint32_t)out;
	}
}

// (s * inv >> 8) + add per colour byte, saturated; the alpha byte is carried over
static void Plain_TintKeep(uint32_t* d, const uint32_t* s, int n, int inv, const int* add)
{
	int x, i;
	for(x = 0; x < n; x++)
	{
		uint32_t sv = s[x];
		int out = (int)(sv & 0xff000000u);
		for(i = 0; i < 3; i++)
			out |= Sat8((int)((((sv >> (8 * i)) & 0xff) * (unsigned)inv) >> 8) + add[i]) << (8 * i);
		d[x] = (uint32_t)out;
	}
}

// s + ((s ^ colour) - s) * l2 >> 7 per colour byte (the top byte keeps s's value)
static void Plain_XorTint(uint32_t* d, const uint32_t* s, int n, uint32_t colour, int l2)
{
	int x;
	for(x = 0; x < n; x++)
	{
		uint32_t sv = s[x];
		int i, out = (int)(sv & 0xff000000u);
		for(i = 0; i < 24; i += 8)
		{
			int sc = (int)((sv >> i) & 0xff), cc = (int)((colour >> i) & 0xff);
			out |= Sat8(((((sc ^ cc) - sc) * l2) >> 7) + sc) << i;
		}
		d[x] = (uint32_t)out;
	}
}

/* The monochrome tint: luma = (B*28 + G*151 + R*77) >> 9 selects a table
 * entry for each channel, added to src * inv >> 8; the top byte becomes
 * 0.  (The fast rows work the entry out from colour and level.) */
static void Plain_LumaTint(uint32_t* d, const uint32_t* s, int n, uint32_t colour, int level, const uint16_t* table)
{
	int inv = 0x100 - level, x;
	(void)colour;
	for(x = 0; x < n; x++)
	{
		uint32_t sv = s[x];
		int b = (int)(sv & 0xff), g = (int)((sv >> 8) & 0xff), r = (int)((sv >> 16) & 0xff);
		const uint16_t* t = table + 4 * ((b * 28 + g * 151 + r * 77) >> 9);
		int out = 0;
		out |= Sat8(((b * inv) >> 8) + t[0]);
		out |= Sat8(((g * inv) >> 8) + t[1]) << 8;
		out |= Sat8(((r * inv) >> 8) + t[2]) << 16;
		d[x] = (uint32_t)out; // top byte: 0 * inv + 0
	}
}

/* RGB32 toward a colour through a gray picture: v = (gray << param) +
 * base; v <= 0 gives the colour, v >= 0x100 leaves d, otherwise
 * colour + (d - colour) * (v >> 1) >> 7 with the top byte 0 */
static void Plain_TintGray(uint32_t* d, const uint8_t* g, int n, uint32_t colour, int base, int param)
{
	int x;
	for(x = 0; x < n; x++)
	{
		int v = (g[x] << param) + base, w, i, out;
		if(v <= 0)
		{
			d[x] = colour;
			continue;
		}
		if(v >= 0x100)
			continue;
		w = v >> 1;
		out = 0;
		for(i = 0; i < 24; i += 8)
		{
			int cc = (int)((colour >> i) & 0xff), dc = (int)((d[x] >> i) & 0xff);
			out |= Sat8((((dc - cc) * w) >> 7) + cc) << i;
		}
		d[x] = (uint32_t)out;
	}
}

// ---- the displacement and the blur -------------------------------------------------------------

/* A row read through a map of vectors (two 12.4 numbers a pixel).  The
 * vector becomes 13.3: kind 0 halves it; kind 1 scales it by the level,
 * (v * (level << 7)) >> 16; kind 2 mixes two maps, (v1 + (v2 - v1) *
 * level / 256) >> 1 with v1's lowest bit cleared first, in 16-bit
 * arithmetic. */
static void Plain_Displace(uint32_t* out, int n, const Bmp_t* src, int x, int y, const uint32_t* v1, const uint32_t* v2, int kind, int level)
{
	const int rowBytes = src->w * 4, totalBytes = src->h * src->pitch, rowOff = y * src->pitch, L = level << 7;
	int i;
	for(i = 0; i < n; i++)
	{
		int vx = (int16_t)(v1[i] & 0xffff), vy = (int16_t)(v1[i] >> 16), hx, hy;
		if(kind == 0)
		{
			hx = vx >> 1;
			hy = vy >> 1;
		}
		else if(kind == 1)
		{
			hx = (vx * L) >> 16;
			hy = (vy * L) >> 16;
		}
		else
		{
			int a1x = (int16_t)(vx & 0xfffe), a1y = (int16_t)(vy & 0xfffe);
			int tx = (int16_t)((int16_t)(v2[i] & 0xffff) - a1x), ty = (int16_t)((int16_t)(v2[i] >> 16) - a1y);
			hx = (int16_t)(((tx * L) >> 16) + (a1x >> 1));
			hy = (int16_t)(((ty * L) >> 16) + (a1y >> 1));
		}
		out[i] = Displace_Sample(src, rowOff, x + i, (uint32_t)(uint16_t)hx | (uint32_t)(uint16_t)hy << 16, rowBytes, totalBytes);
	}
}

// the average of a window from its sum, as the original's pmulhw has it: sum * q >> 16, then back up by the shift
static void Plain_BlurFinish(uint32_t* d, const uint64_t* sums, int n, int q, int shift)
{
	int x, c;
	for(x = 0; x < n; x++)
	{
		int out = 0;
		for(c = 0; c < 4; c++)
			out |= Sat8((((int)(int16_t)(uint16_t)(sums[x] >> (c * 16)) * q) >> 16) << shift) << (c * 8);
		d[x] = (uint32_t)out;
	}
}

// ---- the blends of the later builds (blit_later.c) ---------------------------------------------

// s + ((colour - s) * level >> 8) on B, G, R; the top byte becomes 0
static void Plain_TintLater(uint32_t* d, const uint32_t* s, int n, uint32_t colour, int level)
{
	int x, i;
	for(x = 0; x < n; x++)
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

/* The curve of overlay and hard light on one byte as the builds from
 * 1.614 on have it.  From 1.636 on (late; read from the 1.685.3
 * routine): 2(s + d) - 255 - (s * d >> 7) above the middle, where white
 * on middle gray gives 256.  Before: the curve of OverlayLane. */
static inline int CurveLater(int sc, int dc, int sel, int late)
{
	if(sel <= 127)
		return (sc * dc) >> 7;
	return late ? 2 * (sc + dc) - 255 - ((sc * dc) >> 7) : 255 - (((256 - sc) * (256 - dc)) >> 7);
}

// all four bytes replaced by the curve
static void Plain_OverlayFullLater(uint32_t* d, const uint32_t* s, int n, int bySource)
{
	int x, i;
	for(x = 0; x < n; x++)
	{
		uint32_t sv = s[x], dv = d[x], out = 0;
		for(i = 0; i < 32; i += 8)
		{
			int sc = (int)((sv >> i) & 0xff), dc = (int)((dv >> i) & 0xff);
			out |= (uint32_t)Sat8(CurveLater(sc, dc, bySource ? sc : dc, 1)) << i;
		}
		d[x] = out;
	}
}

// d + ((ov - d) * (level >> 1) >> 7), and from 1.636 on d + ((ov - d) * level >> 8), on B, G, R; the top byte keeps d's value
static void Plain_OverlayLevelLater(uint32_t* d, const uint32_t* s, int n, int level, int bySource, int late)
{
	int x, i;
	for(x = 0; x < n; x++)
	{
		uint32_t sv = s[x], dv = d[x], out = dv & 0xff000000u;
		for(i = 0; i < 24; i += 8)
		{
			int sc = (int)((sv >> i) & 0xff), dc = (int)((dv >> i) & 0xff);
			int ov = CurveLater(sc, dc, bySource ? sc : dc, late);
			out |= (uint32_t)Sat8(late ? dc + (((ov - dc) * level) >> 8) : dc + (((ov - dc) * (level >> 1)) >> 7)) << i;
		}
		d[x] = out;
	}
}

// the shift of a number that may be below 0, rounding down
static inline int ShiftDown(int v, int by)
{
	return v >= 0 ? v >> by : -((-v + (1 << by) - 1) >> by);
}

// d + ((ov - d) * (alpha * level >> 4) >> 12); the weight is 12 bits (a table by alpha in the original)
static void Plain_OverlayAlphaLater(uint32_t* d, const uint32_t* s, int n, int level, int bySource)
{
	int x, i;
	for(x = 0; x < n; x++)
	{
		uint32_t sv = s[x], dv = d[x], out = dv & 0xff000000u;
		int w = (level * (int)(sv >> 24)) >> 4;
		if(!(sv & 0xff000000u))
			continue;
		for(i = 0; i < 24; i += 8)
		{
			int sc = (int)((sv >> i) & 0xff), dc = (int)((dv >> i) & 0xff);
			out |= (uint32_t)Sat8(dc + ShiftDown((CurveLater(sc, dc, bySource ? sc : dc, 1) - dc) * w, 12)) << i;
		}
		d[x] = out;
	}
}

// s' = s * w >> 8 with w = alpha * level >> 8, then d + s' - (d * s' >> 8)
static void Plain_ScreenAlphaLater(uint32_t* d, const uint32_t* s, int n, int level)
{
	int x, i;
	for(x = 0; x < n; x++)
	{
		uint32_t sv = s[x], dv = d[x], out = dv & 0xff000000u;
		int w = ((int)(sv >> 24) * level) >> 8;
		if(!(sv & 0xff000000u))
			continue;
		for(i = 0; i < 24; i += 8)
		{
			int s2 = ((int)((sv >> i) & 0xff) * w) >> 8, dc = (int)((dv >> i) & 0xff);
			out |= (uint32_t)Sat8(dc + s2 - ((dc * s2) >> 8)) << i;
		}
		d[x] = out;
	}
}

// t = s * inv >> 8; k = alpha >> 1, and 128 for 127; d + ((t - d) * k >> 7); an alpha below 2 draws nothing
static void Plain_DimAlphaLater(uint32_t* d, const uint32_t* s, int n, int inv)
{
	int x, i;
	for(x = 0; x < n; x++)
	{
		uint32_t sv = s[x], dv = d[x], out = dv & 0xff000000u;
		int k = (int)(sv >> 25);
		if(!k)
			continue;
		if(k == 127)
			k = 128;
		for(i = 0; i < 24; i += 8)
		{
			int sc = (int)((sv >> i) & 0xff), dc = (int)((dv >> i) & 0xff);
			out |= (uint32_t)Sat8(dc + ShiftDown((((sc * inv) >> 8) - dc) * k, 7)) << i;
		}
		d[x] = out;
	}
}

// gray = (B * 28 + G * 151 + R * 77) >> 8, t = gray * colour >> 8, s + ((t - s) * (level >> 1) >> 7); the top byte becomes 0
static void Plain_LumaTintLater(uint32_t* d, const uint32_t* s, int n, uint32_t colour, int level)
{
	int x, i, w = level >> 1;
	for(x = 0; x < n; x++)
	{
		uint32_t sv = s[x], out = 0;
		int gray = (int)((sv & 0xff) * 28 + ((sv >> 8) & 0xff) * 151 + ((sv >> 16) & 0xff) * 77) >> 8;
		for(i = 0; i < 24; i += 8)
		{
			int sc = (int)((sv >> i) & 0xff), t = (gray * (int)((colour >> i) & 0xff)) >> 8;
			out |= (uint32_t)Sat8(sc + ShiftDown((t - sc) * w, 7)) << i;
		}
		d[x] = out;
	}
}

/* ARGB32 <- ARGB32, the pixels of a pair as the routines from 1.636 on do them (read from 1.685.3): the
 * rule below in single precision,
 *   sa = a * inv / 256,  t = d.a / 256 * (256 - sa),  ra = sa + t
 *   colour = (s * (int)(sa / ra * 256) + d * (int)(t / ra * 256)) >> 8,  alpha (int)ra
 * The originals multiply by the processor's approximate reciprocal of ra (RCPPS).  It has about 12 bits,
 * and its last bits differ from one processor to the next, so the originals' pixels do too.  OpenBGI
 * divides exactly: the sums the routine means, the same on every machine.  (Decided 2026-12-04; the probe
 * accepts either answer for the tests this touches.)  Every step is one operation on single-precision
 * numbers, written so that no compiler joins two of them: the fast rows do the same steps on lanes. */
static uint32_t OverPair(uint32_t sv, uint32_t dv, int inv)
{
	float sa = (float)(sv >> 24) * (0.00390625f * (float)inv), da = (float)(dv >> 24), t, ra, r; // (the source's alpha at the level: exact)
	int fs, fd, i;
	uint32_t out = 0;
	t = (float)((double)(da * 0.00390625f) * (double)(256.0f - sa));
	ra = t + sa;
	r = 1.0f / (ra == 0.0f ? 1.0f : ra);
	fs = (int)((float)((double)sa * (double)r) * 256.0f);
	fd = (int)((float)((double)t * (double)r) * 256.0f);
	for(i = 0; i < 24; i += 8)
	{
		uint32_t sc = (sv >> i) & 0xff, dc = (dv >> i) & 0xff;
		out |= ((((sc * (uint32_t)fs + dc * (uint32_t)fd) & 0xffffu) >> 8) & 0xff) << i;
	}
	return out | (uint32_t)Sat8((int)ra) << 24;
}

/* ARGB32 <- ARGB32 at inv / 256, from 1.614 on.  The alphas are kept in
 * 16 bits:
 *   sa = a * inv                       the source's
 *   t  = (0x10000 - sa) * d.a >> 8     what is left of the destination's
 *   ra = sa + t;  the alpha is ra >> 8
 *   colour = (s * (sa << 8) / ra + d * (t << 8) / ra) >> 8
 * A source alpha of 0 is passed over; an opaque source at inv 0x100 is
 * copied.  With pairs (1.636 on) the pixels go two at a time through
 * OverPair - both clear: nothing; both opaque and inv 0x100: copied -
 * and the rule above is left for the last pixel of an odd row. */
static void Plain_OverAlphaLater(uint32_t* d, const uint32_t* s, int n, int inv, int pairs)
{
	int x, i;
	for(x = 0; x < n; x++)
	{
		uint32_t sv = s[x], dv = d[x], out = 0;
		uint32_t sa, t, ra, fs, fd;
		if(pairs && x + 1 < n + (x & 1))
		{
			uint32_t other = s[x ^ 1];
			if(!((sv | other) & 0xff000000u))
				continue;
			d[x] = inv >= 0x100 && (sv & other) >> 24 == 0xff ? sv : OverPair(sv, dv, inv);
			continue;
		}
		if(!(sv & 0xff000000u))
			continue;
		if(inv >= 0x100 && (sv >> 24) == 0xff)
		{
			d[x] = sv;
			continue;
		}
		sa = (sv >> 24) * (uint32_t)inv;
		t = ((0x10000u - sa) * (dv >> 24)) >> 8;
		ra = sa + t;
		fs = (sa << 8) / ra; // (sa is above 0 here, so ra is)
		fd = (t << 8) / ra;
		for(i = 0; i < 24; i += 8)
		{
			uint32_t sc = (sv >> i) & 0xff, dc = (dv >> i) & 0xff;
			out |= (((sc * fs + dc * fd) >> 8) & 0xff) << i;
		}
		d[x] = out | (uint32_t)Sat8((int)(ra >> 8)) << 24;
	}
}

// every colour byte * (alpha >> 1) >> 7, the top byte 0; later: 128 for the alphas 254 and 255 (the table of 1.614 on: an opaque pixel keeps its colour)
static void Plain_Premultiply(uint32_t* d, const uint32_t* s, int n, int later)
{
	int x;
	for(x = 0; x < n; x++)
	{
		uint32_t v = s[x];
		uint32_t a = v >> 25;
		if(a == 127 && later)
			a = 128;
		d[x] = (((v & 0xff) * a) >> 7) | ((((v >> 8) & 0xff) * a) >> 7) << 8 | ((((v >> 16) & 0xff) * a) >> 7) << 16;
	}
}

const BlitRows_t kBlitRowsPlain = BLIT_ROWS("none", Plain);

#if BLIT_SIMD

// ---- four pixels at a time ---------------------------------------------------------------------

#define ROWS_TAIL kBlitRowsPlain
#include "blit_rows.inc"

const BlitRows_t kBlitRows = BLIT_ROWS(BLIT_SIMD_NAME, Fast);

#else

const BlitRows_t kBlitRows = BLIT_ROWS("none", Plain);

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
