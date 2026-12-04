/*
 * This file is part of OpenBGI (https://openbgi.net).
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * blit_rotate.c - rotation / zoom ("stretch": "90 1D", background type 10), the
 *                 scaled copy ("transform": "90 1C", background type 9) and
 *                 the mosaic ("flip", background type 11) of
 *                 src/include/bgi/gfx/bitmap.h
 */
#include "blit_internal.h"

// ---- rotate / zoom ("stretch") and scale ("transform") -----------------------------------------
#include <math.h>
#include <string.h>

#define DEG16_TO_RAD 2.663161090079238e-07  // 2*pi / (360 << 16)
#define INV_2_32     2.3283064365386963e-10 // 1 / 2^32
#define INV_65536    1.52587890625e-05      // 1 / 65536
#define HALF_PI      1.5707963267948966     // pi / 2

// _ftol: truncation toward zero
#define FtoL(d)      BGI_Ftol(d)

/* How the scaled copy counts, by build (Blit_SetScale):
 *
 *   up to 1.501      places and steps are cut to whole numbers; a place
 *                    has a fraction of 7 bits
 *   1.521 to 1.622   they are rounded to the nearest
 *   1.636 to 1.651   rounded; the fraction has 4 bits
 *   1.652 on         cut; the fraction has 4 bits
 *
 * A fraction of 4 bits is the 7-bit one with its low three bits clear,
 * so the sums stay the same. */
static int gScaleRound, gScaleFraction = 0xfe00, gTurnCentre;

void Blit_SetScale(int round, int bits)
{
	gScaleRound = round;
	gScaleFraction = bits == 4 ? 0xf000 : 0xfe00;
}

/* The turned copy by build (Blit_SetTurn).  Up to 1.622 the middle of
 * the destination is the middle of its outer pixels' centres, (w - 1) /
 * 2.  From 1.636 on it is w / 2, and the source point lies half a pixel
 * further: a picture turned by a half turn at its own size moves one
 * pixel right and down.  The builds that round the scaled copy's places
 * round these too. */
void Blit_SetTurn(int later)
{
	gTurnCentre = later;
}

static int32_t ScaleFtoL(double d)
{
	return gScaleRound ? FtoL(rint(d)) : FtoL(d);
}

/* bilinear fetch for the 16.16 sampling positions of the rotate / scale
 * blitters.  The integer parts are packed with signed saturation to 16
 * bits and compared unsigned, so negative positions fall outside (0);
 * neighbours outside the picture read as 0.  Fractions have 7 significant
 * bits; all four bytes are mixed. */
static uint32_t SampleXY(const Bmp_t* src, uint32_t posX, uint32_t posY)
{
	int ix = (int)(posX >> 16), iy = (int)(posY >> 16);
	unsigned ux, uy;
	int fx, fy, off, i, out = 0;
	uint32_t p00 = 0, p01 = 0, p10 = 0, p11 = 0;
	if(ix > 0x7fff)
		ix = 0x7fff;
	if(iy > 0x7fff)
		iy = 0x7fff;
	ux = (unsigned)ix & 0xffff;
	uy = (unsigned)iy & 0xffff;
	off = ix * 4 + iy * src->pitch;
	fx = (int)((posX & 0xfe00) >> 9);
	fy = (int)((posY & 0xfe00) >> 9);
	if(uy < (unsigned)src->h)
	{
		if(ux < (unsigned)src->w)
			p00 = *(const uint32_t*)(src->pixels + off);
		if(fx && ux + 1 < (unsigned)src->w)
			p01 = *(const uint32_t*)(src->pixels + off + 4);
	}
	if(fy && uy + 1 < (unsigned)src->h)
	{
		if(ux < (unsigned)src->w)
			p10 = *(const uint32_t*)(src->pixels + off + src->pitch);
		if(ux + 1 < (unsigned)src->w)
			p11 = *(const uint32_t*)(src->pixels + off + src->pitch + 4);
	}
	for(i = 0; i < 32; i += 8)
	{
		int a = (int)((p00 >> i) & 0xff), b = (int)((p01 >> i) & 0xff);
		int c = (int)((p10 >> i) & 0xff), e = (int)((p11 >> i) & 0xff);
		int h0 = (((a - b) * (128 - fx)) >> 7) + b;
		int h1 = (((c - e) * (128 - fx)) >> 7) + e;
		out |= Sat8((((h0 - h1) * (128 - fy)) >> 7) + h1) << i;
	}
	return (uint32_t)out;
}

// the nearest fetch of Blit_Rotate: 0 unless 0 <= pos <= (size << 16) - 1
static uint32_t SampleNearest(const Bmp_t* src, int32_t posX, int32_t posY)
{
	if(posX < 0 || posY < 0 || posX > (src->w << 16) - 1 || posY > (src->h << 16) - 1)
		return 0;
	return *(const uint32_t*)(src->pixels + (posX >> 16) * 4 + (posY >> 16) * src->pitch);
}

/* the nearest fetch of Blit_ScaleTo compares the integer parts unsigned
 * against width and height after signed saturation (0 outside) */
static uint32_t SampleNearest2(const Bmp_t* src, uint32_t posX, uint32_t posY)
{
	int ix = (int)(posX >> 16), iy = (int)(posY >> 16);
	if(ix > 0x7fff)
		ix = 0x7fff;
	if(iy > 0x7fff)
		iy = 0x7fff;
	if((unsigned)iy >= (unsigned)src->h || (unsigned)ix >= (unsigned)src->w)
		return 0;
	return *(const uint32_t*)(src->pixels + ix * 4 + iy * src->pitch);
}

/*
 * Rotate by `angle` (16.16 degrees) and zoom by `zoom` (16.16) around the
 * destination centre, with the source point (cx, cy) (16.16) at the
 * centre; every destination pixel is written (0 outside the source).
 * smooth selects bilinear sampling.  0 ok, 1 mode mismatch, 0x13 zoom <=
 * 0.  Only 32-bit pictures are drawn; other matching modes return 0
 * untouched.
 */
// a step of the turned copy: cut, also on the builds that round the starts
#define StepFtoL(v) FtoL(v)

int Blit_Rotate(Bmp_t* dst, const Bmp_t* src, int32_t zoom, int32_t angle, int32_t cx, int32_t cy, int smooth)
{
	double hw, hh, zd, zi, theta, c, s, CX, CY, X0, Y0;
	int32_t startX, startY, colX, colY, rowX, rowY;
	int y, x;
	if(zoom <= 0)
		return 0x13;
	if(dst->mode != src->mode)
		return 1;
	if(src->mode != PM_RGB32 && src->mode != PM_ARGB32)
		return 0;

	if(gTurnCentre)
	{
		hw = -((double)dst->w * 0.5);
		hh = (double)dst->h * 0.5;
		cx = (int32_t)((uint32_t)cx + 0x8000u);
		cy = (int32_t)((uint32_t)cy + 0x8000u);
	}
	else
	{
		hw = -((double)(dst->w - 1) * 0.5);
		hh = (double)(dst->h - 1) * 0.5;
	}
	zd = (double)zoom;
	zi = 65536.0 / zd;
	theta = -((double)angle * DEG16_TO_RAD);
	c = cos(theta);
	s = sin(theta);
	CY = (double)cy * zd * INV_2_32;
	Y0 = CY - (s * hw + c * hh);
	startY = ScaleFtoL(Y0 * zi * 65536.0);
	CX = (double)cx * zd * INV_2_32;
	X0 = (c * hw - s * hh) + CX;
	startX = ScaleFtoL(X0 * zi * 65536.0);
	/* The four steps.  The builds that round (1.521 to 1.651) round the two starts above and cut the
	 * steps: fitted to every pixel of 4 x 4 pictures turned by 20 angles at 4 zooms.  One pixel of
	 * 1.636 to 1.651 (60 degrees, row 2) still comes from the neighbour. */
	colY = StepFtoL((s * zi) * -65536.0);
	colX = StepFtoL((c * zi) * 65536.0);
	// the step from one destination row to the next: the start corner above, one row further down
	rowY = StepFtoL(sin(theta + HALF_PI) * zi * 65536.0);
	rowX = StepFtoL(cos(theta + HALF_PI) * zi * -65536.0);

	if(!smooth && src->w < 0x8000 && src->h < 0x8000)
	{
		// the nearest pixel of each place, 0 outside: the row the turned sprite takes its samples with
		const BlitRows_t* rows = BlitRows_Current();
		for(y = 0; y < dst->h; y++, startX += rowX, startY += rowY)
			rows->sampleNearest((uint32_t*)ROW(dst, y), dst->w, src, startX, startY, colX, colY);
		return 0;
	}
	for(y = 0; y < dst->h; y++)
	{
		uint32_t* d = (uint32_t*)ROW(dst, y);
		uint32_t px = (uint32_t)startX, py = (uint32_t)startY;
		for(x = 0; x < dst->w; x++)
		{
			d[x] = smooth ? SampleXY(src, px, py) : SampleNearest(src, (int32_t)px, (int32_t)py);
			px += (uint32_t)colX;
			py += (uint32_t)colY;
		}
		startX += rowX;
		startY += rowY;
	}
	return 0;
}

// "90 1D" and background type 10: Blit_Rotate around the source centre
int Blit_RotateCentred(Bmp_t* dst, const Bmp_t* src, int32_t zoom, int32_t angle, int smooth)
{
	return Blit_Rotate(dst, src, zoom, angle, src->w << 15, src->h << 15, smooth);
}

/* Plain_ScaleRow (blit_rows.c) with a fraction of 4 bits: n samples of
 * a row of w pixels, 0 outside, all four bytes mixed */
static void ScaleRow4(uint32_t* out, int n, const uint32_t* row, int w, uint32_t x, uint32_t dx)
{
	int k, i;
	for(k = 0; k < n; k++, x += dx)
	{
		unsigned ux = x >> 16;
		int wa = 128 - (int)((x & 0xf000) >> 9), v = 0;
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

/* The smooth scaled copy.  Every sample is two source rows sampled at
 * the same places along x and then mixed, and the places are the same
 * for every destination row.  So a source row is sampled once and kept
 * for the destination rows that need it: two kept rows at a time, in
 * pieces of SCALE_PIECE pixels that stay in the cache.  The sums are
 * those of SampleXY, in its order. */
#define SCALE_PIECE 256

static void Scale_Smooth(Bmp_t* dst, const Bmp_t* src, int32_t startX, int32_t startY, int32_t stepX, int32_t stepY)
{
	const BlitRows_t* rows = BlitRows_Current();
	uint32_t kept[2][SCALE_PIECE];
	int x0, y;
	for(x0 = 0; x0 < dst->w; x0 += SCALE_PIECE)
	{
		const int n = dst->w - x0 < SCALE_PIECE ? dst->w - x0 : SCALE_PIECE;
		const uint32_t px = (uint32_t)startX + (uint32_t)x0 * (uint32_t)stepX;
		uint32_t py = (uint32_t)startY;
		int row[2] = {-2, -2}; // the source row kept in each: -1 is a row outside the picture (zeros), -2 nothing yet
		for(y = 0; y < dst->h; y++, py += (uint32_t)stepY)
		{
			uint32_t* d = (uint32_t*)ROW(dst, y) + x0;
			int iy = (int)(py >> 16), fy = (int)((py & (uint32_t)gScaleFraction) >> 9), want[2], a, b, k;
			if(iy > 0x7fff)
				iy = 0x7fff;
			want[0] = iy < src->h ? iy : -1;
			want[1] = fy ? (iy + 1 < src->h ? iy + 1 : -1) : want[0]; // (without a fraction the second row has no weight)
			a = row[0] == want[0] ? 0 : row[1] == want[0] ? 1
				: row[0] == want[1]                       ? 1
														  : 0;
			b = fy ? 1 - a : a;
			for(k = 0; k < 2; k++)
			{
				const int slot = k ? b : a;
				if(row[slot] == want[k])
					continue;
				if(want[k] < 0)
					memset(kept[slot], 0, (size_t)n * 4);
				else if(gScaleFraction == 0xf000)
					ScaleRow4(kept[slot], n, (const uint32_t*)ROW(src, want[k]), src->w, px, (uint32_t)stepX);
				else
					rows->scaleRow(kept[slot], n, (const uint32_t*)ROW(src, want[k]), src->w, px, (uint32_t)stepX);
				row[slot] = want[k];
			}
			if(fy)
				rows->mixRows(d, kept[a], kept[b], n, 128 - fy);
			else
				memcpy(d, kept[a], (size_t)n * 4);
		}
	}
}

/*
 * Scale by (sx, sy) (16.16 factors) with the source point (hx, hy) (16.16)
 * at the destination point (cx, cy) (16.16), shifted by (ox, oy) (16.16);
 * every destination pixel is written (0 outside the source).  A factor
 * below 1.0 shifts the sampling by half a source pixel.  Blit_Scale2
 * passes the destination centre for (cx, cy) and half of (fullW, fullH)
 * for (hx, hy).  0 ok, 1 mode mismatch, 0x13 a factor <= 0, 0x14 full
 * size below 2.0.  Only 32-bit pictures are drawn; other matching modes
 * return 0 untouched.
 */
int Blit_ScaleTo(Bmp_t* dst, const Bmp_t* src, int32_t ox, int32_t oy, int32_t fullW, int32_t fullH,
	int32_t sx, int32_t sy, int32_t cx, int32_t cy, int32_t hx, int32_t hy, int smooth)
{
	double ix, iy, cxs, cys, hxd, hyd;
	int32_t xcorr = 0, ycorr = 0, startX, startY, stepX, stepY;
	int y, x;
	if((uint32_t)fullW < 0x20000u || (uint32_t)fullH < 0x20000u)
		return 0x14;
	if(sx <= 0 || sy <= 0)
		return 0x13;
	if(dst->mode != src->mode)
		return 1;
	if(src->mode != PM_RGB32 && src->mode != PM_ARGB32)
		return 0;

	ix = 65536.0 / (double)sx;
	iy = 65536.0 / (double)sy;
	cxs = (double)cx * ix * INV_65536;
	cys = (double)cy * iy * INV_65536;
	hxd = (double)hx * INV_65536;
	hyd = (double)hy * INV_65536;
	if((uint32_t)sx < 0x10000u)
		xcorr = ScaleFtoL((ix * 0.5 - 0.5) * 65536.0);
	if((uint32_t)sy < 0x10000u)
		ycorr = ScaleFtoL((iy * 0.5 - 0.5) * 65536.0);
	startY = ycorr - ScaleFtoL((hyd - cys) * -65536.0) + oy;
	startX = xcorr - ScaleFtoL((hxd - cxs) * -65536.0) + ox;
	stepX = ScaleFtoL(ix * 65536.0);
	stepY = ScaleFtoL(iy * 65536.0);

	if(smooth)
	{
		Scale_Smooth(dst, src, startX, startY, stepX, stepY);
		return 0;
	}
	for(y = 0; y < dst->h; y++)
	{
		uint32_t* d = (uint32_t*)ROW(dst, y);
		uint32_t px = (uint32_t)startX, py = (uint32_t)startY;
		for(x = 0; x < dst->w; x++)
		{
			d[x] = SampleNearest2(src, px, py);
			px += (uint32_t)stepX;
		}
		startY += stepY;
	}
	return 0;
}

// "90 1C" and background type 9: the source's (fullW, fullH) picture (16.16) scaled onto the destination centre
int Blit_Scale2(Bmp_t* dst, const Bmp_t* src, int32_t ox, int32_t oy, int32_t fullW, int32_t fullH,
	int32_t sx, int32_t sy, int smooth)
{
	return Blit_ScaleTo(dst, src, ox, oy, fullW, fullH, sx, sy, dst->w << 15, dst->h << 15,
		(int32_t)((uint32_t)fullW >> 1), (int32_t)((uint32_t)fullH >> 1), smooth);
}

// ---- mosaic ("flip", background type 11) -------------------------------------------------------

/* Blocks of (amount + 1) pixels take the colour of their top-left source
 * pixel; with a level the block colour is mixed into the existing
 * destination: m + (d - m) * level >> 8 (all four bytes) */
static void Mosaic(Bmp_t* dst, const Bmp_t* src, int amount, int level)
{
	const BlitRows_t* mix = ROWS_FOR(level >= 0 && level <= 0x100);
	int n = amount + 1, y, x;
	uint32_t* tmp = (uint32_t*)BGI_Alloc((size_t)dst->w * 4);
	for(y = 0; y < dst->h; y += n)
	{
		const uint32_t* s = (const uint32_t*)ROW(src, y);
		int rows = dst->h - y < n ? dst->h - y : n, r;
		for(x = 0; x < dst->w; x += n)
		{
			int cols = dst->w - x < n ? dst->w - x : n, k;
			for(k = 0; k < cols; k++)
				tmp[x + k] = s[x];
		}
		for(r = 0; r < rows; r++)
		{
			uint32_t* d = (uint32_t*)ROW(dst, y + r);
			if(!level)
			{
				memcpy(d, tmp, (size_t)dst->w * 4);
			}
			else
			{
				mix->crossfadeTo(d, tmp, d, dst->w, level); // m + (d - m) * level >> 8
			}
		}
	}
	BGI_Free(tmp);
}

/* The mosaic of src into dst (equal 32-bit modes and sizes): `amount` is
 * the block size less one, `extra` the transparency of the blocks (0
 * replaces, 0x100 and above draws nothing); amount 0 falls back to a
 * Blit_Blend with `extra` as the level.  `style` is ignored.  0 ok, 1 the
 * modes differ; other matching modes return 0 untouched. */
int Blit_Flip(Bmp_t* dst, const Bmp_t* src, int amount, int style, int extra)
{
	(void)style;
	if(dst->mode != src->mode)
		return 1;
	if(src->mode != PM_RGB32 && src->mode != PM_ARGB32)
		return 0;
	if(amount <= 0)
	{
		Blit_Blend(dst, src, extra);
		return 0;
	}
	if(extra <= 0)
		Mosaic(dst, src, amount, 0);
	else if((unsigned)extra < 0x100u)
		Mosaic(dst, src, amount, extra);
	return 0;
}
