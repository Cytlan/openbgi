/*
 * This file is part of OpenBGI (https://openbgi.net).
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * blit_xform.c - masks, wipes and the geometric blitters of the sprite
 * object (src/include/bgi/gfx/bitmap.h):
 *
 *   Blit_ApplyMask    copy a gray bitmap into the alpha channel
 *   Blit_GrayWipe     reveal through a gray pattern (sprite mode 3)
 *   Blit_GrayWipeTo   the same into a temporary ARGB32 picture
 *   Blit_Masked       alpha blend where a gray mask is non-zero
 *   Blit_MaskedTo     keep the pixels where the mask is non-zero
 *   Blit_Xform        rotate + scale, blended onto RGB32
 *   Blit_XformCopy    rotate + scale into a picture of equal mode
 *   Blit_XformVscale  vertical scale of an unchecked picture
 *   Blit_Skew         sine-wave horizontal displacement
 *
 * The transforms share one setup routine (Xform_Setup) that computes, in
 * double arithmetic in the order of the original's x87 code, the 16.16
 * source position of destination pixel (0, 0) and the per-column /
 * per-row increments.  Every destination pixel then maps to one source
 * position; the "smooth" variants sample four source pixels with 4-bit
 * fractions, the others take the nearest one.  As everywhere in this
 * renderer, the MMX arithmetic is repeated lane by lane in plain C with
 * identical shifts and saturation.
 */
#include <math.h>
#include <string.h>
#include "blit_internal.h"
#include "blit_sample.h"

// ========================================================================
// masks
// ========================================================================

// the mask value at (x, y) of a GRAY8 map, or the alpha of an ARGB32 one (1.599 on: a sprite mask may be either)
static inline uint32_t MaskAt(const Bmp_t* m, const uint8_t* row, int x)
{
	return m->mode == PM_GRAY8 ? row[x] : ((const uint32_t*)row)[x] >> 24;
}

/* dst (ARGB32) = src colour with the mask bitmap (GRAY8, or the alpha of
 * an ARGB32 one) as alpha; an ARGB32 source multiplies its own alpha by
 * the mask value (an RGB32 one takes it as is).  dst and src may be the
 * same view; the mask must cover src.  7 when the mask is neither kind,
 * 0 otherwise (also when nothing was done: dst not ARGB32 or src not
 * 32-bit). */
int Blit_ApplyMask(Bmp_t* dst, const Bmp_t* src, const Bmp_t* gray)
{
	int y, x;
	if(gray->mode != PM_GRAY8 && gray->mode != PM_ARGB32)
		return 7;
	if(dst->mode != PM_ARGB32)
		return 0;
	if(src->mode == PM_RGB32)
	{
		for(y = 0; y < src->h; y++)
		{
			const uint32_t* s = (const uint32_t*)ROW(src, y);
			const uint8_t* g = ROW(gray, y);
			uint32_t* d = (uint32_t*)ROW(dst, y);
			for(x = 0; x < src->w; x++)
				d[x] = (s[x] & 0xffffffu) | MaskAt(gray, g, x) << 24;
		}
	}
	else if(src->mode == PM_ARGB32)
	{
		for(y = 0; y < src->h; y++)
		{
			const uint32_t* s = (const uint32_t*)ROW(src, y);
			const uint8_t* g = ROW(gray, y);
			uint32_t* d = (uint32_t*)ROW(dst, y);
			for(x = 0; x < src->w; x++)
				d[x] = (s[x] & 0xffffffu) | ((((s[x] >> 24) * MaskAt(gray, g, x)) << 16) & 0xff000000u);
		}
	}
	return 0;
}

// ========================================================================
// gray wipes (sprite mode 3)
// ========================================================================

/* threshold of the wipe: pixels whose pattern value g satisfies
 * (g << mode) < ((1 << mode) + 1) * progress are (partially) revealed; the
 * soft edge is min(thr - (g << mode), 0x100) / 0x100 wide. */
static inline int WipeThreshold(int mode, int progress)
{
	return ((1 << mode) + 1) * progress;
}

/* RGB32 <- ARGB32 through a GRAY8 pattern, level < 0x100: with v the
 * clamped distance below the threshold, the pixel is blended in with
 * weight ((v * alpha) >> 9) * inv >> 8 (B, G, R; the top byte keeps d's) */
static void GrayWipe32(Bmp_t* dst, const Bmp_t* src, const Bmp_t* gray, int mode, int progress, int level)
{
	const BlitRows_t* rows = ROWS_FOR(mode >= 0 && mode <= 7 && level >= 0 && level <= 0x100);
	int thr = WipeThreshold(mode, progress), y;
	for(y = 0; y < src->h; y++)
		rows->wipe((uint32_t*)ROW(dst, y), (const uint32_t*)ROW(src, y), ROW(gray, y), src->w, thr, mode, 0x100 - level);
}

/* Reveal src (ARGB32) over dst (RGB32) through the GRAY8 pattern `gray`:
 * `progress` runs from 0 (nothing) to 0x100 (a plain Blit_Blend), `mode`
 * (0 ..) widens the threshold, `level` is the transparency of the revealed
 * part (0x100 and above draws nothing).  Always 0; other modes draw
 * nothing. */
int Blit_GrayWipe(Bmp_t* dst, const Bmp_t* src, const Bmp_t* gray, int mode, int progress, int level)
{
	if(gray->mode != PM_GRAY8 || dst->mode != PM_RGB32 || src->mode != PM_ARGB32)
		return 0;
	if((uint32_t)level >= 0x100u)
		return 0;
	if((uint32_t)progress >= 0x100u)
		Blit_Blend(dst, src, level);
	else
		GrayWipe32(dst, src, gray, mode, progress, level);
	return 0;
}

// tmp (ARGB32) = src with alpha * clamp(thr - (g << mode), 0, 0x100) >> 8
static void GrayWipeTo32(Bmp_t* tmp, const Bmp_t* src, const Bmp_t* gray, int mode, int progress)
{
	const BlitRows_t* rows = ROWS_FOR(mode >= 0 && mode <= 7);
	int thr = WipeThreshold(mode, progress), y;
	for(y = 0; y < src->h; y++)
		rows->wipeTo((uint32_t*)ROW(tmp, y), (const uint32_t*)ROW(src, y), ROW(gray, y), src->w, thr, mode);
}

/* The wipe as a picture: tmp (ARGB32) = src (ARGB32) with its alpha scaled
 * by how far each pixel is revealed (progress 0 clears tmp, 0x100 and
 * above copies src).  Always 0; other modes draw nothing. */
int Blit_GrayWipeTo(Bmp_t* tmp, const Bmp_t* src, const Bmp_t* gray, int mode, int progress)
{
	if(gray->mode != PM_GRAY8 || tmp->mode != PM_ARGB32 || src->mode != PM_ARGB32)
		return 0;
	if(progress == 0)
		Bmp_Clear(tmp, NULL);
	else if((uint32_t)progress >= 0x100u)
		Blit_Copy(tmp, src);
	else
		GrayWipeTo32(tmp, src, gray, mode, progress);
	return 0;
}

// ========================================================================
// masked blends (rain screen)
// ========================================================================

/* RGB32 <- ARGB32 where the mask byte is non-zero, for alpha >= 2
 *   d + ((s - d) * ((a7 * inv) >> 8)) >> 7        (B, G, R; top byte -> d)
 * Always 0; a level of 0x100 or more, or other modes, draw nothing. */
int Blit_Masked(Bmp_t* dst, const Bmp_t* src, const Bmp_t* gray, int level)
{
	const BlitRows_t* rows = BlitRows_Current();
	int y;
	if(gray->mode != PM_GRAY8 || dst->mode != PM_RGB32 || src->mode != PM_ARGB32)
		return 0;
	if((uint32_t)level >= 0x100u)
		return 0;
	for(y = 0; y < src->h; y++)
		rows->masked((uint32_t*)ROW(dst, y), (const uint32_t*)ROW(src, y), ROW(gray, y), src->w, 0x100 - level);
	return 0;
}

// tmp (ARGB32) = mask ? src (ARGB32) : 0; always 0, other modes draw nothing
int Blit_MaskedTo(Bmp_t* tmp, const Bmp_t* src, const Bmp_t* gray)
{
	int y, x;
	if(gray->mode != PM_GRAY8 || tmp->mode != PM_ARGB32 || src->mode != PM_ARGB32)
		return 0;
	for(y = 0; y < src->h; y++)
	{
		const uint32_t* s = (const uint32_t*)ROW(src, y);
		const uint8_t* g = ROW(gray, y);
		uint32_t* d = (uint32_t*)ROW(tmp, y);
		for(x = 0; x < src->w; x++)
			d[x] = g[x] ? s[x] : 0;
	}
	return 0;
}

// ========================================================================
// rotate + scale
// ========================================================================

#define DEG16_TO_RAD 2.663161090079238e-07 // 2*pi / (360 << 16)
#define INV_65536    1.52587890625e-05     // 1 / 65536
#define HALF_PI      1.5707963267948966    // pi / 2

/* The inverse mapping.  Destination pixel (i, j) samples the
 * source at  start + i * col + j * row  (all 16.16, wrapping adds).
 *
 * The original evaluates this on the x87 stack; the sequence of operations
 * is kept so that doubles truncate the same way (the scale factors are
 * loaded as *unsigned* 64-bit integers, which is why a negative scale
 * collapses the picture instead of mirroring it). */
typedef struct XformMap
{
	int32_t startX, startY, colX, colY, rowX, rowY; // 16.16
} XformMap_t;

// fill the map for the arguments of Blit_Xform (angle 16.16 degrees clockwise, sx / sy 16.16 scale)
static void Xform_Setup(XformMap_t* m, int32_t x16, int32_t y16, int32_t cx16, int32_t cy16,
	int32_t angle, int32_t sx, int32_t sy)
{
	double theta = -(angle * DEG16_TO_RAD);
	double c = cos(theta), s = sin(theta);
	double isx = 65536.0 / (double)(uint32_t)sx;
	double isy = 65536.0 / (double)(uint32_t)sy;
	double ax = -(x16 * INV_65536);
	double by = y16 * INV_65536;
	double cy = cy16 * INV_65536;
	double cx = cx16 * INV_65536;
	double t2 = theta + HALF_PI;

	m->startY = BGI_Ftol((cy - (ax * s + by * c) * isy) * 65536.0);
	m->startX = BGI_Ftol(((ax * c - by * s) * isx + cx) * 65536.0);
	m->colY = BGI_Ftol(isy * s * -65536.0);
	m->colX = BGI_Ftol(isx * c * 65536.0);
	m->rowY = BGI_Ftol(sin(t2) * isy * 65536.0);
	m->rowX = BGI_Ftol(cos(t2) * isx * -65536.0);
}

/* When the transform is a pure integer translation (no fraction,
 * angle a multiple of 360 degrees, unit scale) and the destination lies
 * completely inside the source, the blit degenerates to a plain copy of a
 * source sub-view.  Returns 1 and fills *view in that case. */
static int Xform_TrivialView(Bmp_t* view, const Bmp_t* dst, int32_t x16, int32_t y16, const Bmp_t* src,
	int32_t cx16, int32_t cy16, int32_t angle, int32_t sx, int32_t sy)
{
	Rect_t dr, sr;
	int32_t x, y, cx, cy;
	if((x16 & 0xffff) || (y16 & 0xffff) || (cx16 & 0xffff) || (cy16 & 0xffff))
		return 0;
	if(angle % (360 << 16) != 0)
		return 0;
	if(sx != 0x10000 || sy != 0x10000)
		return 0;
	x = x16 >> 16;
	y = y16 >> 16;
	cx = cx16 >> 16;
	cy = cy16 >> 16;
	Rect_FromBmp(&dr, dst);
	Rect_Offset(&dr, -x, -y); // destination relative to the origin
	Rect_FromBmp(&sr, src);
	Rect_Offset(&sr, -cx, -cy); // source relative to its centre
	if(!Rect_Inside(&dr, &sr))
		return 0;
	if(view)
	{
		Rect_Clip(&sr, &dr); // = dr, since dr is inside sr
		Rect_Offset(&sr, cx, cy);
		*view = *src;
		Bmp_Crop(view, &sr);
	}
	return 1;
}

// iterate the destination's rows: for (j) { ...; rowStart += row }
#define XFORM_ROWS(m, dst)                                                     \
	for(rowStart.x = (m).startX, rowStart.y = (m).startY, j = 0; j < (dst)->h; \
		j++, rowStart.x += (m).rowX, rowStart.y += (m).rowY)

/* The rows of a turned or scaled picture.  Every destination row is
 * taken in pieces of XFORM_PIECE pixels: the samples of a piece
 * (BlitRows_t.sampleSmooth or sampleNearest: one for each destination
 * pixel, black and clear outside the source), then what is done with
 * them -
 *   XFORM_WRITE  they are the destination's pixels
 *   XFORM_DIM    the same with their colour at inv / 256, the alpha kept
 *   XFORM_OVER   RGB32 <- RGB32: d + ((s - d) * inv) >> 8 on B, G, R; the
 *                top byte keeps d's (samples outside the source too)
 *   XFORM_ALPHA  RGB32 <- ARGB32: the alpha blend with the weight
 *                ((a >> 1) * inv) >> 8; samples with alpha < 2 leave
 *                the destination alone
 * The piece is small enough to stay in the processor's nearest cache
 * between the two steps. */
enum
{
	XFORM_WRITE,
	XFORM_DIM,
	XFORM_OVER,
	XFORM_ALPHA,
	XFORM_PIECE = 256
};

static void Xform_Rows(Bmp_t* dst, const XformMap_t* m, const Bmp_t* src, int smooth, int how, int inv)
{
	const BlitRows_t* rows = BlitRows_Current();
	uint32_t piece[XFORM_PIECE];
	uint32_t x0 = (uint32_t)m->startX, y0 = (uint32_t)m->startY; // (the sums wrap, as the 32-bit ones of the original do)
	int i, j;
	for(j = 0; j < dst->h; j++, x0 += (uint32_t)m->rowX, y0 += (uint32_t)m->rowY)
	{
		uint32_t* d = (uint32_t*)ROW(dst, j);
		for(i = 0; i < dst->w; i += XFORM_PIECE)
		{
			int n = dst->w - i < XFORM_PIECE ? dst->w - i : XFORM_PIECE;
			int32_t x = (int32_t)(x0 + (uint32_t)i * (uint32_t)m->colX), y = (int32_t)(y0 + (uint32_t)i * (uint32_t)m->colY);
			uint32_t* out = how == XFORM_WRITE || how == XFORM_DIM ? d + i : piece;
			if(smooth)
				rows->sampleSmooth(out, n, src, x, y, m->colX, m->colY);
			else
				rows->sampleNearest(out, n, src, x, y, m->colX, m->colY);
			if(how == XFORM_DIM)
				rows->dimKeep(d + i, d + i, n, inv);
			else if(how == XFORM_OVER)
				rows->blendOver(d + i, piece, n, inv);
			else if(how == XFORM_ALPHA)
				rows->blendAlpha(d + i, piece, n, inv);
		}
	}
}

/* Draw src rotated and scaled onto an RGB32 destination (see bitmap.h for
 * the geometry).  A trivial transform (integer translation inside the
 * source) is a Blit_Blend of the matching sub-view in any mode; otherwise
 * RGB32 sources are blended by level (level 0 writes the transformed
 * picture outright, outside pixels black) and ARGB32 sources by their
 * alpha and level.  0 ok, 0x13 a zero scale; a level of 0x100 or more, or
 * other modes, draw nothing. */
int Blit_Xform(Bmp_t* dst, int32_t x16, int32_t y16, const Bmp_t* src, int32_t cx16, int32_t cy16,
	int32_t angle, int32_t sx, int32_t sy, int level, int smooth)
{
	Bmp_t view;
	XformMap_t m;
	if(sx == 0 || sy == 0)
		return 0x13;
	if(Xform_TrivialView(&view, dst, x16, y16, src, cx16, cy16, angle, sx, sy))
	{
		Blit_Blend(dst, &view, level);
		return 0;
	}
	if(dst->mode != PM_RGB32)
		return 0;
	if((uint32_t)level >= 0x100u) // fully transparent: nothing
		return 0;
	Xform_Setup(&m, x16, y16, cx16, cy16, angle, sx, sy);
	// an RGB32 source at level 0 is a plain (unblended) write of the transformed picture
	if(src->mode == PM_RGB32)
		Xform_Rows(dst, &m, src, smooth, level == 0 ? XFORM_WRITE : XFORM_OVER, 0x100 - level);
	else if(src->mode == PM_ARGB32)
		Xform_Rows(dst, &m, src, smooth, XFORM_ALPHA, 0x100 - level);
	return 0;
}

/* dst = src with the colour lanes scaled by (0x100 - level) / 256
 * (alpha kept); used by the trivial path of Blit_XformCopy */
static void Copy32_Dimmed(Bmp_t* dst, const Bmp_t* src, int level)
{
	const BlitRows_t* rows = ROWS_FOR(level >= 0 && level <= 0x100);
	int inv = 0x100 - level, y;
	for(y = 0; y < src->h; y++)
		rows->dimKeep((uint32_t*)ROW(dst, y), (const uint32_t*)ROW(src, y), src->w, inv);
}

// the trivial path of Blit_XformCopy: a Blit_Copy at level 0, else the dimmed copy of two equal 32-bit modes
static void Copy32_Level(Bmp_t* dst, const Bmp_t* src, int level)
{
	if(level == 0)
	{
		Blit_Copy(dst, src);
		return;
	}
	if(dst->mode == src->mode && (src->mode == PM_RGB32 || src->mode == PM_ARGB32))
		Copy32_Dimmed(dst, src, level);
}

/* Write src rotated and scaled into dst, which must be of the same mode
 * (RGB32 or ARGB32; the geometry as in Blit_Xform).  Every destination
 * pixel is replaced: the sample (black / transparent outside the source)
 * with its colour scaled by (0x100 - level) / 256 and its alpha kept; a
 * level of 0x100 or more clears dst.  0 ok, 0x13 a zero scale; nothing is
 * done when the modes differ or are not 32-bit. */
int Blit_XformCopy(Bmp_t* dst, int32_t x16, int32_t y16, const Bmp_t* src, int32_t cx16, int32_t cy16,
	int32_t angle, int32_t sx, int32_t sy, int level, int smooth)
{
	Bmp_t view;
	XformMap_t m;

	if(sx == 0 || sy == 0)
		return 0x13;
	if(dst->mode != src->mode)
		return 0;
	if(Xform_TrivialView(&view, dst, x16, y16, src, cx16, cy16, angle, sx, sy))
	{
		Copy32_Level(dst, &view, level);
		return 0;
	}
	if(src->mode != PM_RGB32 && src->mode != PM_ARGB32)
		return 0;
	if((uint32_t)level >= 0x100u)
	{
		Bmp_Clear(dst, NULL);
		return 0;
	}
	Xform_Setup(&m, x16, y16, cx16, cy16, angle, sx, sy);
	Xform_Rows(dst, &m, src, smooth, level ? XFORM_DIM : XFORM_WRITE, 0x100 - level); // colour * inv >> 8, alpha unchanged
	return 0;
}

/* Vertical scale only (angle 0, sx = 1.0), always smooth, of a 32-bit
 * picture; two pixels per step over an even destination width.  The
 * original performs no bounds checks at all - the caller (the zoomed
 * presentation of a display object, frame.c) positions the destination
 * inside the source - and reads the row below the last one when the final
 * row has a zero fraction, which cannot change the result.  This version
 * keeps the arithmetic and clamps the row index instead of reading past
 * the picture; columns outside the source read as 0. */
void Blit_XformVscale(Bmp_t* dst, int32_t x16, int32_t y16, const Bmp_t* src, int32_t cx16, int32_t cy16, int32_t sy)
{
	XformMap_t m;
	XformPos_t rowStart, p;
	int i, j, k, pairs = dst->w >> 1;
	Xform_Setup(&m, x16, y16, cx16, cy16, 0, 0x10000, sy);
	XFORM_ROWS(m, dst)
	{
		uint32_t* d = (uint32_t*)ROW(dst, j);
		if(m.colX == 0x10000 && m.colY == 0)
		{
			/* What the setup gives for no angle and no scale along x: a step
			 * of one whole pixel along the row and none down.  The row is then
			 * two source rows mixed (the fraction's sixteenths as the row's
			 * 128ths), and black where the source has no column. */
			const int x = rowStart.x >> 16, y = rowStart.y >> 16, fy = (rowStart.y >> 12) & 15, count = 2 * pairs;
			const int y0 = y < 0 ? 0 : y >= src->h ? src->h - 1
												   : y;
			const int y1 = y + 1 >= src->h ? src->h - 1 : y + 1 < 0 ? 0
																	: y + 1;
			int from = x < 0 ? (x < -count ? count : -x) : 0, to = src->w - x < count ? src->w - x : count;
			if(to < from)
				to = from;
			memset(d, 0, (size_t)from * 4);
			memset(d + to, 0, (size_t)(count - to) * 4);
			if(to > from)
				BlitRows_Current()->mixRows(d + from, (const uint32_t*)ROW(src, y0) + x + from, (const uint32_t*)ROW(src, y1) + x + from, to - from, 8 * (16 - fy));
			continue;
		}
		for(p = rowStart, i = 0; i < pairs; i++, p.x += 2 * m.colX, p.y += 2 * m.colY)
		{
			int x = p.x >> 16, y = p.y >> 16, fy = (p.y >> 12) & 15;
			int y0 = y < 0 ? 0 : y >= src->h ? src->h - 1
											 : y;
			int y1 = y + 1 >= src->h ? src->h - 1 : y + 1 < 0 ? 0
															  : y + 1;
			for(k = 0; k < 2; k++)
			{
				uint32_t a = 0, b = 0, out = 0;
				int l;
				if((uint32_t)(x + k) < (uint32_t)src->w)
				{
					a = PIX32(src, x + k, y0);
					b = PIX32(src, x + k, y1);
				}
				for(l = 0; l < 32; l += 8)
				{
					int pa = (int)((a >> l) & 0xff), pb = (int)((b >> l) & 0xff);
					out |= (uint32_t)Sat8(pb + (((pa - pb) * (16 - fy)) >> 4)) << l;
				}
				d[2 * i + k] = out;
			}
		}
	}
}

// ========================================================================
// skew (sprite mode 5 with setParam 0x60)
// ========================================================================

/* Every destination row is the source row shifted by a sine of
 * its index: offset(y) = (sin((y + phase) * 2pi / period) * src.w * amount
 * / 2) + (src.w - dst.w) / 2, in 16.16, sampled with 4-bit fractions.
 *
 * The source pointer of a row walks from column 0 and is advanced only for
 * columns inside the picture, while the bounds test uses the shifted column
 * index.  This is exact for offsets <= 0 - the only ones Sprite_RebuildSkew
 * produces, as it widens the destination by src.w * amount - and is kept
 * as is for positive offsets. */
static void Skew(Bmp_t* dst, const Bmp_t* src, int32_t period, int32_t phase, int32_t amount)
{
	int32_t* offs = (int32_t*)BGI_Alloc((size_t)dst->h * sizeof(int32_t));
	int32_t base = (int32_t)((uint32_t)(src->w - dst->w) << 15); // half the width difference, 16.16
	double fperiod = (double)(uint32_t)period;
	double amp = (double)((uint32_t)src->w * (uint32_t)amount); // 32-bit product
	int y, i, k;

	for(y = 0; y < dst->h; y++)
	{
		double ang = (double)((uint32_t)y + (uint32_t)phase) * 6.283185307179586 / fperiod;
		offs[y] = (BGI_Ftol(sin(ang) * amp) >> 1) + base;
	}
	for(y = 0; y < dst->h; y++)
	{
		int32_t off = offs[y];
		int col = off >> 16, fx = (off & 0xf000) >> 12;
		const uint32_t* sp = (const uint32_t*)ROW(src, y);
		uint32_t* d = (uint32_t*)ROW(dst, y);
		uint32_t prev = 0, cur;
		if(col <= 0)
		{
			/* The row not shifted to the left - all the sprite asks for: the
			 * walking pointer is then the column itself, and a pixel is two
			 * neighbours of the source row mixed.  Before the row and after
			 * it one of the two is black, further out both are. */
			const BlitRows_t* rows = BlitRows_Current();
			const uint32_t none = 0;
			const int wa = 8 * (16 - fx), w = src->w, dw = dst->w;
			const int first = -col;                                    // where source column 0 is the first of the two
			const int lead = first - 1;                                // where it is the second: the first is black
			const int last = first + w - 1;                            // where the row's last pixel is the first: the second is black
			const int count = w - 1 < dw - first ? w - 1 : dw - first; // the pixels with both
			memset(d, 0, (size_t)(lead < 0 ? 0 : lead > dw ? dw
														   : lead) *
					4);
			if(lead >= 0 && lead < dw)
				rows->mixRows(d + lead, &none, sp, 1, wa);
			if(count > 0)
				rows->mixRows(d + first, sp, sp + 1, count, wa);
			if(last < dw)
			{
				rows->mixRows(d + last, sp + w - 1, &none, 1, wa);
				memset(d + last + 1, 0, (size_t)(dw - last - 1) * 4);
			}
			continue;
		}
		if((uint32_t)col < (uint32_t)src->w)
			prev = *sp++;
		col++;
		for(i = 0; i < dst->w; i++, col++)
		{
			uint32_t out = 0;
			cur = 0;
			if((uint32_t)col < (uint32_t)src->w)
				cur = *sp++;
			for(k = 0; k < 32; k += 8)
			{
				int a = (int)((prev >> k) & 0xff), b = (int)((cur >> k) & 0xff);
				out |= (uint32_t)Sat8(b + (((a - b) * (16 - fx)) >> 4)) << k;
			}
			d[i] = out;
			prev = cur;
		}
	}
	BGI_Free(offs);
}

/* The skew of two pictures of one 32-bit mode and the same height:
 * `period` (rows) and `phase` (rows) place the sine wave, `amount` (16.16)
 * scales it - a row is shifted by sin * src.w * amount / 2 pixels.  Always
 * 0; nothing is drawn for other modes. */
int Blit_Skew(Bmp_t* dst, const Bmp_t* src, int32_t period, int32_t phase, int32_t amount)
{
	if(dst->mode != src->mode)
		return 0;
	if(src->mode != PM_RGB32 && src->mode != PM_ARGB32)
		return 0;
	Skew(dst, src, period, phase, amount);
	return 0;
}
