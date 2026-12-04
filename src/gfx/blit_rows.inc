/*
 * This file is part of OpenBGI (https://openbgi.net).
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * blit_rows.inc - the fast rows, written once with the names of
 *                 blit_simd.h; included by blit_rows.c (four pixels at
 *                 a time: SSE2 or NEON) and by blit_rows_avx2.c (eight)
 *
 * The file that includes it has included blit_simd.h and says, as
 * ROWS_TAIL, the rows that take what is left of a row when fewer than
 * VEC_PIXELS pixels remain.  It gets the loops as static functions, one
 * for each member of BlitRows_t: Fast_AlphaCopy .. Fast_BlurFinish.
 */

// the colour lanes of widened pixels (blue, green, red set; alpha clear), and the alpha lanes; a Vec takes the first VEC_PIXELS words
static const uint32_t kColourLanes[8] = {0xffffffffu, 0x0000ffffu, 0xffffffffu, 0x0000ffffu, 0xffffffffu, 0x0000ffffu, 0xffffffffu, 0x0000ffffu};
static const uint32_t kAlphaLanes[8] = {0, 0xffff0000u, 0, 0xffff0000u, 0, 0xffff0000u, 0, 0xffff0000u};

// the low byte of each pixel on all four of its bytes: a weight under every lane once widened
#define SPREAD(w) \
	do \
	{ \
		(w) = V_Or((w), V_Shl32((w), 8)); \
		(w) = V_Or((w), V_Shl32((w), 16)); \
	} while(0)

// (x * (2^n - w) + y * w) >> n on eight lanes: x + (((y - x) * w) >> n) for bytes and 0 <= w <= 2^n (blit_internal.h)
#define MIX(x, y, w, whole, n) V_Shr16(V_Add16(V_Mul16((x), V_Sub16((whole), (w))), V_Mul16((y), (w))), (n))

// (the alpha lane gets the weight 0, so it keeps d's byte; clear pixels come out as they were)
static void Fast_AlphaCopy(uint32_t* d, const uint32_t* s, int n)
{
	const Vec k128 = V_Rep16(128), colour = V_Load(kColourLanes), seen = V_Rep32(0xfe000000u);
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec sv = V_Load(s + x), dv, w, lo, hi;
		if(V_IsZero(V_And(sv, seen)))
			continue; // all of them clear
		dv = V_Load(d + x);
		w = V_Shr32(sv, 25);
		SPREAD(w);
		lo = MIX(V_Lo16(dv), V_Lo16(sv), V_And(V_Lo16(w), colour), k128, 7);
		hi = MIX(V_Hi16(dv), V_Hi16(sv), V_And(V_Hi16(w), colour), k128, 7);
		V_Store(d + x, V_Pack(lo, hi));
	}
	ROWS_TAIL.alphaCopy(d + x, s + x, n - x);
}

// 0 <= inv <= 0x100
static void Fast_BlendAlpha(uint32_t* d, const uint32_t* s, int n, int inv)
{
	const Vec k128 = V_Rep16(128), colour = V_Load(kColourLanes), seen = V_Rep32(0xfe000000u), scale = V_Rep16(inv);
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec sv = V_Load(s + x), dv, w, lo, hi;
		if(V_IsZero(V_And(sv, seen)))
			continue;
		dv = V_Load(d + x);
		w = V_Shr32(sv, 25);
		SPREAD(w);
		lo = MIX(V_Lo16(dv), V_Lo16(sv), V_And(V_Shr16(V_Mul16(V_Lo16(w), scale), 8), colour), k128, 7);
		hi = MIX(V_Hi16(dv), V_Hi16(sv), V_And(V_Shr16(V_Mul16(V_Hi16(w), scale), 8), colour), k128, 7);
		V_Store(d + x, V_Pack(lo, hi));
	}
	ROWS_TAIL.blendAlpha(d + x, s + x, n - x, inv);
}

// 0 <= l2 <= 128 (the destination's weight is 0 on the alpha lane: the source's byte stays)
static void Fast_BlendPlain(uint32_t* d, const uint32_t* s, int n, int l2)
{
	const Vec k128 = V_Rep16(128), w = V_And(V_Rep16(l2), V_Load(kColourLanes));
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec sv = V_Load(s + x), dv = V_Load(d + x);
		Vec lo = MIX(V_Lo16(sv), V_Lo16(dv), w, k128, 7);
		Vec hi = MIX(V_Hi16(sv), V_Hi16(dv), w, k128, 7);
		V_Store(d + x, V_Pack(lo, hi));
	}
	ROWS_TAIL.blendPlain(d + x, s + x, n - x, l2);
}

// one half of the cross-faded pixels: the lanes of a, b and d, and the two alphas under every lane
#define CROSSFADE_HALF(out, a16, b16, d16, aa, ba) \
	do \
	{ \
		Vec va = V_Shr16(V_Mul16((aa), scale), 8), vb = V_Shr16(V_Mul16((ba), scale), 8); \
		Vec ra = MIX(va, vb, part, k256, 8); \
		Vec c = MIX(V_Shr16(V_Mul16((a16), va), 8), V_Shr16(V_Mul16((b16), vb), 8), part, k256, 8); \
		c = V_Add16(c, V_Shr16(V_Mul16((d16), V_Sub16(k256, ra)), 8)); \
		(out) = V_Sel(V_Eq16(ra, V_Zero()), (d16), V_And(c, colour)); \
	} while(0)

// 0 <= ratio <= 0x100, 0 <= inv <= 0x100
static void Fast_Crossfade(uint32_t* d, const uint32_t* pa, const uint32_t* pb, int n, int ratio, int inv)
{
	const Vec k256 = V_Rep16(256), colour = V_Load(kColourLanes), top = V_Rep32(0xff000000u), scale = V_Rep16(inv), part = V_Rep16(ratio);
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec av = V_Load(pa + x), bv = V_Load(pb + x), dv, aa, ba, lo, hi;
		if(V_IsZero(V_And(V_Or(av, bv), top)))
			continue; // both clear in all of them
		dv = V_Load(d + x);
		aa = V_Shr32(av, 24);
		ba = V_Shr32(bv, 24);
		SPREAD(aa);
		SPREAD(ba);
		CROSSFADE_HALF(lo, V_Lo16(av), V_Lo16(bv), V_Lo16(dv), V_Lo16(aa), V_Lo16(ba));
		CROSSFADE_HALF(hi, V_Hi16(av), V_Hi16(bv), V_Hi16(dv), V_Hi16(aa), V_Hi16(ba));
		V_Store(d + x, V_Pack(lo, hi));
	}
	ROWS_TAIL.crossfade(d + x, pa + x, pb + x, n - x, ratio, inv);
}

// one half of the added pixels: the colour lanes scaled by the weight, and twice the weight (or nothing) for the alpha lane
#define ADD_HALF(out, s16, a16) \
	do \
	{ \
		Vec w = level >= 0x100 ? (a16) : V_Shr16(V_Mul16((a16), scale), 8); \
		(out) = V_Or(V_And(V_Shr16(V_Mul16((s16), w), 7), colour), V_And(V_Add16(w, w), alpha)); \
	} while(0)

// 0 <= level
static void Fast_AddAlpha(uint32_t* d, const uint32_t* s, int n, int level, int withAlpha)
{
	const Vec colour = V_Load(kColourLanes), alpha = withAlpha ? V_Load(kAlphaLanes) : V_Zero(), seen = V_Rep32(0xfe000000u);
	const Vec scale = V_Rep16(level >= 0x100 ? 0 : level);
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec sv = V_Load(s + x), a, lo, hi;
		if(V_IsZero(V_And(sv, seen)))
			continue;
		a = V_Shr32(sv, 25);
		SPREAD(a);
		ADD_HALF(lo, V_Lo16(sv), V_Lo16(a));
		ADD_HALF(hi, V_Hi16(sv), V_Hi16(a));
		V_Store(d + x, V_AddSat8(V_Load(d + x), V_Pack(lo, hi)));
	}
	ROWS_TAIL.addAlpha(d + x, s + x, n - x, level, withAlpha);
}

// 0 <= level <= 0x100
static void Fast_AddPlain(uint32_t* d, const uint32_t* s, int n, int level, uint32_t top)
{
	const Vec colour = V_Load(kColourLanes), rgb = V_Rep32(0x00ffffffu), scale = V_Rep16(level), over = V_Rep32(top);
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec sv = V_Load(s + x), black = V_Eq32(V_And(sv, rgb), V_Zero()), lo, hi;
		if(V_IsZero(V_And(sv, rgb)))
			continue; // all of them black
		lo = V_And(V_Shr16(V_Mul16(V_Lo16(sv), scale), 8), colour);
		hi = V_And(V_Shr16(V_Mul16(V_Hi16(sv), scale), 8), colour);
		V_Store(d + x, V_AddSat8(V_Load(d + x), V_AndNot(black, V_Or(V_Pack(lo, hi), over))));
	}
	ROWS_TAIL.addPlain(d + x, s + x, n - x, level, top);
}

// the weight of the pixels' alphas under every lane (AlphaWeight): the lanes of a, scaled by the level below 0x100
#define ALPHA_WEIGHT(a16) (level >= 0x100 ? (a16) : V_Shr16(V_Mul16((a16), scale), 8))

// 0 < level
static void Fast_SubAlpha(uint32_t* d, const uint32_t* s, int n, int level)
{
	const Vec colour = V_Load(kColourLanes), seen = V_Rep32(0xfe000000u), scale = V_Rep16(level >= 0x100 ? 0 : level);
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec sv = V_Load(s + x), a, lo, hi;
		if(V_IsZero(V_And(sv, seen)))
			continue;
		a = V_Shr32(sv, 25);
		SPREAD(a);
		lo = V_And(V_Shr16(V_Mul16(V_Lo16(sv), ALPHA_WEIGHT(V_Lo16(a))), 7), colour);
		hi = V_And(V_Shr16(V_Mul16(V_Hi16(sv), ALPHA_WEIGHT(V_Hi16(a))), 7), colour);
		V_Store(d + x, V_SubSat8(V_Load(d + x), V_Pack(lo, hi)));
	}
	ROWS_TAIL.subAlpha(d + x, s + x, n - x, level);
}

// any level: the low 16 bits of the first product are the plain loop's, whatever the level
static void Fast_MulPlain(uint32_t* d, const uint32_t* s, int n, int level)
{
	const Vec k256 = V_Rep16(256), l2 = V_Rep16(level >> 1);
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec sv = V_Load(s + x), dv = V_Load(d + x);
		Vec dl = V_Lo16(dv), dh = V_Hi16(dv);
		Vec lo = V_Add16(dl, V_MulHi16(V_Mul16(V_Sub16(V_Lo16(sv), k256), l2), V_Add16(dl, dl)));
		Vec hi = V_Add16(dh, V_MulHi16(V_Mul16(V_Sub16(V_Hi16(sv), k256), l2), V_Add16(dh, dh)));
		V_Store(d + x, V_Pack(lo, hi));
	}
	ROWS_TAIL.mulPlain(d + x, s + x, n - x, level);
}

// one half of the multiplied pixels: d + ((((s * d) >> 8) - d) * w >> 7), the weight 0 on the alpha lane
#define MUL_HALF(out, s16, d16, a16) \
	do \
	{ \
		Vec w = V_And(ALPHA_WEIGHT(a16), colour); \
		(out) = V_Add16((d16), V_Sar16(V_Mul16(V_Sub16(V_Shr16(V_Mul16((s16), (d16)), 8), (d16)), w), 7)); \
	} while(0)

// 0 < level
static void Fast_MulAlpha(uint32_t* d, const uint32_t* s, int n, int level)
{
	const Vec colour = V_Load(kColourLanes), seen = V_Rep32(0xfe000000u), scale = V_Rep16(level >= 0x100 ? 0 : level);
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec sv = V_Load(s + x), dv, a, lo, hi;
		if(V_IsZero(V_And(sv, seen)))
			continue;
		dv = V_Load(d + x);
		a = V_Shr32(sv, 25);
		SPREAD(a);
		MUL_HALF(lo, V_Lo16(sv), V_Lo16(dv), V_Lo16(a));
		MUL_HALF(hi, V_Hi16(sv), V_Hi16(dv), V_Hi16(a));
		V_Store(d + x, V_Pack(lo, hi));
	}
	ROWS_TAIL.mulAlpha(d + x, s + x, n - x, level);
}

// d + s' - ((d * s') >> 8) on eight lanes
#define SCREEN(d16, s2) V_Sub16(V_Add16((d16), (s2)), V_Shr16(V_Mul16((d16), (s2)), 8))

// 0 < level <= 0x100
static void Fast_ScreenPlain(uint32_t* d, const uint32_t* s, int n, int level)
{
	const Vec scale = V_Rep16(level);
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec sv = V_Load(s + x), dv = V_Load(d + x);
		Vec lo = SCREEN(V_Lo16(dv), V_Shr16(V_Mul16(V_Lo16(sv), scale), 8));
		Vec hi = SCREEN(V_Hi16(dv), V_Shr16(V_Mul16(V_Hi16(sv), scale), 8));
		V_Store(d + x, V_Pack(lo, hi));
	}
	ROWS_TAIL.screenPlain(d + x, s + x, n - x, level);
}

// 0 < level (the weight is 0 on the alpha lane: d's byte stays)
static void Fast_ScreenAlpha(uint32_t* d, const uint32_t* s, int n, int level)
{
	const Vec colour = V_Load(kColourLanes), seen = V_Rep32(0xfe000000u), scale = V_Rep16(level >= 0x100 ? 0 : level);
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec sv = V_Load(s + x), dv, a, lo, hi;
		if(V_IsZero(V_And(sv, seen)))
			continue;
		dv = V_Load(d + x);
		a = V_Shr32(sv, 25);
		SPREAD(a);
		lo = SCREEN(V_Lo16(dv), V_Shr16(V_Mul16(V_Lo16(sv), V_And(ALPHA_WEIGHT(V_Lo16(a)), colour)), 7));
		hi = SCREEN(V_Hi16(dv), V_Shr16(V_Mul16(V_Hi16(sv), V_And(ALPHA_WEIGHT(V_Hi16(a)), colour)), 7));
		V_Store(d + x, V_Pack(lo, hi));
	}
	ROWS_TAIL.screenAlpha(d + x, s + x, n - x, level);
}

// 0 <= inv <= 0x100
static void Fast_Dim(uint32_t* d, const uint32_t* s, int n, int inv)
{
	const Vec scale = V_And(V_Rep16(inv), V_Load(kColourLanes));
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec sv = V_Load(s + x);
		V_Store(d + x, V_Pack(V_Shr16(V_Mul16(V_Lo16(sv), scale), 8), V_Shr16(V_Mul16(V_Hi16(sv), scale), 8)));
	}
	ROWS_TAIL.dim(d + x, s + x, n - x, inv);
}

// 0 < inv <= 0x100 (the weight is 0 on the alpha lane: d's byte stays)
static void Fast_DimAlpha(uint32_t* d, const uint32_t* s, int n, int inv)
{
	const Vec k128 = V_Rep16(128), colour = V_Load(kColourLanes), seen = V_Rep32(0xfe000000u), scale = V_Rep16(inv);
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec sv = V_Load(s + x), dv, w, lo, hi;
		if(V_IsZero(V_And(sv, seen)))
			continue;
		dv = V_Load(d + x);
		w = V_Shr32(sv, 25);
		SPREAD(w);
		lo = MIX(V_Lo16(dv), V_Shr16(V_Mul16(V_Lo16(sv), scale), 8), V_And(V_Lo16(w), colour), k128, 7);
		hi = MIX(V_Hi16(dv), V_Shr16(V_Mul16(V_Hi16(sv), scale), 8), V_And(V_Hi16(w), colour), k128, 7);
		V_Store(d + x, V_Pack(lo, hi));
	}
	ROWS_TAIL.dimAlpha(d + x, s + x, n - x, inv);
}

// 0 <= level <= 0x100
static void Fast_Tint(uint32_t* d, const uint32_t* s, int n, uint32_t colour, int level)
{
	const Vec scale = V_And(V_Rep16(0x100 - level), V_Load(kColourLanes));
	// what the colour adds to each lane: (colour * level) >> 8, a byte each
	const Vec add = V_Lo16(V_Rep32((((colour & 0xff) * (uint32_t)level) >> 8) | (((((colour >> 8) & 0xff) * (uint32_t)level) >> 8) << 8) |
		(((((colour >> 16) & 0xff) * (uint32_t)level) >> 8) << 16)));
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec sv = V_Load(s + x);
		V_Store(d + x, V_Pack(V_Add16(V_Shr16(V_Mul16(V_Lo16(sv), scale), 8), add), V_Add16(V_Shr16(V_Mul16(V_Hi16(sv), scale), 8), add)));
	}
	ROWS_TAIL.tint(d + x, s + x, n - x, colour, level);
}

// 0 <= inv <= 0x100 (the weight is 0 on the alpha lane: d's byte stays)
static void Fast_BlendOver(uint32_t* d, const uint32_t* s, int n, int inv)
{
	const Vec k256 = V_Rep16(256), w = V_And(V_Rep16(inv), V_Load(kColourLanes));
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec sv = V_Load(s + x), dv = V_Load(d + x);
		Vec lo = MIX(V_Lo16(dv), V_Lo16(sv), w, k256, 8);
		Vec hi = MIX(V_Hi16(dv), V_Hi16(sv), w, k256, 8);
		V_Store(d + x, V_Pack(lo, hi));
	}
	ROWS_TAIL.blendOver(d + x, s + x, n - x, inv);
}

// 0 <= inv <= 0x100 (the alpha lane is scaled by 256: it stays)
static void Fast_DimKeep(uint32_t* d, const uint32_t* s, int n, int inv)
{
	const Vec scale = V_Or(V_And(V_Rep16(inv), V_Load(kColourLanes)), V_And(V_Rep16(256), V_Load(kAlphaLanes)));
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec sv = V_Load(s + x);
		V_Store(d + x, V_Pack(V_Shr16(V_Mul16(V_Lo16(sv), scale), 8), V_Shr16(V_Mul16(V_Hi16(sv), scale), 8)));
	}
	ROWS_TAIL.dimKeep(d + x, s + x, n - x, inv);
}

// the position of sample i of a line (wrapping, as the plain rows count)
#define SAMPLE_AT(v, i, dv) ((int32_t)((uint32_t)(v) + (uint32_t)(i) * (uint32_t)(dv)))

/* VEC_PIXELS samples at a time where all of their four pixels lie in the
 * picture - nearly everywhere.  The positions are lanes of two vectors;
 * from them come the place of each sample's first pixel and its two
 * fractions.  The pixels are fetched in pairs (V_GatherPairs), and the
 * three mixes of a sample ((a * (16 - f) + b * f) >> 4, blit_sample.h)
 * are worked on all lanes.  A group that touches an edge takes the plain
 * sample for each of its pixels. */
static void Fast_SampleSmooth(uint32_t* out, int n, const Bmp_t* src, int32_t x, int32_t y, int32_t dx, int32_t dy)
{
	const Vec k16 = V_Rep16(16), zero = V_Zero(), f15 = V_Rep32(15);
	const uint32_t* base = (const uint32_t*)(const void*)src->pixels;
	const int32_t stride = src->pitch / 4;
	const Vec vstride = V_Rep32(stride), maxX = V_Rep32(src->w - 2), maxY = V_Rep32(src->h - 2);
	const Vec stepX = V_Rep32((uint32_t)dx * VEC_PIXELS), stepY = V_Rep32((uint32_t)dy * VEC_PIXELS);
	Vec vx = V_Add32(V_Rep32(x), V_Mul32(V_Ramp(), V_Rep32(dx))), vy = V_Add32(V_Rep32(y), V_Mul32(V_Ramp(), V_Rep32(dy)));
	int i;
	for(i = 0; i + VEC_PIXELS <= n; i += VEC_PIXELS, vx = V_Add32(vx, stepX), vy = V_Add32(vy, stepY))
	{
		Vec xi = V_Sar32(vx, 16), yi = V_Sar32(vy, 16);
		// outside: a place below 0, or one whose right or lower neighbour is past the picture
		Vec outside = V_Or(V_Or(V_Gt32(zero, xi), V_Gt32(zero, yi)), V_Or(V_Gt32(xi, maxX), V_Gt32(yi, maxY)));
		if(V_IsZero(outside))
		{
			Vec idx = V_Add32(V_Mul32(yi, vstride), xi);
			Vec fx = V_And(V_Shr32(vx, 12), f15), fy = V_And(V_Shr32(vy, 12), f15);
			Vec p00, p01, p10, p11, fxl, fxh, lo, hi;
			V_GatherPairs(base, idx, &p00, &p01);
			V_GatherPairs(base + stride, idx, &p10, &p11);
			SPREAD(fx); // the fraction under each of the pixel's lanes
			SPREAD(fy);
			fxl = V_Lo16(fx);
			fxh = V_Hi16(fx);
			lo = MIX(MIX(V_Lo16(p00), V_Lo16(p01), fxl, k16, 4), MIX(V_Lo16(p10), V_Lo16(p11), fxl, k16, 4), V_Lo16(fy), k16, 4);
			hi = MIX(MIX(V_Hi16(p00), V_Hi16(p01), fxh, k16, 4), MIX(V_Hi16(p10), V_Hi16(p11), fxh, k16, 4), V_Hi16(fy), k16, 4);
			V_Store(out + i, V_Pack(lo, hi));
		}
		else
			ROWS_TAIL.sampleSmooth(out + i, VEC_PIXELS, src, SAMPLE_AT(x, i, dx), SAMPLE_AT(y, i, dy), dx, dy);
	}
	ROWS_TAIL.sampleSmooth(out + i, n - i, src, SAMPLE_AT(x, i, dx), SAMPLE_AT(y, i, dy), dx, dy);
}

// the nearest pixel is a fetch and no arithmetic: the plain row is the fastest there is (tests/blitrows.c, `time`)
static void Fast_SampleNearest(uint32_t* out, int n, const Bmp_t* src, int32_t x, int32_t y, int32_t dx, int32_t dy)
{
	ROWS_TAIL.sampleNearest(out, n, src, x, y, dx, dy);
}

// ---- with both alphas ------------------------------------------------------------------------

// a number of each 32-bit lane (below 2^16) on both of its 16-bit halves: V_Dup32Lo and V_Dup32Hi then put it under a widened pixel's four lanes
#define BOTH_HALVES(v) V_Or((v), V_Shl32((v), 16))

/* The pixels sv over dv, where both have an alpha: sa holds the source's
 * alphas as 32-bit lanes (0 .. 0xff).  The plain loop's sums: t the
 * destination's remaining weight, ra the new alpha (1 where it would be
 * 0, as the blend at a level has it), and the two fractions of 256 by
 * division.  A solid source pixel comes out as itself; the caller keeps
 * d where the plain loop skips. */
#define OVER(out, sv, dv, sa) \
	do \
	{ \
		Vec t = V_Shr32(V_Mul16(V_Sub32(k256, (sa)), V_Shr32((dv), 24)), 8); \
		Vec ra = V_Add32(t, (sa)), fs, fd, lo, hi; \
		ra = V_Sub32(ra, V_Eq32(ra, V_Zero())); \
		fs = V_Div32(V_Shl32((sa), 8), ra); \
		fd = V_Div32(V_Shl32(t, 8), ra); \
		fs = BOTH_HALVES(fs); \
		fd = BOTH_HALVES(fd); \
		lo = V_Shr16(V_Add16(V_Mul16(V_Lo16(sv), V_Dup32Lo(fs)), V_Mul16(V_Lo16(dv), V_Dup32Lo(fd))), 8); \
		hi = V_Shr16(V_Add16(V_Mul16(V_Hi16(sv), V_Dup32Hi(fs)), V_Mul16(V_Hi16(dv), V_Dup32Hi(fd))), 8); \
		(out) = V_Or(V_And(V_Pack(lo, hi), rgb), V_Shl32(ra, 24)); \
	} while(0)

static void Fast_OverAlpha(uint32_t* d, const uint32_t* s, int n)
{
	const Vec k256 = V_Rep32(256), rgb = V_Rep32(0x00ffffffu), top = V_Rep32(0xff000000u);
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec sv = V_Load(s + x), dv, sa, out;
		if(V_IsZero(V_And(sv, top)))
			continue; // all of them clear
		if(V_IsZero(V_AndNot(sv, top)))
		{
			V_Store(d + x, sv); // all of them solid
			continue;
		}
		dv = V_Load(d + x);
		sa = V_Shr32(sv, 24);
		OVER(out, sv, dv, sa);
		V_Store(d + x, V_Sel(V_Eq32(sa, V_Zero()), dv, out));
	}
	ROWS_TAIL.overAlpha(d + x, s + x, n - x);
}

// 0 <= inv <= 0x100
static void Fast_OverAlphaLevel(uint32_t* d, const uint32_t* s, int n, int inv)
{
	const Vec k256 = V_Rep32(256), k255 = V_Rep32(255), rgb = V_Rep32(0x00ffffffu), top = V_Rep32(0xff000000u), scale = V_Rep32(inv);
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec sv = V_Load(s + x), dv, sa, out;
		if(V_IsZero(V_And(sv, top)))
			continue;
		dv = V_Load(d + x);
		// the high dword of pixel * inv: each byte's product takes in the carry of the bytes below it
		sa = V_Shr32(V_Mul16(V_And(sv, k255), scale), 8);
		sa = V_Shr32(V_Add32(V_Mul16(V_And(V_Shr32(sv, 8), k255), scale), sa), 8);
		sa = V_Shr32(V_Add32(V_Mul16(V_And(V_Shr32(sv, 16), k255), scale), sa), 8);
		sa = V_Shr32(V_Add32(V_Mul16(V_Shr32(sv, 24), scale), sa), 8);
		OVER(out, sv, dv, sa);
		V_Store(d + x, V_Sel(V_Eq32(V_And(sv, top), V_Zero()), dv, out));
	}
	ROWS_TAIL.overAlphaLevel(d + x, s + x, n - x, inv);
}

// 0 <= ratio <= 0x100
static void Fast_CrossfadeTo(uint32_t* d, const uint32_t* pa, const uint32_t* pb, int n, int ratio)
{
	const Vec k256 = V_Rep16(256), part = V_Rep16(ratio);
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec av = V_Load(pa + x), bv = V_Load(pb + x);
		Vec lo = MIX(V_Lo16(av), V_Lo16(bv), part, k256, 8);
		Vec hi = MIX(V_Hi16(av), V_Hi16(bv), part, k256, 8);
		V_Store(d + x, V_Pack(lo, hi));
	}
	ROWS_TAIL.crossfadeTo(d + x, pa + x, pb + x, n - x, ratio);
}

// 0 <= ratio <= 0x100 (the two weights' sum then stays within its 16 bits)
static void Fast_CrossfadeToAlpha(uint32_t* d, const uint32_t* pa, const uint32_t* pb, int n, int ratio)
{
	const Vec k128 = V_Rep16(128), rgb = V_Rep32(0x00ffffffu), partA = V_Rep32(0x100 - ratio), partB = V_Rep32(ratio);
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec av = V_Load(pa + x), bv = V_Load(pb + x);
		Vec wa = V_Mul16(V_Shr32(av, 24), partA);
		Vec sum = V_Add32(wa, V_Mul16(V_Shr32(bv, 24), partB));
		Vec none = V_Eq32(sum, V_Zero()), w, lo, hi;
		w = V_Div32(V_Shl32(wa, 7), V_Sub32(sum, none)); // 0 .. 0x80
		w = BOTH_HALVES(w);
		lo = MIX(V_Lo16(bv), V_Lo16(av), V_Dup32Lo(w), k128, 7);
		hi = MIX(V_Hi16(bv), V_Hi16(av), V_Dup32Hi(w), k128, 7);
		V_Store(d + x, V_AndNot(none, V_Or(V_And(V_Pack(lo, hi), rgb), V_Shl32(V_Shr32(sum, 8), 24))));
	}
	ROWS_TAIL.crossfadeToAlpha(d + x, pa + x, pb + x, n - x, ratio);
}

// ---- through a gray picture --------------------------------------------------------------------

// how far each pixel is below the wipe's threshold, as 32-bit lanes: thr - (g << mode), held to 0 .. 0x100
#define WIPE_DEPTH(v, g) \
	do \
	{ \
		(v) = V_Sub32(edge, V_Mul16(V_Bytes32(g), widen)); \
		(v) = V_And((v), V_Gt32((v), V_Zero())); \
		(v) = V_Sel(V_Gt32((v), k256), k256, (v)); \
	} while(0)

// d toward s by the weights w (32-bit lanes, 0 .. 127) on blue, green and red; the top byte keeps d's
#define MIX7_STORE(d, dv, sv, w) \
	do \
	{ \
		Vec lo, hi; \
		SPREAD(w); \
		lo = MIX(V_Lo16(dv), V_Lo16(sv), V_And(V_Lo16(w), colour), k128, 7); \
		hi = MIX(V_Hi16(dv), V_Hi16(sv), V_And(V_Hi16(w), colour), k128, 7); \
		V_Store((d), V_Pack(lo, hi)); \
	} while(0)

// 0 <= mode <= 7, 0 <= inv <= 0x100
static void Fast_Wipe(uint32_t* d, const uint32_t* s, const uint8_t* g, int n, int thr, int mode, int inv)
{
	const Vec k128 = V_Rep16(128), colour = V_Load(kColourLanes), k256 = V_Rep32(256), edge = V_Rep32(thr), widen = V_Rep32(1 << mode), scale = V_Rep32(inv);
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec v, sv, dv, w;
		WIPE_DEPTH(v, g + x);
		if(V_IsZero(v))
			continue; // none of them shown yet
		sv = V_Load(s + x);
		dv = V_Load(d + x);
		w = V_Shr32(V_Mul16(v, V_Shr32(sv, 24)), 9);
		w = V_Shr32(V_Mul16(w, scale), 8);
		MIX7_STORE(d + x, dv, sv, w);
	}
	ROWS_TAIL.wipe(d + x, s + x, g + x, n - x, thr, mode, inv);
}

// 0 <= mode <= 7
static void Fast_WipeTo(uint32_t* d, const uint32_t* s, const uint8_t* g, int n, int thr, int mode)
{
	const Vec k256 = V_Rep32(256), edge = V_Rep32(thr), widen = V_Rep32(1 << mode), rgb = V_Rep32(0x00ffffffu), top = V_Rep32(0xff000000u);
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec v, sv = V_Load(s + x);
		WIPE_DEPTH(v, g + x);
		V_Store(d + x, V_Or(V_And(sv, rgb), V_And(V_Shl32(V_Mul16(V_Shr32(sv, 24), v), 16), top)));
	}
	ROWS_TAIL.wipeTo(d + x, s + x, g + x, n - x, thr, mode);
}

// 0 <= inv <= 0x100
static void Fast_Masked(uint32_t* d, const uint32_t* s, const uint8_t* g, int n, int inv)
{
	const Vec k128 = V_Rep16(128), colour = V_Load(kColourLanes), scale = V_Rep32(inv);
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec sv = V_Load(s + x), dv, w;
		w = V_AndNot(V_Eq32(V_Bytes32(g + x), V_Zero()), V_Shr32(sv, 25));
		if(V_IsZero(w))
			continue;
		dv = V_Load(d + x);
		w = V_Shr32(V_Mul16(w, scale), 8);
		MIX7_STORE(d + x, dv, sv, w);
	}
	ROWS_TAIL.masked(d + x, s + x, g + x, n - x, inv);
}

// 0 <= param <= 7, base within 16 bits
static void Fast_ThroughGray(uint32_t* d, const uint32_t* s, const uint8_t* g, int n, int base, int param)
{
	const Vec k128 = V_Rep16(128), colour = V_Load(kColourLanes), k255 = V_Rep32(255), start = V_Rep32(base), widen = V_Rep32(1 << param);
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec v = V_Add32(V_Mul16(V_Bytes32(g + x), widen), start), some = V_Gt32(v, V_Zero()), whole, sv, dv, w, lo, hi;
		if(V_IsZero(some))
			continue; // d stays in all of them
		sv = V_Load(s + x);
		whole = V_Gt32(v, k255);
		if(V_IsZero(V_AndNot(whole, some)))
		{
			// s whole or d: nothing to mix
			V_Store(d + x, V_Sel(whole, sv, V_Load(d + x)));
			continue;
		}
		dv = V_Load(d + x);
		w = V_Shr32(V_AndNot(whole, V_And(v, some)), 1);
		SPREAD(w);
		lo = MIX(V_Lo16(dv), V_Lo16(sv), V_And(V_Lo16(w), colour), k128, 7);
		hi = MIX(V_Hi16(dv), V_Hi16(sv), V_And(V_Hi16(w), colour), k128, 7);
		V_Store(d + x, V_Sel(whole, sv, V_Pack(lo, hi)));
	}
	ROWS_TAIL.throughGray(d + x, s + x, g + x, n - x, base, param);
}

static void Fast_ColourGray(uint32_t* d, const uint8_t* g, int n, uint32_t colour32)
{
	const Vec k128 = V_Rep16(128), colour = V_Load(kColourLanes), cv = V_Rep32(colour32);
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec w = V_Shr32(V_Bytes32(g + x), 1), dv;
		if(V_IsZero(w))
			continue;
		dv = V_Load(d + x);
		MIX7_STORE(d + x, dv, cv, w);
	}
	ROWS_TAIL.colourGray(d + x, g + x, n - x, colour32);
}

static void Fast_ColourGrayAlpha(uint32_t* d, const uint8_t* g, int n, uint32_t colour32)
{
	const Vec k256 = V_Rep32(256), rgb = V_Rep32(0x00ffffffu), cv = V_Rep32(colour32);
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec sa = V_Bytes32(g + x), dv, out;
		if(V_IsZero(sa))
			continue;
		dv = V_Load(d + x);
		OVER(out, cv, dv, sa);
		V_Store(d + x, V_Sel(V_Eq32(sa, V_Zero()), dv, out));
	}
	ROWS_TAIL.colourGrayAlpha(d + x, g + x, n - x, colour32);
}

// ---- a scaled picture --------------------------------------------------------------------------

/* VEC_PIXELS samples at a time where each has both of its pixels in the
 * row; the others go to the next smaller loop one group at a time.  A
 * row wider than 0x8000 pixels is left to the plain loop, which holds a
 * place to 0x7fff. */
static void Fast_ScaleRow(uint32_t* out, int n, const uint32_t* row, int w, uint32_t x, uint32_t dx)
{
	const Vec k128 = V_Rep16(128), whole = V_Rep32(128), f127 = V_Rep32(127), last = V_Rep32(w - 1), step = V_Rep32(dx * VEC_PIXELS);
	Vec vx = V_Add32(V_Rep32(x), V_Mul32(V_Ramp(), V_Rep32(dx)));
	int i = 0;
	if(w <= 0x8000)
		for(; i + VEC_PIXELS <= n; i += VEC_PIXELS, vx = V_Add32(vx, step))
		{
			Vec xi = V_Shr32(vx, 16);
			if(V_IsZero(V_Eq32(V_Gt32(last, xi), V_Zero())))
			{
				// the weight of the first pixel, 1 .. 128, under each of its lanes
				Vec wa = V_Sub32(whole, V_And(V_Shr32(vx, 9), f127)), pa, pb;
				V_GatherPairs(row, xi, &pa, &pb);
				wa = BOTH_HALVES(wa);
				V_Store(out + i, V_Pack(MIX(V_Lo16(pb), V_Lo16(pa), V_Dup32Lo(wa), k128, 7), MIX(V_Hi16(pb), V_Hi16(pa), V_Dup32Hi(wa), k128, 7)));
			}
			else
				ROWS_TAIL.scaleRow(out + i, VEC_PIXELS, row, w, x + (uint32_t)i * dx, dx);
		}
	ROWS_TAIL.scaleRow(out + i, n - i, row, w, x + (uint32_t)i * dx, dx);
}

// 0 <= wa <= 128
static void Fast_MixRows(uint32_t* d, const uint32_t* pa, const uint32_t* pb, int n, int wa)
{
	const Vec k128 = V_Rep16(128), w = V_Rep16(wa);
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec av = V_Load(pa + x), bv = V_Load(pb + x);
		V_Store(d + x, V_Pack(MIX(V_Lo16(bv), V_Lo16(av), w, k128, 7), MIX(V_Hi16(bv), V_Hi16(av), w, k128, 7)));
	}
	ROWS_TAIL.mixRows(d + x, pa + x, pb + x, n - x, wa);
}

// ---- overlay and hard light --------------------------------------------------------------------

/* The curve on the lanes of s and d (OverlayLane): the product below the
 * middle, 255 less the product of what is left above it; sel is the
 * lanes that choose.  Where the upper branch is taken one factor is at
 * most 128, so the product stays within its 16 bits.  -1 .. 508. */
#define OVERLAY(s16, d16, sel) \
	V_Sel(V_Eq16(V_And((sel), k128), k128), V_Sub16(k255, V_Shr16(V_Mul16(V_Sub16(k256, (s16)), V_Sub16(k256, (d16))), 7)), V_Shr16(V_Mul16((s16), (d16)), 7))

static void Fast_OverlayFull(uint32_t* d, const uint32_t* s, int n, int bySource)
{
	const Vec k128 = V_Rep16(128), k255 = V_Rep16(255), k256 = V_Rep16(256);
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec sv = V_Load(s + x), dv = V_Load(d + x);
		Vec sl = V_Lo16(sv), sh = V_Hi16(sv), dl = V_Lo16(dv), dh = V_Hi16(dv);
		V_Store(d + x, V_Pack(OVERLAY(sl, dl, bySource ? sl : dl), OVERLAY(sh, dh, bySource ? sh : dh)));
	}
	ROWS_TAIL.overlayFull(d + x, s + x, n - x, bySource);
}

// d + ((ov - d) * w >> 7) on 16-bit lanes that wrap (pmullw, psraw, paddw)
#define TOWARD(d16, ov, w) V_Add16((d16), V_Sar16(V_Mul16(V_Sub16((ov), (d16)), (w)), 7))

// 0 < level < 0x100
static void Fast_OverlayLevel(uint32_t* d, const uint32_t* s, int n, int level, int bySource)
{
	const Vec k128 = V_Rep16(128), k255 = V_Rep16(255), k256 = V_Rep16(256);
	// the weights of a pixel's four lanes: blue and green carry the level's lowest bit at the top, alpha has none
	const uint16_t half = (uint16_t)(level >> 1), odd = (uint16_t)(half + ((level & 1) << 15));
	const uint16_t weights[16] = {odd, odd, half, 0, odd, odd, half, 0, odd, odd, half, 0, odd, odd, half, 0};
	const Vec lanes = V_Load(weights);
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec sv = V_Load(s + x), dv = V_Load(d + x);
		Vec sl = V_Lo16(sv), sh = V_Hi16(sv), dl = V_Lo16(dv), dh = V_Hi16(dv);
		Vec lo = TOWARD(dl, OVERLAY(sl, dl, bySource ? sl : dl), lanes);
		Vec hi = TOWARD(dh, OVERLAY(sh, dh, bySource ? sh : dh), lanes);
		V_Store(d + x, V_Pack(lo, hi));
	}
	ROWS_TAIL.overlayLevel(d + x, s + x, n - x, level, bySource);
}

// 0 < level
static void Fast_OverlayAlpha(uint32_t* d, const uint32_t* s, int n, int level, int bySource)
{
	const Vec k128 = V_Rep16(128), k255 = V_Rep16(255), k256 = V_Rep16(256);
	const Vec colour = V_Load(kColourLanes), seen = V_Rep32(0xfe000000u), scale = V_Rep16(level >= 0x100 ? 0 : level);
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec sv = V_Load(s + x), dv, a, sl, sh, dl, dh, lo, hi;
		if(V_IsZero(V_And(sv, seen)))
			continue;
		dv = V_Load(d + x);
		a = V_Shr32(sv, 25);
		SPREAD(a);
		sl = V_Lo16(sv);
		sh = V_Hi16(sv);
		dl = V_Lo16(dv);
		dh = V_Hi16(dv);
		lo = TOWARD(dl, OVERLAY(sl, dl, bySource ? sl : dl), V_And(ALPHA_WEIGHT(V_Lo16(a)), colour));
		hi = TOWARD(dh, OVERLAY(sh, dh, bySource ? sh : dh), V_And(ALPHA_WEIGHT(V_Hi16(a)), colour));
		V_Store(d + x, V_Pack(lo, hi));
	}
	ROWS_TAIL.overlayAlpha(d + x, s + x, n - x, level, bySource);
}

// ---- the filters -------------------------------------------------------------------------------

// three numbers of 0 .. 255 (more is held to 255) as the blue, green and red of a pixel
#define BYTES3(a) ((uint32_t)((a)[0] > 255 ? 255 : (a)[0]) | (uint32_t)((a)[1] > 255 ? 255 : (a)[1]) << 8 | (uint32_t)((a)[2] > 255 ? 255 : (a)[2]) << 16)

// 0 <= add
static void Fast_AddColour(uint32_t* d, const uint32_t* s, int n, const int* add)
{
	const Vec av = V_Rep32(BYTES3(add));
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
		V_Store(d + x, V_AddSat8(V_Load(s + x), av));
	ROWS_TAIL.addColour(d + x, s + x, n - x, add);
}

// 0 <= inv <= 0x100, 0 <= add <= 0xff
static void Fast_TintKeep(uint32_t* d, const uint32_t* s, int n, int inv, const int* add)
{
	const Vec scale = V_And(V_Rep16(inv), V_Load(kColourLanes)), av = V_Lo16(V_Rep32(BYTES3(add))), top = V_Rep32(0xff000000u);
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec sv = V_Load(s + x);
		Vec out = V_Pack(V_Add16(V_Shr16(V_Mul16(V_Lo16(sv), scale), 8), av), V_Add16(V_Shr16(V_Mul16(V_Hi16(sv), scale), 8), av));
		V_Store(d + x, V_Or(out, V_And(sv, top)));
	}
	ROWS_TAIL.tintKeep(d + x, s + x, n - x, inv, add);
}

// 0 <= l2 <= 128
static void Fast_XorTint(uint32_t* d, const uint32_t* s, int n, uint32_t colour32, int l2)
{
	const Vec k128 = V_Rep16(128), w = V_And(V_Rep16(l2), V_Load(kColourLanes)), cv = V_Rep32(colour32 & 0x00ffffffu);
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec sv = V_Load(s + x), xv = V_Xor(sv, cv);
		V_Store(d + x, V_Pack(MIX(V_Lo16(sv), V_Lo16(xv), w, k128, 7), MIX(V_Hi16(sv), V_Hi16(xv), w, k128, 7)));
	}
	ROWS_TAIL.xorTint(d + x, s + x, n - x, colour32, l2);
}

/* 0 <= level <= 0x100.  What the plain loop takes from its table is worked
 * out here: v = (luma + 1) * level, held below 0x8000, and for each
 * channel ((v * colour) >> 16) << 1. */
static void Fast_LumaTint(uint32_t* d, const uint32_t* s, int n, uint32_t colour32, int level, const uint16_t* table)
{
	const Vec scale = V_And(V_Rep16(0x100 - level), V_Load(kColourLanes)), cv = V_Lo16(V_Rep32(colour32 & 0x00ffffffu));
	const Vec k255 = V_Rep32(255), one = V_Rep32(1), byB = V_Rep32(28), byG = V_Rep32(151), byR = V_Rep32(77), lv = V_Rep32(level);
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec sv = V_Load(s + x), v, lo, hi;
		v = V_Add32(V_Mul16(V_And(sv, k255), byB), V_Add32(V_Mul16(V_And(V_Shr32(sv, 8), k255), byG), V_Mul16(V_And(V_Shr32(sv, 16), k255), byR)));
		v = V_Mul16(V_Add32(V_Shr32(v, 9), one), lv);
		v = V_Sub32(v, V_Shr32(v, 15)); // 0x8000 -> 0x7fff
		v = BOTH_HALVES(v);
		lo = V_MulHi16(V_Dup32Lo(v), cv);
		hi = V_MulHi16(V_Dup32Hi(v), cv);
		lo = V_Add16(V_Shr16(V_Mul16(V_Lo16(sv), scale), 8), V_Add16(lo, lo));
		hi = V_Add16(V_Shr16(V_Mul16(V_Hi16(sv), scale), 8), V_Add16(hi, hi));
		V_Store(d + x, V_Pack(lo, hi));
	}
	ROWS_TAIL.lumaTint(d + x, s + x, n - x, colour32, level, table);
}

// 0 <= param <= 7, base within 16 bits
static void Fast_TintGray(uint32_t* d, const uint8_t* g, int n, uint32_t colour32, int base, int param)
{
	const Vec k128 = V_Rep16(128), colour = V_Load(kColourLanes), k255 = V_Rep32(255), start = V_Rep32(base), widen = V_Rep32(1 << param);
	const Vec cv = V_Rep32(colour32), rgb = V_Rep32(0x00ffffffu);
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec v = V_Add32(V_Mul16(V_Bytes32(g + x), widen), start), some = V_Gt32(v, V_Zero()), whole = V_Gt32(v, k255), dv, w, lo, hi;
		if(V_IsZero(V_Eq32(whole, V_Zero())))
			continue; // d stays in all of them
		if(V_IsZero(some))
		{
			V_Store(d + x, cv); // the colour in all of them
			continue;
		}
		dv = V_Load(d + x);
		w = V_Shr32(V_AndNot(whole, V_And(v, some)), 1);
		SPREAD(w);
		lo = MIX(V_Lo16(cv), V_Lo16(dv), V_And(V_Lo16(w), colour), k128, 7);
		hi = MIX(V_Hi16(cv), V_Hi16(dv), V_And(V_Hi16(w), colour), k128, 7);
		V_Store(d + x, V_Sel(whole, dv, V_Sel(some, V_And(V_Pack(lo, hi), rgb), cv)));
	}
	ROWS_TAIL.tintGray(d + x, g + x, n - x, colour32, base, param);
}

// ---- the displacement and the blur -------------------------------------------------------------

/* 0 <= level < 0x100.  The vectors are worked out as lanes of 16 bits,
 * both halves of a pixel's vector at once.  VEC_PIXELS samples at a time
 * where all of their four pixels lie in the picture; the others go to the
 * next smaller loop one group at a time. */
static void Fast_Displace(uint32_t* out, int n, const Bmp_t* src, int x, int y, const uint32_t* v1, const uint32_t* v2, int kind, int level)
{
	const Vec k8 = V_Rep16(8), zero = V_Zero(), f7 = V_Rep32(7), eight = V_Rep32(8), even = V_Rep16(0xfffe), scale = V_Rep16(level << 7);
	const uint32_t* base = (const uint32_t*)(const void*)src->pixels;
	const int32_t stride = src->pitch / 4;
	const Vec vstride = V_Rep32(stride), maxX = V_Rep32(src->w - 2), maxY = V_Rep32(src->h - 2), row = V_Rep32(y), step = V_Rep32(VEC_PIXELS);
	Vec col = V_Add32(V_Rep32(x), V_Ramp());
	int i;
	for(i = 0; i + VEC_PIXELS <= n; i += VEC_PIXELS, col = V_Add32(col, step))
	{
		Vec h = V_Load(v1 + i), hx, hy, xi, yi, outside;
		if(kind == 0)
			h = V_Sar16(h, 1);
		else if(kind == 1)
			h = V_MulHi16(h, scale);
		else
		{
			Vec a1 = V_And(h, even);
			h = V_Add16(V_MulHi16(V_Sub16(V_Load(v2 + i), a1), scale), V_Sar16(a1, 1));
		}
		hx = V_Sar32(V_Shl32(h, 16), 16);
		hy = V_Sar32(h, 16);
		xi = V_Add32(col, V_Sar32(hx, 3));
		yi = V_Add32(row, V_Sar32(hy, 3));
		outside = V_Or(V_Or(V_Gt32(zero, xi), V_Gt32(zero, yi)), V_Or(V_Gt32(xi, maxX), V_Gt32(yi, maxY)));
		if(V_IsZero(outside))
		{
			Vec idx = V_Add32(V_Mul32(yi, vstride), xi);
			// the weights of the first pixel of each pair and of the first row, 1 .. 8
			Vec wx = V_Sub32(eight, V_And(hx, f7)), wy = V_Sub32(eight, V_And(hy, f7));
			Vec p00, p01, p10, p11, wxl, wxh, lo, hi;
			V_GatherPairs(base, idx, &p00, &p01);
			V_GatherPairs(base + stride, idx, &p10, &p11);
			SPREAD(wx);
			SPREAD(wy);
			wxl = V_Lo16(wx);
			wxh = V_Hi16(wx);
			lo = MIX(MIX(V_Lo16(p11), V_Lo16(p10), wxl, k8, 3), MIX(V_Lo16(p01), V_Lo16(p00), wxl, k8, 3), V_Lo16(wy), k8, 3);
			hi = MIX(MIX(V_Hi16(p11), V_Hi16(p10), wxh, k8, 3), MIX(V_Hi16(p01), V_Hi16(p00), wxh, k8, 3), V_Hi16(wy), k8, 3);
			V_Store(out + i, V_Pack(lo, hi));
		}
		else
			ROWS_TAIL.displace(out + i, VEC_PIXELS, src, x + i, y, v1 + i, v2 ? v2 + i : v2, kind, level);
	}
	ROWS_TAIL.displace(out + i, n - i, src, x + i, y, v1 + i, v2 ? v2 + i : v2, kind, level);
}

/* The sums of n bytes, each shifted down by shift, and q = 0x10003 / n: the
 * average then fits a byte.  (The sums are in memory as the lanes of a
 * widened pixel are, two pixels to sixteen bytes.) */
static void Fast_BlurFinish(uint32_t* d, const uint64_t* sums, int n, int q, int shift)
{
	const Vec scale = V_Rep16(q), up = V_Rep16(1 << shift);
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec lo = V_Mul16(V_MulHi16(V_Load(sums + x), scale), up);
		Vec hi = V_Mul16(V_MulHi16(V_Load(sums + x + VEC_PIXELS / 2), scale), up);
		V_Store(d + x, V_PackInOrder(lo, hi));
	}
	ROWS_TAIL.blurFinish(d + x, sums + x, n - x, q, shift);
}

// ---- the blends of the later builds (blit_later.c) ---------------------------------------------

/* The sums below hold signed numbers in the 16-bit lanes.  Where a
 * product would not fit, the two factors are shifted up to 16 bits
 * between them and the high half is taken (V_MulHi16): (x << a) * (w <<
 * b) >> 16 is x * w >> (16 - a - b), rounded down as the plain loops do. */

// 0 <= level <= 0x100: s + ((colour - s) * level >> 8) as ((colour - s) << 7) * (level << 1) >> 16
static void Fast_TintLater(uint32_t* d, const uint32_t* s, int n, uint32_t colour, int level)
{
	const Vec lanes = V_Load(kColourLanes), cv = V_Lo16(V_Rep32(colour & 0x00ffffffu)), k128 = V_Rep16(128), scale = V_Rep16(level << 1);
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec sv = V_Load(s + x), sl = V_Lo16(sv), sh = V_Hi16(sv);
		Vec lo = V_Add16(sl, V_MulHi16(V_Mul16(V_Sub16(cv, sl), k128), scale));
		Vec hi = V_Add16(sh, V_MulHi16(V_Mul16(V_Sub16(cv, sh), k128), scale));
		V_Store(d + x, V_Pack(V_And(lo, lanes), V_And(hi, lanes)));
	}
	ROWS_TAIL.tintLater(d + x, s + x, n - x, colour, level);
}

// the curve of 1.636 on (CurveLater): the product below the middle, 2(s + d) - 255 - the product above; 0 .. 257
#define OVERLAY_LATE(s16, d16, sel) \
	V_Sel(V_Eq16(V_And((sel), k128), k128), V_Sub16(V_Sub16(V_Add16(V_Add16((s16), (d16)), V_Add16((s16), (d16))), k255), V_Shr16(V_Mul16((s16), (d16)), 7)), \
		V_Shr16(V_Mul16((s16), (d16)), 7))

static void Fast_OverlayFullLater(uint32_t* d, const uint32_t* s, int n, int bySource)
{
	const Vec k128 = V_Rep16(128), k255 = V_Rep16(255);
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec sv = V_Load(s + x), dv = V_Load(d + x);
		Vec sl = V_Lo16(sv), sh = V_Hi16(sv), dl = V_Lo16(dv), dh = V_Hi16(dv);
		V_Store(d + x, V_Pack(OVERLAY_LATE(sl, dl, bySource ? sl : dl), OVERLAY_LATE(sh, dh, bySource ? sh : dh)));
	}
	ROWS_TAIL.overlayFullLater(d + x, s + x, n - x, bySource);
}

// 0 < level < 0x100 (the weight is 0 on the alpha lane: d's byte stays)
static void Fast_OverlayLevelLater(uint32_t* d, const uint32_t* s, int n, int level, int bySource, int late)
{
	const Vec k128 = V_Rep16(128), k255 = V_Rep16(255), k256 = V_Rep16(256), k64 = V_Rep16(64), lanes = V_Load(kColourLanes);
	const Vec w = V_And(V_Rep16(late ? level << 2 : level >> 1), lanes);
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec sv = V_Load(s + x), dv = V_Load(d + x);
		Vec sl = V_Lo16(sv), sh = V_Hi16(sv), dl = V_Lo16(dv), dh = V_Hi16(dv), lo, hi;
		if(late)
		{
			// d + ((ov - d) * level >> 8) as ((ov - d) << 6) * (level << 2) >> 16
			lo = V_Add16(dl, V_MulHi16(V_Mul16(V_Sub16(OVERLAY_LATE(sl, dl, bySource ? sl : dl), dl), k64), w));
			hi = V_Add16(dh, V_MulHi16(V_Mul16(V_Sub16(OVERLAY_LATE(sh, dh, bySource ? sh : dh), dh), k64), w));
		}
		else
		{
			// (the earlier curve gives -1 .. 255, so the product with the 7-bit weight fits)
			lo = TOWARD(dl, OVERLAY(sl, dl, bySource ? sl : dl), w);
			hi = TOWARD(dh, OVERLAY(sh, dh, bySource ? sh : dh), w);
		}
		V_Store(d + x, V_Pack(lo, hi));
	}
	ROWS_TAIL.overlayLevelLater(d + x, s + x, n - x, level, bySource, late);
}

// a number below 0x10000 in each 32-bit lane, put under the four lanes of its pixel once widened
#define UNDER_LO(v) V_Dup32Lo(BOTH_HALVES(v))
#define UNDER_HI(v) V_Dup32Hi(BOTH_HALVES(v))

// 0 < level <= 0x100: d + ((ov - d) * w >> 12) with w = alpha * level >> 4, as ((ov - d) << 4) * w >> 16
static void Fast_OverlayAlphaLater(uint32_t* d, const uint32_t* s, int n, int level, int bySource)
{
	const Vec k128 = V_Rep16(128), k255 = V_Rep16(255), k16 = V_Rep16(16), lanes = V_Load(kColourLanes), seen = V_Rep32(0xff000000u), lv = V_Rep32(level);
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec sv = V_Load(s + x), dv, w, sl, sh, dl, dh, lo, hi;
		if(V_IsZero(V_And(sv, seen)))
			continue;
		dv = V_Load(d + x);
		w = V_Shr32(V_Mul16(V_Shr32(sv, 24), lv), 4); // (alpha * level is below 0x10000: the low halves' product is the whole one)
		sl = V_Lo16(sv);
		sh = V_Hi16(sv);
		dl = V_Lo16(dv);
		dh = V_Hi16(dv);
		lo = V_Add16(dl, V_MulHi16(V_Mul16(V_Sub16(OVERLAY_LATE(sl, dl, bySource ? sl : dl), dl), k16), V_And(UNDER_LO(w), lanes)));
		hi = V_Add16(dh, V_MulHi16(V_Mul16(V_Sub16(OVERLAY_LATE(sh, dh, bySource ? sh : dh), dh), k16), V_And(UNDER_HI(w), lanes)));
		V_Store(d + x, V_Pack(lo, hi));
	}
	ROWS_TAIL.overlayAlphaLater(d + x, s + x, n - x, level, bySource);
}

// 0 < level <= 0x100
static void Fast_ScreenAlphaLater(uint32_t* d, const uint32_t* s, int n, int level)
{
	const Vec lanes = V_Load(kColourLanes), seen = V_Rep32(0xff000000u), lv = V_Rep32(level);
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec sv = V_Load(s + x), dv, w, lo, hi;
		if(V_IsZero(V_And(sv, seen)))
			continue;
		dv = V_Load(d + x);
		w = V_Shr32(V_Mul16(V_Shr32(sv, 24), lv), 8);
		lo = SCREEN(V_Lo16(dv), V_Shr16(V_Mul16(V_Lo16(sv), V_And(UNDER_LO(w), lanes)), 8));
		hi = SCREEN(V_Hi16(dv), V_Shr16(V_Mul16(V_Hi16(sv), V_And(UNDER_HI(w), lanes)), 8));
		V_Store(d + x, V_Pack(lo, hi));
	}
	ROWS_TAIL.screenAlphaLater(d + x, s + x, n - x, level);
}

// the alpha in 7 bits in each 32-bit lane, 128 for 127 (the comparison gives -1 there)
#define ALPHA7_LATER(sv, k127) V_Sub32(V_Shr32((sv), 25), V_Eq32(V_Shr32((sv), 25), (k127)))

// 0 <= inv <= 0x100
static void Fast_DimAlphaLater(uint32_t* d, const uint32_t* s, int n, int inv)
{
	const Vec lanes = V_Load(kColourLanes), seen = V_Rep32(0xfe000000u), k127 = V_Rep32(127), scale = V_Rep16(inv);
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec sv = V_Load(s + x), dv, k, dl, dh, lo, hi;
		if(V_IsZero(V_And(sv, seen)))
			continue;
		dv = V_Load(d + x);
		k = ALPHA7_LATER(sv, k127);
		dl = V_Lo16(dv);
		dh = V_Hi16(dv);
		lo = TOWARD(dl, V_Shr16(V_Mul16(V_Lo16(sv), scale), 8), V_And(UNDER_LO(k), lanes));
		hi = TOWARD(dh, V_Shr16(V_Mul16(V_Hi16(sv), scale), 8), V_And(UNDER_HI(k), lanes));
		V_Store(d + x, V_Pack(lo, hi));
	}
	ROWS_TAIL.dimAlphaLater(d + x, s + x, n - x, inv);
}

// 0 <= level <= 0x100
static void Fast_LumaTintLater(uint32_t* d, const uint32_t* s, int n, uint32_t colour, int level)
{
	const Vec lanes = V_Load(kColourLanes), cv = V_Lo16(V_Rep32(colour & 0x00ffffffu)), w = V_Rep16(level >> 1);
	const Vec k255 = V_Rep32(255), byB = V_Rep32(28), byG = V_Rep32(151), byR = V_Rep32(77);
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec sv = V_Load(s + x), sl = V_Lo16(sv), sh = V_Hi16(sv), gray, lo, hi;
		gray = V_Add32(V_Mul16(V_And(sv, k255), byB), V_Add32(V_Mul16(V_And(V_Shr32(sv, 8), k255), byG), V_Mul16(V_And(V_Shr32(sv, 16), k255), byR)));
		gray = V_Shr32(gray, 8);
		lo = TOWARD(sl, V_Shr16(V_Mul16(UNDER_LO(gray), cv), 8), w);
		hi = TOWARD(sh, V_Shr16(V_Mul16(UNDER_HI(gray), cv), 8), w);
		V_Store(d + x, V_Pack(V_And(lo, lanes), V_And(hi, lanes)));
	}
	ROWS_TAIL.lumaTintLater(d + x, s + x, n - x, colour, level);
}

/* 0 < inv <= 0x100.  One 32-bit lane for each pixel holds its alphas and
 * the two weights fs and fd; the colours are then (s * fs + d * fd) >> 8
 * on the 16-bit lanes, which wrap as the plain loop's 16 bits do.
 *
 * With pairs the weights are OverPair's, the same single-precision steps
 * on a lane each.  Where both alphas are 0 the sum ra is 0: 1 is added
 * to it there (the comparison gives -1), as OverPair divides by 1.
 *
 * Without, they are whole numbers: (sa << 8) / ra and (t << 8) / ra are
 * below 2^24 over less than 2^17 with a quotient of 256 at most, where
 * the division of two floats, cut off, is the whole numbers' (V_Div32). */
static void Fast_OverAlphaLater(uint32_t* d, const uint32_t* s, int n, int inv, int pairs)
{
	const Vec zero = V_Zero(), k255 = V_Rep32(255), rgb = V_Rep32(0x00ffffffu), seen = V_Rep32(0xff000000u), iv = V_Rep32(inv), whole = V_Rep32(0x10000);
	const VecF level = VF_Rep(0.00390625f * (float)inv), by256 = VF_Rep(0.00390625f), f256 = VF_Rep(256.0f), one = VF_Rep(1.0f);
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec sv = V_Load(s + x), dv, a, da, clear, opaque, skip, copy, fs, fd, ra, lo, hi, out;
		if(V_IsZero(V_And(sv, seen)))
			continue; // all of them clear
		dv = V_Load(d + x);
		a = V_Shr32(sv, 24);
		da = V_Shr32(dv, 24);
		clear = V_Eq32(a, zero);
		opaque = V_Eq32(a, k255);
		if(pairs)
		{
			VecF sa = VF_Mul(VF_From32(a), level), t, sum, r;
			t = VF_Mul(VF_From32(da), by256);
			t = VF_Mul(t, VF_Sub(f256, sa));
			sum = VF_Add(t, sa);
			r = VF_Div(one, VF_Sub(sum, VF_From32(V_Eq32(V_Or(a, da), zero))));
			fs = VF_Cut(VF_Mul(VF_Mul(sa, r), f256));
			fd = VF_Cut(VF_Mul(VF_Mul(t, r), f256));
			ra = VF_Cut(sum);
			skip = V_And(clear, V_SwapPairs(clear));
			copy = V_And(opaque, V_SwapPairs(opaque));
		}
		else
		{
			Vec sa = V_Mul16(a, iv), t, sum, den; // (alpha * inv is below 0x10000)
			t = V_Shr32(V_Mul32(V_Sub32(whole, sa), da), 8);
			sum = V_Add32(sa, t);
			den = V_Sub32(sum, clear); // (never 0: the clear pixels are passed over below)
			fs = V_Div32(V_Shl32(sa, 8), den);
			fd = V_Div32(V_Shl32(t, 8), den);
			ra = V_Shr32(sum, 8);
			skip = clear;
			copy = opaque;
		}
		if(inv < 0x100)
			copy = zero;
		ra = V_Sel(V_Gt32(ra, k255), k255, ra);
		lo = V_Shr16(V_Add16(V_Mul16(V_Lo16(sv), UNDER_LO(fs)), V_Mul16(V_Lo16(dv), UNDER_LO(fd))), 8);
		hi = V_Shr16(V_Add16(V_Mul16(V_Hi16(sv), UNDER_HI(fs)), V_Mul16(V_Hi16(dv), UNDER_HI(fd))), 8);
		out = V_Or(V_And(V_Pack(lo, hi), rgb), V_Shl32(ra, 24));
		out = V_Sel(copy, sv, out);
		V_Store(d + x, V_Sel(skip, dv, out));
	}
	ROWS_TAIL.overAlphaLater(d + x, s + x, n - x, inv, pairs);
}

static void Fast_Premultiply(uint32_t* d, const uint32_t* s, int n, int later)
{
	const Vec lanes = V_Load(kColourLanes), k127 = V_Rep32(later ? 127 : 0x7fffffff);
	int x;
	for(x = 0; x + VEC_PIXELS <= n; x += VEC_PIXELS)
	{
		Vec sv = V_Load(s + x), k = ALPHA7_LATER(sv, k127);
		V_Store(d + x, V_Pack(V_Shr16(V_Mul16(V_Lo16(sv), V_And(UNDER_LO(k), lanes)), 7), V_Shr16(V_Mul16(V_Hi16(sv), V_And(UNDER_HI(k), lanes)), 7)));
	}
	ROWS_TAIL.premultiply(d + x, s + x, n - x, later);
}
