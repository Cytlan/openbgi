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
 * VEC_PIXELS pixels remain.  It gets the six loops as static functions
 * Fast_AlphaCopy .. Fast_AddPlain.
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
