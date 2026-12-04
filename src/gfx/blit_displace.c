/*
 * This file is part of OpenBGI (https://openbgi.net).
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * blit_displace.c - the displacement by vector maps (effector mode 0, background
 *                   type 6, "90 1A") and the horizontal box blur (effector
 *                   mode 1, background type 7, "90 1B") of
 *                   src/include/bgi/gfx/bitmap.h
 */
#include "blit_internal.h"

// ---- displacement by vector maps (effector mode 0, background type 6) --------------------------

// a PM_VECTOR pixel: low 16 bits dx, high 16 bits dy, 12.4 fixed point
static inline int VecX(uint32_t v)
{
	return (int16_t)(v & 0xffff);
}

static inline int VecY(uint32_t v)
{
	return (int16_t)(v >> 16);
}

/* fetch a 32-bit source pixel at byte offsets (0 outside) as the original
 * does: the row offset is checked against the whole bitmap, the column
 * offset against the row width */
static inline uint32_t FetchOff(const Bmp_t* src, int rowOff, int colOff, int rowBytes, int totalBytes)
{
	if((unsigned)colOff >= (unsigned)rowBytes || (unsigned)rowOff >= (unsigned)totalBytes)
		return 0;
	return *(const uint32_t*)(src->pixels + rowOff + colOff);
}

static int gDisplaceWhole;

// nearest-pixel displacement, one vector scaled by level: d(x, y) = s(x + dx, y + dy) with (v * level + 0x800) >> 12; from 1.636 on (v * level + 8) >> 12
static void Displace_Int(Bmp_t* dst, const Bmp_t* src, const Bmp_t* vec, int level)
{
	int rowBytes = src->w * 4, totalBytes = src->h * src->pitch, y, x;
	for(y = 0; y < src->h; y++)
	{
		const uint32_t* v = (const uint32_t*)ROW(vec, y);
		uint32_t* d = (uint32_t*)ROW(dst, y);
		for(x = 0; x < src->w; x++)
		{
			int half = gDisplaceWhole ? 8 : 0x800; // (from 1.636 on 8 is added, not 0x800: read from the 1.685.3 routine)
			int dy = ((VecY(v[x]) * level) + half) >> 12;
			int dx = ((VecX(v[x]) * level) + half) >> 12;
			d[x] = FetchOff(src, y * src->pitch + dy * src->pitch, (x + dx) * 4, rowBytes, totalBytes);
		}
	}
}

/* nearest pixel, two vectors mixed by level: the vector is v1 + (v2 - v1)
 * * level / 256 with v1 truncated to whole pixels first (12.4 with the
 * fraction cleared), rounded to the nearest pixel in 16-bit arithmetic */
static void Displace_Int2(Bmp_t* dst, const Bmp_t* src, const Bmp_t* vec1, const Bmp_t* vec2, int level)
{
	int rowBytes = src->w * 4, totalBytes = src->h * src->pitch, y, x;
	int L = level * 64;
	for(y = 0; y < src->h; y++)
	{
		const uint32_t* v1 = (const uint32_t*)ROW(vec1, y);
		const uint32_t* v2 = (const uint32_t*)ROW(vec2, y);
		uint32_t* d = (uint32_t*)ROW(dst, y);
		for(x = 0; x < src->w; x++)
		{
			int a1x = (int16_t)(VecX(v1[x]) & 0xfffc), a1y = (int16_t)(VecY(v1[x]) & 0xfffc);
			int tx = (int16_t)(VecX(v2[x]) - a1x), ty = (int16_t)(VecY(v2[x]) - a1y);
			int dx = ((int16_t)((tx * L) >> 16) + (a1x >> 2) + 2);
			int dy = ((int16_t)((ty * L) >> 16) + (a1y >> 2) + 2);
			dx = (int16_t)dx >> 2;
			dy = (int16_t)dy >> 2;
			d[x] = FetchOff(src, y * src->pitch + dy * src->pitch, (x + dx) * 4, rowBytes, totalBytes);
		}
	}
}

/* The displacement without a level by build (Blit_SetDisplace).  Up to
 * 1.622 the vector is halved first, so a place has a fraction of 3 bits.
 * From 1.636 on the vector is taken as it is: a fraction of 4 bits. */
void Blit_SetDisplace(int whole)
{
	gDisplaceWhole = whole;
}

/* Displace_Sample (blit_sample.h) for a vector in 12.4: the 2 x 2
 * neighbourhood read the same way, mixed with 4-bit fractions */
static uint32_t Displace_Sample4(const Bmp_t* src, int rowOff, int x, uint32_t v, int rowBytes, int totalBytes)
{
	int dx = (int16_t)(v & 0xffff), dy = (int16_t)(v >> 16);
	int fx = dx & 15, fy = dy & 15;
	int colOff = (x + (dx >> 4)) * 4;
	int r0 = rowOff + (dy >> 4) * src->pitch;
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
		int h0 = (((a - b) * (16 - fx)) >> 4) + b;
		int h1 = (((c - e) * (16 - fx)) >> 4) + e;
		int v8 = (((h0 - h1) * (16 - fy)) >> 4) + h1;
		out |= (v8 < 0 ? 0 : v8 > 255 ? 255 : v8) << i;
	}
	return (uint32_t)out;
}

/* The three smooth displacements, a row at a time (BlitRows_t.displace;
 * the sample is Displace_Sample of blit_sample.h): kind 0 takes the
 * vector halved (12.4 -> 13.3), kind 1 scales it by the level, kind 2
 * mixes two maps by the level. */
static void Displace_Smooth(Bmp_t* dst, const Bmp_t* src, const Bmp_t* vec1, const Bmp_t* vec2, int kind, int level)
{
	const BlitRows_t* rows = ROWS_FOR(level >= 0 && level < 0x100);
	int y;
	if(kind == 0 && gDisplaceWhole)
	{
		const int rowBytes = src->w * 4, totalBytes = src->h * src->pitch;
		int x;
		for(y = 0; y < src->h; y++)
		{
			const uint32_t* v = (const uint32_t*)ROW(vec1, y);
			uint32_t* d = (uint32_t*)ROW(dst, y);
			for(x = 0; x < src->w; x++)
				d[x] = Displace_Sample4(src, y * src->pitch, x, v[x], rowBytes, totalBytes);
		}
		return;
	}
	for(y = 0; y < src->h; y++)
		rows->displace((uint32_t*)ROW(dst, y), src->w, src, 0, y, (const uint32_t*)ROW(vec1, y), vec2 ? (const uint32_t*)ROW(vec2, y) : NULL, kind, level);
}

/*
 * Read src through the PM_VECTOR map vec1 - or through the mix of vec1
 * and vec2 by level / 256 when vec2 is given - into dst, a picture of
 * src's mode and size.  With one map, `level` scales the vector (0 copies
 * src); amount != 0 selects bilinear sampling.  Results: 0 ok, 3 bad
 * level, 1 mode mismatch, 0xc / 0xd vec1 / vec2 is not a vector map of
 * src's size.  Only 32-bit pictures are drawn; other matching modes
 * return 0 untouched.
 */
int Blit_Displace(Bmp_t* dst, const Bmp_t* src, const Bmp_t* vec1, const Bmp_t* vec2, int level, int amount)
{
	if((unsigned)level > 0x100u)
		return 3;
	if(vec1->mode != PM_VECTOR || vec1->w != src->w || vec1->h != src->h)
		return 0xc;
	if(vec2 && (vec2->mode != PM_VECTOR || vec2->w != vec1->w || vec2->h != vec1->h))
		return 0xd;
	if(dst->mode != src->mode)
		return 1;
	if(src->mode != PM_RGB32 && src->mode != PM_ARGB32)
		return 0;
	if(vec2)
	{
		if(amount == 0)
			Displace_Int2(dst, src, vec1, vec2, level);
		else if(level == 0)
			Displace_Smooth(dst, src, vec1, NULL, 0, 0);
		else if(level == 0x100)
			Displace_Smooth(dst, src, vec2, NULL, 0, 0);
		else
			Displace_Smooth(dst, src, vec1, vec2, 2, level);
	}
	else if(amount != 0)
	{
		if(level == 0)
			Bmp_CopyRect(dst, src);
		else if(level == 0x100)
			Displace_Smooth(dst, src, vec1, NULL, 0, 0);
		else
			Displace_Smooth(dst, src, vec1, NULL, 1, level);
	}
	else
	{
		if(level == 0)
			Bmp_CopyRect(dst, src);
		else
			Displace_Int(dst, src, vec1, level);
	}
	return 0;
}

// ---- horizontal box blur ("gradient", effector mode 1, background type 7) ----------------------

// the four bytes of a pixel as four lanes of 16 bits, each shifted down as the sums want it
static inline uint64_t BlurLanes(uint32_t p, int shift, uint64_t keep)
{
	uint64_t t = p;
	t = (t | t << 16) & 0x0000ffff0000ffffull;
	t = (t | t << 8) & 0x00ff00ff00ff00ffull;
	return (t >> shift) & keep;
}

/* Horizontal box blur with a window of 2 * level + 1 pixels (level 0
 * copies, level is capped at 0xff); clamp 0 pads with zero outside the
 * row, 1 repeats the edge pixel.  Each byte of the running sum is
 * pre-shifted by 0 .. 2 bits so that it fits a 16-bit lane, and the
 * average is sum * (0x10003 / n) >> 16 as the original's pmulhw does.
 *
 * A row in two steps: the window's sums for every pixel - the four lanes
 * in one 64-bit word, none of which outgrows its 16 bits - and then the
 * averages from the sums (BlitRows_t.blurFinish). */
static int gBlurLater;

/* The blur's arithmetic by build (Blit_SetBlur).  Up to 1.622: the bytes
 * are shifted down by 0 to 2 bits as the window grows, and the average
 * is sum * (0x10003 / n) >> 16, shifted back up.  From 1.636 on: the
 * bytes are always shifted down by one bit, and the average is sum * q
 * >> 15 with q = 65536 / n rounded up.  A window over one colour then
 * gives that colour. */
void Blit_SetBlur(int later)
{
	gBlurLater = later;
}

static void BoxBlur(Bmp_t* dst, const Bmp_t* src, int level, int clamp)
{
	const BlitRows_t* rows = BlitRows_Current();
	int n, half, shift, q, w = src->w, y, x, i;
	uint64_t keep;
	uint64_t* sums;
	if(level <= 0)
	{
		Blit_Copy(dst, src);
		return;
	}
	if(level >= 0x100)
		level = 0xff;
	n = 2 * level + 1;
	half = n >> 1;
	shift = n < 0x40 ? 0 : (n < 0x80 ? 1 : 2);
	q = (0x10003 / n) & 0xffff;
	if(gBlurLater)
	{
		shift = 1;
		q = (0x10000 + n - 1) / n;
	}
	keep = (uint64_t)(0xff >> shift) * 0x0001000100010001ull;
	sums = (uint64_t*)BGI_Alloc((size_t)w * 8);
	for(y = 0; y < src->h; y++)
	{
		const uint32_t* s = (const uint32_t*)ROW(src, y);
		uint64_t sum = 0;
		for(i = -half; i < -half + n; i++)
		{
			int idx = i;
			if(clamp)
				idx = idx < 0 ? 0 : (idx >= w ? w - 1 : idx);
			else if(idx < 0 || idx >= w)
				continue;
			sum += BlurLanes(s[idx], shift, keep);
		}
		for(x = 0; x < w; x++)
		{
			int idx;
			sums[x] = sum;
			// slide: drop x - half, take x + half + 1 (the pixel dropped is in the sum, so no lane borrows)
			idx = x - half;
			if(clamp ? 1 : idx >= 0)
				sum -= BlurLanes(s[idx < 0 ? 0 : idx], shift, keep);
			idx = x + half + 1;
			if(clamp ? 1 : idx < w)
				sum += BlurLanes(s[idx >= w ? w - 1 : idx], shift, keep);
		}
		if(gBlurLater)
		{
			uint32_t* d = (uint32_t*)ROW(dst, y);
			int c;
			for(x = 0; x < w; x++)
			{
				uint32_t out = 0;
				for(c = 0; c < 4; c++)
				{
					uint32_t v = ((uint32_t)(uint16_t)(sums[x] >> (c * 16)) * (uint32_t)q) >> 15;
					out |= (v > 255 ? 255u : v) << (c * 8);
				}
				d[x] = out;
			}
			continue;
		}
		rows->blurFinish((uint32_t*)ROW(dst, y), sums, w, q, shift); // (after the whole row is read: dst may be src)
	}
	BGI_Free(sums);
}

static int gBlurTypes = 2;

// the number of blur types by build (Blit_SetBlurTypes): 2 up to 1.659.2, 6 from 1.659.8 on
void Blit_SetBlurTypes(int count)
{
	gBlurTypes = count;
}

/* The blur down the columns, of the builds from 1.659.8 on: the window
 * and the arithmetic of the later builds' blur along the rows (the bytes
 * shifted down by one bit, sum * q >> 15). */
static void BoxBlurDown(Bmp_t* dst, const Bmp_t* src, int level, int clamp)
{
	int n, half, q, w = src->w, h = src->h, x, y, i, c;
	uint32_t* col;
	if(level <= 0)
	{
		Blit_Copy(dst, src);
		return;
	}
	if(level >= 0x100)
		level = 0xff;
	n = 2 * level + 1;
	half = n >> 1;
	q = (0x10000 + n - 1) / n;
	col = (uint32_t*)BGI_Alloc((size_t)h * 4);
	for(x = 0; x < w; x++)
	{
		for(y = 0; y < h; y++) // (the column is read whole first: dst may be src)
			col[y] = ((const uint32_t*)ROW(src, y))[x];
		for(y = 0; y < h; y++)
		{
			uint32_t sum[4] = {0, 0, 0, 0}, out = 0;
			for(i = y - half; i <= y + half; i++)
			{
				int idx = i;
				if(clamp)
					idx = idx < 0 ? 0 : (idx >= h ? h - 1 : idx);
				else if(idx < 0 || idx >= h)
					continue;
				for(c = 0; c < 4; c++)
					sum[c] += ((col[idx] >> (c * 8)) & 0xff) >> 1;
			}
			for(c = 0; c < 4; c++)
			{
				uint32_t v = (sum[c] * (uint32_t)q) >> 15;
				out |= (v > 255 ? 255u : v) << (c * 8);
			}
			((uint32_t*)ROW(dst, y))[x] = out;
		}
	}
	BGI_Free(col);
}

/* The later builds' blur of a picture into itself.  They keep one running
 * sum for a row (a column): the pixel that comes in is added, the one that
 * goes out is taken off - and that one is read from the picture, where it
 * is already blurred.  So from the pixel `half` + 1 on the sums are not
 * those of the untouched picture.  (Fitted to the rows of 1.636 on.) */
static void BoxBlurInPlace(Bmp_t* b, int level, int clamp, int down)
{
	int n, half, q, len = down ? b->h : b->w, lines = down ? b->w : b->h, k, x, i, c;
	if(level <= 0)
		return;
	if(level >= 0x100)
		level = 0xff;
	n = 2 * level + 1;
	half = n >> 1;
	q = (0x10000 + n - 1) / n;
#define AT(pos) (*(uint32_t*)(ROW(b, down ? (pos) : k) + 4 * (down ? k : (pos))))
/* (read from the 1.685.3 routine: with the edge repeated, the two ends of a line are taken once, before
 * anything is written, and stand for every place at or beyond the ends; the places between are read as they are) */
#define GET(pos) (clamp ? ((pos) <= 0 ? first : (pos) >= len - 1 ? last : AT(pos)) : ((pos) < 0 || (pos) >= len ? 0u : AT(pos)))
	for(k = 0; k < lines; k++)
	{
		uint32_t sum[4] = {0, 0, 0, 0};
		uint32_t first = len > 0 ? AT(0) : 0u, last = len > 0 ? AT(len - 1) : 0u;
		for(i = -half; i <= half; i++)
		{
			uint32_t v = GET(i);
			for(c = 0; c < 4; c++)
				sum[c] += ((v >> (c * 8)) & 0xff) >> 1;
		}
		for(x = 0; x < len; x++)
		{
			uint32_t out = 0, in, gone;
			for(c = 0; c < 4; c++)
			{
				uint32_t v = (sum[c] * (uint32_t)q) >> 15;
				out |= (v > 255 ? 255u : v) << (c * 8);
			}
			in = GET(x + 1 + half); // (both read before this pixel is written)
			gone = GET(x - half);
			AT(x) = out;
			for(c = 0; c < 4; c++)
				sum[c] += (((in >> (c * 8)) & 0xff) >> 1) - (((gone >> (c * 8)) & 0xff) >> 1);
		}
	}
#undef GET
#undef AT
}

/* The blur of src into dst, a picture of the same mode and size; `level`
 * is the half width.  The types 0 and 1 run along the rows; from 1.659.8
 * on 2 and 3 run down the columns and 4 and 5 do both.  An even type pads
 * with black, an odd one repeats the edge.  0 ok, 0xe unknown type,
 * 3 level above 0x100, 0xf mode / size mismatch.  Only 32-bit pictures
 * are drawn; other matching modes return 0 untouched. */
int Blit_Gradient(Bmp_t* dst, const Bmp_t* src, int type, int level)
{
	if(type < 0 || type >= gBlurTypes)
		return 0xe;
	if((unsigned)level > 0x100u)
		return 3;
	if(dst->mode != src->mode || dst->w != src->w || dst->h != src->h)
		return 0xf;
	if((src->mode == PM_RGB32 || src->mode == PM_ARGB32) && gBlurLater && dst->pixels == src->pixels && type < 4)
	{
		// (the two-way types agree with the plain loops: left as they are)
		BoxBlurInPlace(dst, level, type & 1, type >= 2);
	}
	else if(src->mode == PM_RGB32 || src->mode == PM_ARGB32)
	{
		if(type < 2)
			BoxBlur(dst, src, level, type);
		else if(type < 4)
			BoxBlurDown(dst, src, level, type & 1);
		else
		{
			// along the rows first, then down the columns of that

			BoxBlur(dst, src, level, type & 1);
			BoxBlurDown(dst, dst, level, type & 1);
		}
	}
	return 0;
}
