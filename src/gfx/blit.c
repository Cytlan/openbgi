/*
 * This file is part of OpenBGI (https://openbgi.net).
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * blit.c - the effect routines of Bmp_BlitEffect (src/include/bgi/gfx/bitmap.h):
 * copies, alpha blending, cross fades, additive drawing, punch-through,
 * dimming and tinting.  The arithmetic blend modes (subtract, multiply,
 * screen, overlay ...) are in blit_modes.c; the filters, gray conversions
 * and the blit through a gray map in blit_filter.c; the displacement and
 * blur in blit_displace.c; the ripples in blit_ripple.c; the rotation,
 * scaled copy and mosaic in blit_rotate.c; the masks, wipes, transforms
 * and skew in blit_xform.c; the whole-picture scalers in blit_scale.c.
 *
 * Reading guide for the pixel formats
 *   RGB16   : 16-bit words, R = bits 10..14, G = 5..9, B = 0..4
 *   RGB32   : bytes B, G, R, x
 *   ARGB32  : bytes B, G, R, A
 * "level" is 0..0x100; the MMX code of the original scales through
 * tables that hold level >> 1 or (i * level) >> 8 in 16-bit lanes and then
 * shifts by 7 or 8; the C code below repeats those exact steps.
 *
 * All multiplies that the original performs with pmullw/psraw (signed
 * 16-bit lanes) are done here in int with an arithmetic shift right, which
 * yields the same floor division for negative intermediates.
 *
 * None of the routines clips or checks sizes: the caller hands them two
 * views of the same size (Bmp_Blit does that for a positioned blit).  A
 * routine given a mode combination it does not implement draws nothing.
 */
#include "blit_internal.h"

// ========================================================================
// 0x80 raw copy and 0x00 alpha copy
// ========================================================================

// ARGB32 <- RGB32: the colour bytes with the alpha forced to 0xff
static void Copy32_SetAlpha(Bmp_t* dst, const Bmp_t* src)
{
	int y, x;
	for(y = 0; y < src->h; y++)
	{
		const uint32_t* s = (const uint32_t*)ROW(src, y);
		uint32_t* d = (uint32_t*)ROW(dst, y);
		for(x = 0; x < src->w; x++)
			d[x] = s[x] | 0xff000000u;
	}
}

// RGB32 <- ARGB32: every colour byte * (alpha >> 1) >> 7, the top byte -> 0; from 1.614 on 128 for an alpha of 254 and 255
static void Copy32_Premultiply(Bmp_t* dst, const Bmp_t* src)
{
	const BlitRows_t* rows = BlitRows_Current();
	int y;
	for(y = 0; y < src->h; y++) // (the table of the later builds has 128 at its last place: an opaque pixel keeps its colour)
		rows->premultiply((uint32_t*)ROW(dst, y), (const uint32_t*)ROW(src, y), src->w, gBlitArithmetic >= BLIT_ARITH_614);
}

/* Effect 0x80: a raw copy between equal modes; between the two 32-bit
 * modes the alpha is added (0xff) or multiplied into the colour. */
void Blit_Copy(Bmp_t* dst, const Bmp_t* src)
{
	if(dst->mode == src->mode)
		Bmp_CopyRect(dst, src);
	else if(src->mode == PM_RGB32)
		Copy32_SetAlpha(dst, src); // ARGB32 <- RGB32
	else if(src->mode == PM_ARGB32)
		Copy32_Premultiply(dst, src); // RGB32 <- ARGB32
}

// RGB16 <- RGB16: copy the non-zero pixels (0 is the colour key)
static void AlphaCopy16(Bmp_t* dst, const Bmp_t* src)
{
	int y, x;
	for(y = 0; y < src->h; y++)
	{
		const uint16_t* s = (const uint16_t*)ROW(src, y);
		uint16_t* d = (uint16_t*)ROW(dst, y);
		for(x = src->w - 1; x >= 0; x--)
			if(s[x])
				d[x] = s[x];
	}
}

/* Whether a pixel with alpha 0xfe or 0xff is copied as it is into an RGB32
 * target (Blit_SetOpaqueCopy).  The builds 1.66 to 1.69/486 blend every
 * pixel with the weight (a >> 1) / 128, which is 127 / 128 at most: white
 * comes out as fd fd fd.  The builds before and after them copy such a
 * pixel.  One engine draws at a time, so the choice is the program's. */
static int gOpaqueCopy;

void Blit_SetOpaqueCopy(int on)
{
	gOpaqueCopy = on;
}

/* RGB32 <- ARGB32: d += (s - d) * (a >> 1) >> 7 for pixels with
 * alpha >= 2 (lanes B G R; the top byte keeps d's value) */
static void AlphaCopy32_To1(Bmp_t* dst, const Bmp_t* src)
{
	const BlitRows_t* rows = BlitRows_Current();
	int y;
	for(y = 0; y < src->h; y++)
	{
		uint32_t* d = (uint32_t*)ROW(dst, y);
		const uint32_t* s = (const uint32_t*)ROW(src, y);
		rows->alphaCopy(d, s, src->w);
		if(gOpaqueCopy)
		{
			int x;
			for(x = 0; x < src->w; x++)
				if(s[x] >= 0xfe000000u)
					d[x] = (d[x] & 0xff000000u) | (s[x] & 0x00ffffffu);
		}
	}
}

// ARGB32 <- ARGB32: "over" with the destination alpha (the rows' overAlpha)
static void AlphaCopy32_To2(Bmp_t* dst, const Bmp_t* src)
{
	const BlitRows_t* rows = BlitRows_Current();
	int y;
	for(y = 0; y < src->h; y++)
		rows->overAlpha((uint32_t*)ROW(dst, y), (const uint32_t*)ROW(src, y), src->w);
}

/* Effect 0x00: the copy that honours transparency - the colour key 0 of
 * RGB16 and the alpha of ARGB32.  RGB16 <- RGB16, RGB32 <- RGB32 (a plain
 * copy), ARGB32 <- RGB32 (alpha 0xff), RGB32 <- ARGB32 and ARGB32 <-
 * ARGB32 (composited). */
void Blit_AlphaCopy(Bmp_t* dst, const Bmp_t* src)
{
	switch(src->mode)
	{
		case PM_RGB16:
			AlphaCopy16(dst, src);
			break;
		case PM_RGB32:
			if(dst->mode == PM_RGB32)
				Bmp_CopyRect(dst, src);
			else if(dst->mode == PM_ARGB32)
				Copy32_SetAlpha(dst, src);
			break;
		case PM_ARGB32:
			if(dst->mode == PM_RGB32)
				AlphaCopy32_To1(dst, src);
			else if(dst->mode == PM_ARGB32)
			{
				if(gBlitArithmetic >= BLIT_ARITH_614)
					Later_OverAlphaLevel(dst, src, 0x100);
				else
					AlphaCopy32_To2(dst, src);
			}
			break;
		default:
			break;
	}
}

// ========================================================================
// 0x01 / 0x20 blend (level = transparency) and 0xF0 over
// ========================================================================

/* RGB16 <- RGB16 blend: (s * inv + d * level) >> 8 per channel,
 * computed on the masked channel bits; skipZero skips source pixels that
 * are 0 (effect 0x01), 0xF0 draws them too */
static void Blend16(Bmp_t* dst, const Bmp_t* src, int level, int skipZero)
{
	int inv = 0x100 - level, y, x;
	for(y = 0; y < src->h; y++)
	{
		const uint16_t* s = (const uint16_t*)ROW(src, y);
		uint16_t* d = (uint16_t*)ROW(dst, y);
		for(x = src->w - 1; x >= 0; x--)
		{
			unsigned sv = s[x], dv = d[x], g, r, b;
			if(skipZero && sv == 0)
				continue;
			g = ((((sv & 0x3e0) * inv) + ((dv & 0x3e0) * level)) >> 8) & 0x3e0;
			r = ((((sv & 0x7c00) * inv) + ((dv & 0x7c00) * level)) >> 8) & 0x7c00;
			b = (((sv & 0x1f) * inv) + ((dv & 0x1f) * level)) >> 8;
			d[x] = (uint16_t)(g + r + b);
		}
	}
}

/* 32-bit <- 32-bit blend ignoring alpha: every byte becomes
 * s + ((d - s) * (level >> 1) >> 7); the top byte of the destination is
 * replaced by the source's (its lane multiplies by 0) */
static void Blend32_Plain(Bmp_t* dst, const Bmp_t* src, int level)
{
	const BlitRows_t* rows = ROWS_FOR(level >= 0 && level <= 0x100);
	int l2 = level >> 1, y;
	for(y = 0; y < src->h; y++)
		rows->blendPlain((uint32_t*)ROW(dst, y), (const uint32_t*)ROW(src, y), src->w, l2);
}

/* ARGB32 <- RGB32 blend: the source is opaque with weight
 * inv = 0x100 - level; the destination alpha takes part as in
 * AlphaCopy32_To2, with 16-bit fractions */
static void Blend32_1to2(Bmp_t* dst, const Bmp_t* src, int level)
{
	unsigned inv = (unsigned)(0x100 - level), sw = inv * 255; // source weight, 8.8
	int y, x;
	for(y = 0; y < src->h; y++)
	{
		const uint32_t* s = (const uint32_t*)ROW(src, y);
		uint32_t* d = (uint32_t*)ROW(dst, y);
		for(x = 0; x < src->w; x++)
		{
			uint32_t sv = s[x], dv = d[x];
			unsigned da = dv >> 24;
			unsigned dw = ((0x10000 - sw) * da) >> 8;
			unsigned total = dw + sw;
			unsigned fs = (sw << 16) / total, fd = (dw << 16) / total;
			int i, out = (int)((total >> 8) << 24);
			for(i = 0; i < 24; i += 8)
			{
				unsigned sc = (sv >> i) & 0xff, dc = (dv >> i) & 0xff;
				out |= (int)(((sc * fs + dc * fd) >> 16) & 0xff) << i;
			}
			d[x] = (uint32_t)out;
		}
	}
}

// RGB32 <- ARGB32 blend: d += (s - d) * w >> 7 with w = ((a >> 1) * inv) >> 8, alpha >= 2 only
static void Blend32_2to1(Bmp_t* dst, const Bmp_t* src, int level)
{
	const BlitRows_t* rows = ROWS_FOR(level >= 0 && level <= 0x100);
	int inv = 0x100 - level, y;
	for(y = 0; y < src->h; y++)
		rows->blendAlpha((uint32_t*)ROW(dst, y), (const uint32_t*)ROW(src, y), src->w, inv);
}

/* ARGB32 <- ARGB32 blend: "over" (AlphaCopy32_To2) with the source alpha
 * first scaled by inv = 0x100 - level; a result alpha of 0 is bumped to 1
 * before the divisions */
static void Blend32_2to2(Bmp_t* dst, const Bmp_t* src, int level)
{
	const BlitRows_t* rows = ROWS_FOR(level >= 0 && level <= 0x100);
	int y;
	if(gBlitArithmetic >= BLIT_ARITH_614 && level >= 0 && level <= 0x100)
	{
		Later_OverAlphaLevel(dst, src, 0x100 - level);
		return;
	}
	for(y = 0; y < src->h; y++)
		rows->overAlphaLevel((uint32_t*)ROW(dst, y), (const uint32_t*)ROW(src, y), src->w, 0x100 - level);
}

/* Effects 0x01 / 0x20: src over dst at transparency `level` (0 opaque:
 * Blit_AlphaCopy; 0x100 and above: nothing).  RGB16 <- RGB16 (colour key
 * 0), RGB32 <- RGB32, ARGB32 <- RGB32, RGB32 <- ARGB32, ARGB32 <-
 * ARGB32. */
void Blit_Blend(Bmp_t* dst, const Bmp_t* src, int level)
{
	if(level <= 0)
	{
		Blit_AlphaCopy(dst, src);
		return;
	}
	if(level >= 0x100)
		return;
	switch(src->mode)
	{
		case PM_RGB16:
			if(dst->mode == PM_RGB16)
				Blend16(dst, src, level, 1);
			break;
		case PM_RGB32:
			if(dst->mode == PM_RGB32)
				Blend32_Plain(dst, src, level);
			else if(dst->mode == PM_ARGB32)
				Blend32_1to2(dst, src, level);
			break;
		case PM_ARGB32:
			if(dst->mode == PM_RGB32)
				Blend32_2to1(dst, src, level);
			else if(dst->mode == PM_ARGB32)
				Blend32_2to2(dst, src, level);
			break;
		default:
			break;
	}
}

/* Effect 0xF0: the blend without the colour key / alpha - every pixel is
 * mixed by `level` (0: Blit_Copy; 0x100 and above: nothing).  RGB16 and
 * the two 32-bit modes (Blend32_Plain, whatever the destination mode). */
void Blit_Over(Bmp_t* dst, const Bmp_t* src, int level)
{
	if(level <= 0)
	{
		Blit_Copy(dst, src);
		return;
	}
	if(level >= 0x100)
		return;
	if(src->mode == PM_RGB16)
		Blend16(dst, src, level, 0);
	else if(src->mode == PM_RGB32 || src->mode == PM_ARGB32)
		Blend32_Plain(dst, src, level);
}

// ========================================================================
// cross fades (sprite drawing mode 1)
// ========================================================================

/* dst (RGB32) = lerp(a * alpha_a, b * alpha_b, ratio) over dst,
 * with both alphas scaled by inv = 0x100 - level: with va, vb the scaled
 * alphas and ra their lerp, the colour is lerp(a * va, b * vb, ratio) +
 * d * (256 - ra) / 256 */
static void Crossfade32(Bmp_t* dst, const Bmp_t* a, const Bmp_t* b, int ratio, int level)
{
	const BlitRows_t* rows = ROWS_FOR(level >= 0 && level <= 0x100 && ratio >= 0 && ratio <= 0x100);
	int inv = 0x100 - level, y;
	for(y = 0; y < a->h; y++)
		rows->crossfade((uint32_t*)ROW(dst, y), (const uint32_t*)ROW(a, y), (const uint32_t*)ROW(b, y), a->w, ratio, inv);
}

/* Draw the cross fade of two ARGB32 pictures (ratio 0 = a, 0x100 = b) over
 * an RGB32 destination at transparency `level`; a level of 0x100 or more
 * draws nothing.  0 ok, 9 a or b is not ARGB32, 0xa dst is not RGB32. */
int Blit_Crossfade(Bmp_t* dst, const Bmp_t* a, const Bmp_t* b, int ratio, int level)
{
	if(dst->mode != PM_RGB32)
		return 0xa;
	if(a->mode != PM_ARGB32 || b->mode != PM_ARGB32)
		return 9;
	if((unsigned)level < 0x100u)
		Crossfade32(dst, a, b, ratio, level);
	return 0;
}

// RGB32: tmp = a + ((b - a) * ratio >> 8), all four bytes
static void CrossfadeTo32(Bmp_t* tmp, const Bmp_t* a, const Bmp_t* b, int ratio)
{
	const BlitRows_t* rows = ROWS_FOR(ratio >= 0 && ratio <= 0x100);
	int y;
	for(y = 0; y < a->h; y++)
		rows->crossfadeTo((uint32_t*)ROW(tmp, y), (const uint32_t*)ROW(a, y), (const uint32_t*)ROW(b, y), a->w, ratio);
}

/* ARGB32: alpha-weighted mix of a and b.  wa = alpha_a * (256 - ratio),
 * wb = alpha_b * ratio; the result alpha is (wa + wb) >> 8 (a 16-bit lane,
 * zero when both weights are) and the colour b + (a - b) * w >> 7 with
 * w = wa * 128 / (wa + wb) */
static void CrossfadeTo32A(Bmp_t* tmp, const Bmp_t* a, const Bmp_t* b, int ratio)
{
	const BlitRows_t* rows = ROWS_FOR(ratio >= 0 && ratio <= 0x100);
	int y;
	for(y = 0; y < a->h; y++)
		rows->crossfadeToAlpha((uint32_t*)ROW(tmp, y), (const uint32_t*)ROW(a, y), (const uint32_t*)ROW(b, y), a->w, ratio);
}

/* Write the cross fade of a and b (ratio 0 = a, 0x100 = b) into tmp; all
 * three must share one mode, RGB32 (a plain lerp) or ARGB32 (weighted by
 * the alphas).  0 ok, 9 the modes differ, 0xa tmp is not 32-bit. */
int Blit_CrossfadeTo(Bmp_t* tmp, const Bmp_t* a, const Bmp_t* b, int ratio)
{
	if(tmp->mode != PM_RGB32 && tmp->mode != PM_ARGB32)
		return 0xa;
	if(a->mode != b->mode || a->mode != tmp->mode)
		return 9;
	if(tmp->mode == PM_RGB32)
		CrossfadeTo32(tmp, a, b, ratio);
	else
		CrossfadeTo32A(tmp, a, b, ratio);
	return 0;
}

// ========================================================================
// 0x02 / 0x21 additive
// ========================================================================

/* RGB16 <- RGB16: d += (s * level) >> 8 per channel, saturated, skipping
 * zero source pixels */
static void Add16(Bmp_t* dst, const Bmp_t* src, int level)
{
	int y, x;
	for(y = 0; y < src->h; y++)
	{
		const uint16_t* s = (const uint16_t*)ROW(src, y);
		uint16_t* d = (uint16_t*)ROW(dst, y);
		for(x = src->w - 1; x >= 0; x--)
		{
			unsigned sv = s[x], dv = d[x], b, g, r;
			if(sv == 0)
				continue;
			b = (((sv & 0x1f) * level) >> 8) + (dv & 0x1f);
			if(b >= 0x20)
				b = 0x1f;
			g = (((sv & 0x3e0) * level) >> 8) + (dv & 0x3e0);
			g = g >= 0x400 ? 0x3e0 : (g & 0x3e0);
			r = (((sv & 0x7c00) * level) >> 8) + (dv & 0x7c00);
			r = r >= 0x8000 ? 0x7c00 : (r & 0x7c00);
			d[x] = (uint16_t)(b + g + r);
		}
	}
}

/* 32-bit <- RGB32: bytes B G R += (s * level) >> 8
 * (saturated) when the source is not black; ARGB32 destinations also add
 * level to the alpha byte */
static void Add32_From1(Bmp_t* dst, const Bmp_t* src, int level, int withAlpha)
{
	int y, x;
	if(level <= 0x100)
	{ // (the scaled colour stays a byte: three lanes at once)
		const BlitRows_t* rows = ROWS_FOR(level >= 0);
		uint32_t top = withAlpha ? (uint32_t)(level > 0xff ? 0xff : level) << 24 : 0;
		for(y = 0; y < src->h; y++)
			rows->addPlain((uint32_t*)ROW(dst, y), (const uint32_t*)ROW(src, y), src->w, level, top);
		return;
	}
	for(y = 0; y < src->h; y++)
	{
		const uint8_t* s = ROW(src, y);
		uint8_t* d = ROW(dst, y);
		for(x = 0; x < src->w; x++, s += 4, d += 4)
		{
			int i;
			if(s[0] + s[1] + s[2] <= 0)
				continue;
			for(i = 0; i < 3; i++)
			{
				int v = ((s[i] * level) >> 8) + d[i];
				d[i] = (uint8_t)(v >= 0x100 ? 0xff : v);
			}
			if(withAlpha)
			{
				int v = d[3] + level;
				d[3] = (uint8_t)(v >= 0x100 ? 0xff : v);
			}
		}
	}
}

/* 32-bit <- ARGB32: d += Sat8((s * w(a)) >> 7) where
 * w(a) = ((a >> 1) * level) >> 8 (or a >> 1 when level is 0x100), for
 * pixels with alpha >= 2.  An ARGB32 destination adds min(255, 2 * w) to
 * its alpha; an RGB32 one keeps its top byte. */
static void Add32_From2(Bmp_t* dst, const Bmp_t* src, int level, int withAlpha)
{
	const BlitRows_t* rows = ROWS_FOR(level >= 0);
	int y;
	if(gBlitEarly && (withAlpha || gBlitEarly == 2))
	{
		Early_AddAlpha(dst, src, level, 1);
		return;
	}
	if(withAlpha && gBlitArithmetic >= BLIT_ARITH_614)
	{
		// from 1.614 on the target's alpha grows by a * (level >> 1) >> 7; the colours are as before
		uint8_t* was = (uint8_t*)BGI_Alloc((size_t)(src->w > 0 ? src->w : 1));
		int x, half = (level > 0x100 ? 0x100 : level) >> 1;
		for(y = 0; y < src->h; y++)
		{
			uint32_t* d = (uint32_t*)ROW(dst, y);
			const uint32_t* s = (const uint32_t*)ROW(src, y);
			for(x = 0; x < src->w; x++)
				was[x] = (uint8_t)(d[x] >> 24);
			rows->addAlpha(d, s, src->w, level, withAlpha);
			for(x = 0; x < src->w; x++)
			{
				// an alpha below 2 adds nothing: on 1.614 to 1.622 for every pixel, from 1.636 on only for the last
				// pixel of an odd row (in the pairs an alpha of 1 counts)
				unsigned sa = s[x] >> 24;
				int alone = gBlitArithmetic < BLIT_ARITH_636 || ((src->w & 1) && x == src->w - 1);
				unsigned a = was[x] + (sa < 2 && alone ? 0 : (sa * (unsigned)half) >> 7);
				d[x] = (d[x] & 0x00ffffffu) | (uint32_t)(a > 255 ? 255 : a) << 24;
			}
		}
		BGI_Free(was);
		return;
	}
	for(y = 0; y < src->h; y++)
		rows->addAlpha((uint32_t*)ROW(dst, y), (const uint32_t*)ROW(src, y), src->w, level, withAlpha);
}

/* Effects 0x02 / 0x21: add src scaled by `level` / 256 to dst with
 * saturation (level 0: nothing).  RGB16 <- RGB16 and every 32-bit
 * combination; an ARGB32 source is weighted by its alpha. */
void Blit_Add(Bmp_t* dst, const Bmp_t* src, int level)
{
	if(level <= 0)
		return;
	switch(src->mode)
	{
		case PM_RGB16:
			Add16(dst, src, level);
			break;
		case PM_RGB32:
			if(dst->mode == PM_RGB32)
				Add32_From1(dst, src, level, 0);
			else if(dst->mode == PM_ARGB32)
				Add32_From1(dst, src, level, 1);
			break;
		case PM_ARGB32:
			if(dst->mode == PM_RGB32)
				Add32_From2(dst, src, level, 0);
			else if(dst->mode == PM_ARGB32)
				Add32_From2(dst, src, level, 1);
			break;
		default:
			break;
	}
}

// ========================================================================
// 0x40 punch, 0x41 clear
// ========================================================================

/* Effect 0x40: clear the destination (to 0) where the source is set -
 * non-zero for RGB16, not black for RGB32.  For ARGB32 sources `level`
 * selects the test: non-zero alpha (level != 0) or alpha == 0xff (level
 * == 0).  32-bit sources need a 32-bit destination. */
void Blit_Punch(Bmp_t* dst, const Bmp_t* src, int level)
{
	int y, x;
	switch(src->mode)
	{
		case PM_RGB16:
			for(y = 0; y < src->h; y++)
			{
				const uint16_t* s = (const uint16_t*)ROW(src, y);
				uint16_t* d = (uint16_t*)ROW(dst, y);
				for(x = src->w - 1; x >= 0; x--)
					if(s[x])
						d[x] = 0;
			}
			break;
		case PM_RGB32:
			if(dst->mode != PM_RGB32 && dst->mode != PM_ARGB32)
				return;
			for(y = 0; y < src->h; y++)
			{
				const uint8_t* s = ROW(src, y);
				uint32_t* d = (uint32_t*)ROW(dst, y);
				for(x = 0; x < src->w; x++, s += 4)
					if(s[0] + s[1] + s[2] > 0)
						d[x] = 0;
			}
			break;
		case PM_ARGB32:
			if(dst->mode != PM_RGB32 && dst->mode != PM_ARGB32)
				return;
			for(y = 0; y < src->h; y++)
			{
				const uint32_t* s = (const uint32_t*)ROW(src, y);
				uint32_t* d = (uint32_t*)ROW(dst, y);
				for(x = 0; x < src->w; x++)
				{
					int hit = level ? (s[x] & 0xff000000u) != 0 : (s[x] >> 24) == 0xff;
					if(hit)
						d[x] = 0;
				}
			}
			break;
		default:
			break;
	}
}

// effect 0x41: zero the destination over the rectangle common to the two views (any mode)
void Blit_Fx41(Bmp_t* dst, const Bmp_t* src)
{
	Rect_t a, b;
	Rect_FromBmp(&a, dst);
	Rect_FromBmp(&b, src);
	if(Rect_Clip(&a, &b))
		Bmp_Clear(dst, &a);
}

// ========================================================================
// 0x05 / 0xC0 dim and 0xC1 tint
// ========================================================================

// RGB32 <- RGB32: d = (s * inv) >> 8 per colour byte with inv = 0x100 - level, top byte -> 0
static void Dim32(Bmp_t* dst, const Bmp_t* src, int level)
{
	const BlitRows_t* rows = ROWS_FOR(level >= 0 && level <= 0x100);
	int inv = 0x100 - level, y;
	for(y = 0; y < src->h; y++)
		rows->dim((uint32_t*)ROW(dst, y), (const uint32_t*)ROW(src, y), src->w, inv);
}

// RGB32 <- ARGB32: d += ((s * inv >> 8) - d) * (a >> 1) >> 7 for alpha >= 2; the top byte keeps d's value
static void Dim32_2to1(Bmp_t* dst, const Bmp_t* src, int level)
{
	const BlitRows_t* rows = ROWS_FOR(level >= 0 && level < 0x100);
	int inv = 0x100 - level, y;
	for(y = 0; y < src->h; y++)
		rows->dimAlpha((uint32_t*)ROW(dst, y), (const uint32_t*)ROW(src, y), src->w, inv);
}

/* ARGB32 <- ARGB32 dim: "over" compositing (the alphas as in
 * AlphaCopy32_To2) with the source's colour weight reduced by inv =
 * 0x100 - level; pixels with alpha 0 are skipped */
static void Dim32_2to2(Bmp_t* dst, const Bmp_t* src, int level)
{
	unsigned inv = (unsigned)(0x100 - level);
	int y, x;
	for(y = 0; y < src->h; y++)
	{
		const uint8_t* s = ROW(src, y);
		uint8_t* d = ROW(dst, y);
		for(x = 0; x < src->w; x++, s += 4, d += 4)
		{
			unsigned sa, da, ws, wd, total, fs, fd;
			int i;
			if(!(s[3]))
				continue;
			sa = s[3];
			da = d[3];
			ws = sa * inv;          // source weight * 256
			wd = (0x100 - sa) * da; // destination weight * 256
			total = (sa << 8) + wd;
			fs = (ws << 16) / total;
			fd = (wd << 16) / total;
			for(i = 0; i < 3; i++)
				d[i] = (uint8_t)((s[i] * fs + d[i] * fd) >> 16);
			d[3] = (uint8_t)(total >> 8);
		}
	}
}

/* Effects 0x05 / 0xC0: src darkened toward black by `level` / 256 (0:
 * Blit_Copy).  RGB16 <- RGB16 (Blit_Tint with black), RGB32 <- RGB32
 * (level 0x100 clears), RGB32 <- ARGB32 and ARGB32 <- ARGB32 (composited
 * with the alpha). */
static int gDimClears;

// the dim's two special builds: 1 = 1.66, where the level 256 and above sets the target to 0, whatever the two
// pictures are; 2 = 1.29, where the level 0 is no copy
void Blit_SetDimClears(int on)
{
	gDimClears = on;
}

void Blit_Dim(Bmp_t* dst, const Bmp_t* src, int level)
{
	if(level <= 0 && gDimClears != 2)
	{
		Blit_Copy(dst, src);
		return;
	}
	if(level < 0)
		level = 0; // (1.29 has no case for the level 0: its routines run with it, which blends by the alpha)
	if(gDimClears == 1 && level >= 0x100)
	{
		int y;
		for(y = 0; y < dst->h; y++) // (read from the 1.66 routine: it clears the target and looks at no pixel mode)
			memset(ROW(dst, y), 0, (size_t)dst->w * (size_t)dst->bpp);
		return;
	}
	switch(src->mode)
	{
		case PM_RGB16:
			if(dst->mode == PM_RGB16)
				Blit_Tint(dst, src, 0, level); // Blit_Tint16 with black
			break;
		case PM_RGB32:
			if(dst->mode != PM_RGB32)
				return;
			if(level >= 0x100)
				Bmp_Clear(dst, NULL);
			else
				Dim32(dst, src, level);
			break;
		case PM_ARGB32:
			if(dst->mode == PM_RGB32 && gBlitArithmetic >= BLIT_ARITH_636 && level <= 0x100)
				Later_DimAlpha(dst, src, 0x100 - level);
			else if(dst->mode == PM_RGB32)
				Dim32_2to1(dst, src, level);
			else if(dst->mode == PM_ARGB32)
				Dim32_2to2(dst, src, level);
			break;
		default:
			break;
	}
}

// RGB16 <- RGB16: (s * inv + colour * level) >> 8 per channel, the colour packed to 5-5-5
static void Tint16(Bmp_t* dst, const Bmp_t* src, uint32_t colour, int level)
{
	int inv = 0x100 - level, y, x;
	unsigned cb = ((colour >> 3) & 0x1f) * (unsigned)level;
	unsigned cg = ((colour >> 6) & 0x3e0) * (unsigned)level;
	unsigned cr = ((colour >> 9) & 0x7c00) * (unsigned)level;
	for(y = 0; y < src->h; y++)
	{
		const uint16_t* s = (const uint16_t*)ROW(src, y);
		uint16_t* d = (uint16_t*)ROW(dst, y);
		for(x = src->w - 1; x >= 0; x--)
		{
			unsigned sv = s[x];
			unsigned g = (((sv & 0x3e0) * inv + cg) >> 8) & 0x3e0;
			unsigned r = (((sv & 0x7c00) * inv + cr) >> 8) & 0x7c00;
			unsigned b = ((sv & 0x1f) * inv + cb) >> 8;
			d[x] = (uint16_t)(g + r + b);
		}
	}
}

/* RGB32 <- RGB32: ((s * inv) >> 8) + ((colour * level) >> 8)
 * per colour byte (saturated), top byte -> 0 */
static void Tint32(Bmp_t* dst, const Bmp_t* src, uint32_t colour, int level)
{
	const BlitRows_t* rows = ROWS_FOR(level >= 0 && level <= 0x100);
	int y;
	for(y = 0; y < src->h; y++)
		rows->tint((uint32_t*)ROW(dst, y), (const uint32_t*)ROW(src, y), src->w, colour, level);
}

/* Effect 0xC1 (with colour 0xFFFFFF) and filter kind 0: dst = src blended
 * toward `colour` (0x00RRGGBB) by `level` / 256.  RGB16 <- RGB16 and
 * RGB32 <- RGB32 only; a black colour is the plain dim. */
void Blit_Tint(Bmp_t* dst, const Bmp_t* src, uint32_t colour, int level)
{
	if(src->mode == PM_RGB16)
	{
		if(dst->mode == PM_RGB16)
			Tint16(dst, src, colour, level);
	}
	else if(src->mode == PM_RGB32 && dst->mode == PM_RGB32)
	{
		if(colour == 0)
			Dim32(dst, src, level);
		else if(gBlitArithmetic >= BLIT_ARITH_636 && level >= 0 && level <= 0x100)
			Later_Tint(dst, src, colour, level);
		else
			Tint32(dst, src, colour, level);
	}
}
