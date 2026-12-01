/*
 * This file is part of OpenBGI (https://openbgi.net).
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * blit_sample.h - one sample of a 32-bit picture at a 16.16 position,
 *                 smooth (four pixels, 4-bit fractions) or nearest: what
 *                 a turned or scaled picture is made of (blit_xform.c),
 *                 and the plain form of the rows that take many of them
 *                 (blit_rows.c)
 */
#ifndef BGI_GFX_BLIT_SAMPLE_H_
#define BGI_GFX_BLIT_SAMPLE_H_

#include "blit_internal.h"

#define PIX32(b, x, y) (*(const uint32_t*)(ROW(b, y) + (size_t)(x) * 4))

// source position of destination pixel (i, j), 16.16
typedef struct XformPos
{
	int32_t x, y;
} XformPos_t;

/* 4-bit bilinear sample of a 32-bit picture at the 16.16 position; `lanes`
 * receives B, G, R, A (0 .. 255).  The neighbourhood is read with the
 * rules of the original's smooth samplers: integer parts of -2 and below,
 * or at or beyond the far edge, give a black/transparent sample; a part
 * of -1 or of w - 1 / h - 1 blends with black on that side. */
static inline void Xform_Sample(const Bmp_t* src, XformPos_t p, int lanes[4])
{
	int x = p.x >> 16, y = p.y >> 16;
	int fx = (p.x >> 12) & 15, fy = (p.y >> 12) & 15;
	int w = src->w, h = src->h, i;
	uint32_t p00 = 0, p01 = 0, p10 = 0, p11 = 0;

	lanes[0] = lanes[1] = lanes[2] = lanes[3] = 0;
	if(y <= -2 || x <= -2 || y >= h)
		return;
	if(y >= 0)
	{
		if(x >= w)
			return;
		if(x >= 0)
			p00 = PIX32(src, x, y);
		if(x + 1 < w)
			p01 = PIX32(src, x + 1, y);
	}
	if(y + 1 < h)
	{
		if(fy == 0)
		{ // one row is enough
			for(i = 0; i < 4; i++)
			{
				int a = (int)((p00 >> (8 * i)) & 0xff), b = (int)((p01 >> (8 * i)) & 0xff);
				lanes[i] = b + (((a - b) * (16 - fx)) >> 4);
			}
			return;
		}
		if(x >= w)
			return;
		if(x >= 0)
			p10 = PIX32(src, x, y + 1);
		if(x + 1 < w)
			p11 = PIX32(src, x + 1, y + 1);
	}
	for(i = 0; i < 4; i++)
	{
		int a = (int)((p00 >> (8 * i)) & 0xff), b = (int)((p01 >> (8 * i)) & 0xff);
		int c = (int)((p10 >> (8 * i)) & 0xff), d = (int)((p11 >> (8 * i)) & 0xff);
		int r0 = b + (((a - b) * (16 - fx)) >> 4);
		int r1 = d + (((c - d) * (16 - fx)) >> 4);
		lanes[i] = r1 + (((r0 - r1) * (16 - fy)) >> 4);
	}
}

/* The same sample as one pixel (B, G, R, A from the lowest byte).  A
 * position whose four pixels all lie inside the picture - nearly every
 * one - is worked out several lanes to a word: each step of Xform_Sample is
 * b + (((a - b) * (16 - f)) >> 4), which is (a * (16 - f) + b * f) >> 4
 * (blit_internal.h), 4080 at most.  The others go through Xform_Sample;
 * its lanes are bytes too, each lying between the pixels it mixes. */
#if UINTPTR_MAX > 0xffffffffu
#define LANES_4 0x00ff00ff00ff00ffull
// the four bytes of a pixel 16 bits apart: blue and red in the low half of a 64-bit word, green and alpha in the high one
static inline uint64_t Spread4(uint32_t x)
{
	return (x & LANES_RB) | ((uint64_t)((x >> 8) & LANES_RB) << 32);
}
#endif

static inline uint32_t Xform_SamplePixel(const Bmp_t* src, XformPos_t p)
{
	int x = p.x >> 16, y = p.y >> 16;
	if(x >= 0 && y >= 0 && x + 1 < src->w && y + 1 < src->h)
	{
		const uint32_t* top = (const uint32_t*)ROW(src, y) + x;
		const uint32_t* low = (const uint32_t*)ROW(src, y + 1) + x;
		uint32_t fx = (uint32_t)((p.x >> 12) & 15), gx = 16 - fx, fy = (uint32_t)((p.y >> 12) & 15), gy = 16 - fy;
#if UINTPTR_MAX > 0xffffffffu
		uint64_t t = ((Spread4(top[0]) * gx + Spread4(top[1]) * fx) >> 4) & LANES_4;
		uint64_t l = ((Spread4(low[0]) * gx + Spread4(low[1]) * fx) >> 4) & LANES_4;
		uint64_t v = ((t * gy + l * fy) >> 4) & LANES_4;
		return (uint32_t)v | (uint32_t)(v >> 32) << 8;
#else
		uint32_t trb = (((top[0] & LANES_RB) * gx + (top[1] & LANES_RB) * fx) >> 4) & LANES_RB;
		uint32_t tag = ((((top[0] >> 8) & LANES_RB) * gx + ((top[1] >> 8) & LANES_RB) * fx) >> 4) & LANES_RB;
		uint32_t lrb = (((low[0] & LANES_RB) * gx + (low[1] & LANES_RB) * fx) >> 4) & LANES_RB;
		uint32_t lag = ((((low[0] >> 8) & LANES_RB) * gx + ((low[1] >> 8) & LANES_RB) * fx) >> 4) & LANES_RB;
		return (((trb * gy + lrb * fy) >> 4) & LANES_RB) | ((((tag * gy + lag * fy) >> 4) & LANES_RB) << 8);
#endif
	}
	else
	{
		int s[4];
		Xform_Sample(src, p, s);
		return (uint32_t)s[0] | (uint32_t)s[1] << 8 | (uint32_t)s[2] << 16 | (uint32_t)s[3] << 24;
	}
}

// nearest sample; 0 when outside (unsigned compare, so negatives fall out)
static inline int Xform_Nearest(const Bmp_t* src, XformPos_t p, uint32_t* out)
{
	int x = p.x >> 16, y = p.y >> 16;
	if((uint32_t)y >= (uint32_t)src->h || (uint32_t)x >= (uint32_t)src->w)
	{
		*out = 0;
		return 0;
	}
	*out = PIX32(src, x, y);
	return 1;
}

/* The sample of the displacement by vector maps (blit_displace.c): v is
 * the displacement in 13.3 fixed point per 16-bit half.  The 2 x 2
 * neighbourhood is read as the original reads it - the row offset is
 * checked against the whole bitmap, the column offset against the row
 * width, 0 outside - and mixed with 3-bit fractions, all four bytes. */
static inline uint32_t Displace_Sample(const Bmp_t* src, int rowOff, int x, uint32_t v, int rowBytes, int totalBytes)
{
	int dx = (int16_t)(v & 0xffff), dy = (int16_t)(v >> 16);
	int fx = dx & 7, fy = dy & 7;
	int colOff = (x + (dx >> 3)) * 4;
	int r0 = rowOff + (dy >> 3) * src->pitch;
	uint32_t p00 = 0, p01 = 0, p10 = 0, p11 = 0;
	int i, out = 0;
	if((unsigned)r0 < (unsigned)totalBytes)
	{
		if((unsigned)colOff < (unsigned)rowBytes)
			p00 = *(const uint32_t*)(const void*)(src->pixels + r0 + colOff);
		if((unsigned)(colOff + 4) < (unsigned)rowBytes)
			p01 = *(const uint32_t*)(const void*)(src->pixels + r0 + colOff + 4);
	}
	if(fy)
	{
		int r1 = r0 + src->pitch;
		if((unsigned)r1 < (unsigned)totalBytes)
		{
			if((unsigned)colOff < (unsigned)rowBytes)
				p10 = *(const uint32_t*)(const void*)(src->pixels + r1 + colOff);
			if((unsigned)(colOff + 4) < (unsigned)rowBytes)
				p11 = *(const uint32_t*)(const void*)(src->pixels + r1 + colOff + 4);
		}
	}
	for(i = 0; i < 32; i += 8)
	{
		int a = (int)((p00 >> i) & 0xff), b = (int)((p01 >> i) & 0xff);
		int c = (int)((p10 >> i) & 0xff), e = (int)((p11 >> i) & 0xff);
		int h0 = (((a - b) * (8 - fx)) >> 3) + b;
		int h1 = (((c - e) * (8 - fx)) >> 3) + e;
		int v8 = (((h0 - h1) * (8 - fy)) >> 3) + h1;
		out |= (v8 < 0 ? 0 : v8 > 255 ? 255
									  : v8)
			<< i;
	}
	return (uint32_t)out;
}

#endif // BGI_GFX_BLIT_SAMPLE_H_
