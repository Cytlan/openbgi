/*
 * This file is part of OpenBGI (https://openbgi.net).
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * tests/blitrows.c - the fast rows of the blitters against the plain ones
 *                    (src/gfx/blit_rows.c); built as test_blitrows by
 *                    `make test`
 *
 * kBlitRows holds the build's SSE2 or NEON loops, kBlitRowsAvx2 the
 * loops for AVX2 (run where the processor has it), kBlitRowsPlain the
 * word-lane ones, and all must give the same bytes.  Each case runs one
 * loop of each over the same random rows - every length from 0 to 70,
 * rows that start at any byte, runs of clear, solid and black pixels,
 * every level the fast loop takes - and compares the rows and the
 * pixels on both sides of them, which no loop may touch.  The loops that
 * divide by an alpha are also run over every pair of alphas.
 *
 * `test_blitrows time` prints instead what a 1920 x 1080 pass of each
 * loop takes with each kind of rows, in milliseconds (the best of nine):
 * onto a picture of the same size, and onto a band of six rows.
 */
#include "bgi/gfx/bitmap.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "check.h"

enum
{
	MAXN = 70,
	EDGE = 5,    // pixels kept on each side of a row
	CASES = 40000 // for each loop
};

static uint32_t gSeed = 0x2545f491u;

static uint32_t Next(void)
{
	gSeed ^= gSeed << 13;
	gSeed ^= gSeed >> 17;
	gSeed ^= gSeed << 5;
	return gSeed;
}

// noise with what the loops branch on: runs of clear pixels (alpha 0 and 1), of solid ones, of black ones
static void Noise(uint32_t* p, int n)
{
	int x, run = 0;
	uint32_t kind = 0;
	for(x = 0; x < n; x++)
	{
		uint32_t v = Next();
		if(run-- <= 0)
		{
			kind = Next() % 8;
			run = (int)(Next() % 11);
		}
		switch(kind)
		{
			case 0: v &= 0x00ffffffu; break;
			case 1: v = (v & 0x00ffffffu) | 0x01000000u; break;
			case 2: v |= 0xff000000u; break;
			case 3: v = (v & 0x00ffffffu) | 0xfe000000u; break;
			case 4: v &= 0xff000000u; break;
			case 5: v = 0; break;
			default: break;
		}
		p[x] = v;
	}
}

/* rows that begin at any byte: the pixels are copied to and from a byte
 * buffer at offset 0 .. 15, so that no loop can count on alignment */
typedef struct Row
{
	uint8_t bytes[(MAXN + 2 * EDGE) * 4 + 16];
	uint32_t* p; // the first pixel of the row proper
} Row_t;

static void Row_Set(Row_t* r, const uint32_t* pixels, int offset)
{
	memcpy(r->bytes + offset, pixels, (MAXN + 2 * EDGE) * 4);
	r->p = (uint32_t*)(void*)(r->bytes + offset + EDGE * 4);
}

static uint32_t gA[MAXN + 2 * EDGE], gB[MAXN + 2 * EDGE], gD[MAXN + 2 * EDGE];
static Row_t gRowA, gRowB, gPlain, gFast;
static int gN;

// a row of a gray picture, beginning at any byte: runs of 0, of 1, of 0xff, slopes and noise
static uint8_t gGrayBytes[MAXN + 16];
static const uint8_t* gGray;

static void Gray(void)
{
	int off = (int)(Next() % 16), x, run = 0;
	uint32_t kind = 0;
	for(x = 0; x < MAXN; x++)
	{
		uint32_t v = Next() & 0xff;
		if(run-- <= 0)
		{
			kind = Next() % 7;
			run = (int)(Next() % 11);
		}
		switch(kind)
		{
			case 0: v = 0; break;
			case 1: v = 1; break;
			case 2: v = 0xff; break;
			case 3: v = (uint32_t)(x * 5) & 0xff; break;
			default: break;
		}
		gGrayBytes[off + x] = (uint8_t)v;
	}
	gGray = gGrayBytes + off;
}

// a small picture to take samples of, its rows further apart than they are wide
enum
{
	PW = 37,
	PH = 23,
	PSTRIDE = PW + 3
};
static uint32_t gPixels[PSTRIDE * PH];
static Bmp_t gPicture;

static void Picture(void)
{
	Noise(gPixels, PSTRIDE * PH);
	gPicture.pixels = (uint8_t*)(void*)gPixels;
	gPicture.pitch = PSTRIDE * 4;
	gPicture.w = PW;
	gPicture.h = PH;
	gPicture.mode = PM_ARGB32;
	gPicture.bpp = 4;
}

static void Begin(void)
{
	int off = (int)(Next() % 16);
	Noise(gA, MAXN + 2 * EDGE);
	Noise(gB, MAXN + 2 * EDGE);
	Noise(gD, MAXN + 2 * EDGE);
	gN = (int)(Next() % (MAXN + 1));
	Row_Set(&gRowA, gA, (int)(Next() % 16));
	Row_Set(&gRowB, gB, (int)(Next() % 16));
	Row_Set(&gPlain, gD, off);
	Row_Set(&gFast, gD, off);
}

// (for the LATER loops of TestRows: the row a call writes, the plain one and then the fast one)
static int gSwap;
#define OUT (gSwap ? gFast.p : gPlain.p)

static int Same(void)
{
	return memcmp(gPlain.p - EDGE, gFast.p - EDGE, (MAXN + 2 * EDGE) * 4) == 0 // the rows, and what lies beside them
		&& memcmp(gPlain.p - EDGE, gD, EDGE * 4) == 0 && memcmp(gPlain.p + gN, gD + EDGE + gN, (size_t)(MAXN + EDGE - gN) * 4) == 0;
}

static void Report(const char* rows, const char* what, int differ)
{
	if(differ)
	{
		printf("  FAIL %s, %s: %d of %d rows differ\n", rows, what, differ, CASES);
		gFails++;
	}
}

/* may the rows for AVX2 run here?  The engine asks its host (Cpu_HasAvx2);
 * a test has none and asks the compiler's own check of the processor */
static int RunsAvx2(void)
{
#if defined(__GNUC__) && (defined(__x86_64__) || defined(__i386__))
	return kBlitRowsAvx2.name != NULL && __builtin_cpu_supports("avx2");
#else
	return 0;
#endif
}

static void TestRows(const BlitRows_t* fast)
{
	int i, differ;

	for(i = differ = 0; i < CASES; i++)
	{
		Begin();
		kBlitRowsPlain.alphaCopy(gPlain.p, gRowA.p, gN);
		fast->alphaCopy(gFast.p, gRowA.p, gN);
		differ += !Same();
	}
	Report(fast->name, "alpha copy", differ);

	for(i = differ = 0; i < CASES; i++)
	{
		int inv = (int)(Next() % 0x101);
		Begin();
		kBlitRowsPlain.blendAlpha(gPlain.p, gRowA.p, gN, inv);
		fast->blendAlpha(gFast.p, gRowA.p, gN, inv);
		differ += !Same();
	}
	Report(fast->name, "blend with alpha", differ);

	for(i = differ = 0; i < CASES; i++)
	{
		int l2 = (int)(Next() % 129);
		Begin();
		kBlitRowsPlain.blendPlain(gPlain.p, gRowA.p, gN, l2);
		fast->blendPlain(gFast.p, gRowA.p, gN, l2);
		differ += !Same();
	}
	Report(fast->name, "blend without alpha", differ);

	for(i = differ = 0; i < CASES; i++)
	{
		int ratio = (int)(Next() % 0x101), inv = (int)(Next() % 0x101);
		if(i % 16 == 0)
			ratio = i % 32 ? 0 : 0x100; // the ends
		if(i % 24 == 0)
			inv = i % 48 ? 0 : 0x100;
		Begin();
		kBlitRowsPlain.crossfade(gPlain.p, gRowA.p, gRowB.p, gN, ratio, inv);
		fast->crossfade(gFast.p, gRowA.p, gRowB.p, gN, ratio, inv);
		differ += !Same();
	}
	Report(fast->name, "cross fade", differ);

	for(i = differ = 0; i < CASES; i++)
	{
		int level = (int)(Next() % 0x180), withAlpha = (int)(Next() & 1);
		Begin();
		kBlitRowsPlain.addAlpha(gPlain.p, gRowA.p, gN, level, withAlpha);
		fast->addAlpha(gFast.p, gRowA.p, gN, level, withAlpha);
		differ += !Same();
	}
	Report(fast->name, "add with alpha", differ);

	for(i = differ = 0; i < CASES; i++)
	{
		int level = (int)(Next() % 0x101);
		uint32_t top = Next() & 1 ? (uint32_t)(level > 0xff ? 0xff : level) << 24 : 0;
		Begin();
		kBlitRowsPlain.addPlain(gPlain.p, gRowA.p, gN, level, top);
		fast->addPlain(gFast.p, gRowA.p, gN, level, top);
		differ += !Same();
	}
	Report(fast->name, "add without alpha", differ);

	for(i = differ = 0; i < CASES; i++)
	{
		int level = 1 + (int)(Next() % 0x180);
		Begin();
		kBlitRowsPlain.subAlpha(gPlain.p, gRowA.p, gN, level);
		fast->subAlpha(gFast.p, gRowA.p, gN, level);
		differ += !Same();
	}
	Report(fast->name, "subtract", differ);

	for(i = differ = 0; i < CASES; i++)
	{
		int level = (int)(Next() % 0x300) - 0x100; // any level, below 0 and above 0x100 too
		Begin();
		kBlitRowsPlain.mulPlain(gPlain.p, gRowA.p, gN, level);
		fast->mulPlain(gFast.p, gRowA.p, gN, level);
		differ += !Same();
	}
	Report(fast->name, "multiply without alpha", differ);

	for(i = differ = 0; i < CASES; i++)
	{
		int level = 1 + (int)(Next() % 0x180);
		Begin();
		kBlitRowsPlain.mulAlpha(gPlain.p, gRowA.p, gN, level);
		fast->mulAlpha(gFast.p, gRowA.p, gN, level);
		differ += !Same();
	}
	Report(fast->name, "multiply with alpha", differ);

	for(i = differ = 0; i < CASES; i++)
	{
		int level = 1 + (int)(Next() % 0x100);
		Begin();
		kBlitRowsPlain.screenPlain(gPlain.p, gRowA.p, gN, level);
		fast->screenPlain(gFast.p, gRowA.p, gN, level);
		differ += !Same();
	}
	Report(fast->name, "screen without alpha", differ);

	for(i = differ = 0; i < CASES; i++)
	{
		int level = 1 + (int)(Next() % 0x180);
		Begin();
		kBlitRowsPlain.screenAlpha(gPlain.p, gRowA.p, gN, level);
		fast->screenAlpha(gFast.p, gRowA.p, gN, level);
		differ += !Same();
	}
	Report(fast->name, "screen with alpha", differ);

	for(i = differ = 0; i < CASES; i++)
	{
		int inv = (int)(Next() % 0x101);
		Begin();
		kBlitRowsPlain.dim(gPlain.p, gRowA.p, gN, inv);
		fast->dim(gFast.p, gRowA.p, gN, inv);
		differ += !Same();
	}
	Report(fast->name, "dim without alpha", differ);

	for(i = differ = 0; i < CASES; i++)
	{
		int inv = 1 + (int)(Next() % 0x100);
		Begin();
		kBlitRowsPlain.dimAlpha(gPlain.p, gRowA.p, gN, inv);
		fast->dimAlpha(gFast.p, gRowA.p, gN, inv);
		differ += !Same();
	}
	Report(fast->name, "dim with alpha", differ);

	for(i = differ = 0; i < CASES; i++)
	{
		int level = (int)(Next() % 0x101);
		uint32_t colour = Next() & 0x00ffffffu;
		if(i % 16 == 0)
			colour = i % 32 ? 0x00ffffffu : 0; // the ends
		Begin();
		kBlitRowsPlain.tint(gPlain.p, gRowA.p, gN, colour, level);
		fast->tint(gFast.p, gRowA.p, gN, colour, level);
		differ += !Same();
	}
	Report(fast->name, "tint", differ);

	for(i = differ = 0; i < CASES; i++)
	{
		int inv = (int)(Next() % 0x101);
		Begin();
		kBlitRowsPlain.blendOver(gPlain.p, gRowA.p, gN, inv);
		fast->blendOver(gFast.p, gRowA.p, gN, inv);
		differ += !Same();
	}
	Report(fast->name, "blend at a level", differ);

	for(i = differ = 0; i < CASES; i++)
	{
		int inv = (int)(Next() % 0x101);
		Begin();
		kBlitRowsPlain.dimKeep(gPlain.p, gRowA.p, gN, inv);
		fast->dimKeep(gFast.p, gRowA.p, gN, inv);
		differ += !Same();
	}
	Report(fast->name, "dim with the alpha kept", differ);

	/* the samples of a turned or scaled picture: lines that begin anywhere around a small picture and run
	 * anywhere, across its edges and corners too; now and then a step so large that the positions wrap */
	for(i = differ = 0; i < 2 * CASES; i++)
	{
		int smooth = i & 1;
		int32_t x = ((int32_t)(Next() % (PW + 16)) - 8) * 0x10000 + (int32_t)(Next() & 0xffff);
		int32_t y = ((int32_t)(Next() % (PH + 16)) - 8) * 0x10000 + (int32_t)(Next() & 0xffff);
		int32_t dx = (int32_t)(Next() % 0x60001) - 0x30000, dy = (int32_t)(Next() % 0x60001) - 0x30000;
		if(i % 64 < 2)
		{
			dx = (int32_t)Next();
			dy = (int32_t)Next();
		}
		if(i % 16 < 2)
			dy = 0; // along a row, as an unturned picture is read
		Begin();
		if(i % 512 < 2)
			Picture(); // another picture now and then
		if(smooth)
		{
			kBlitRowsPlain.sampleSmooth(gPlain.p, gN, &gPicture, x, y, dx, dy);
			fast->sampleSmooth(gFast.p, gN, &gPicture, x, y, dx, dy);
		}
		else
		{
			kBlitRowsPlain.sampleNearest(gPlain.p, gN, &gPicture, x, y, dx, dy);
			fast->sampleNearest(gFast.p, gN, &gPicture, x, y, dx, dy);
		}
		differ += !Same();
	}
	Report(fast->name, "the samples of a turned picture", differ);

	for(i = differ = 0; i < CASES; i++)
	{
		Begin();
		kBlitRowsPlain.overAlpha(gPlain.p, gRowA.p, gN);
		fast->overAlpha(gFast.p, gRowA.p, gN);
		differ += !Same();
	}
	Report(fast->name, "over, both alphas", differ);

	for(i = differ = 0; i < CASES; i++)
	{
		int inv = (int)(Next() % 0x101);
		Begin();
		kBlitRowsPlain.overAlphaLevel(gPlain.p, gRowA.p, gN, inv);
		fast->overAlphaLevel(gFast.p, gRowA.p, gN, inv);
		differ += !Same();
	}
	Report(fast->name, "over at a level, both alphas", differ);

	for(i = differ = 0; i < 2 * CASES; i++)
	{
		int ratio = (int)(Next() % 0x101);
		if(i % 16 < 2)
			ratio = i % 32 < 2 ? 0 : 0x100; // the ends
		Begin();
		if(i & 1)
		{
			kBlitRowsPlain.crossfadeToAlpha(gPlain.p, gRowA.p, gRowB.p, gN, ratio);
			fast->crossfadeToAlpha(gFast.p, gRowA.p, gRowB.p, gN, ratio);
		}
		else
		{
			kBlitRowsPlain.crossfadeTo(gPlain.p, gRowA.p, gRowB.p, gN, ratio);
			fast->crossfadeTo(gFast.p, gRowA.p, gRowB.p, gN, ratio);
		}
		differ += !Same();
	}
	Report(fast->name, "cross fade into a picture", differ);

	// the wipes: every width of the edge, the threshold anywhere from before the first gray to after the last
	for(i = differ = 0; i < 2 * CASES; i++)
	{
		int mode = (int)(Next() % 8), progress = (int)(Next() % 0x101), thr = ((1 << mode) + 1) * progress, inv = (int)(Next() % 0x101);
		Begin();
		Gray();
		if(i & 1)
		{
			kBlitRowsPlain.wipeTo(gPlain.p, gRowA.p, gGray, gN, thr, mode);
			fast->wipeTo(gFast.p, gRowA.p, gGray, gN, thr, mode);
		}
		else
		{
			kBlitRowsPlain.wipe(gPlain.p, gRowA.p, gGray, gN, thr, mode, inv);
			fast->wipe(gFast.p, gRowA.p, gGray, gN, thr, mode, inv);
		}
		differ += !Same();
	}
	Report(fast->name, "gray wipe", differ);

	for(i = differ = 0; i < CASES; i++)
	{
		int inv = (int)(Next() % 0x101);
		Begin();
		Gray();
		kBlitRowsPlain.masked(gPlain.p, gRowA.p, gGray, gN, inv);
		fast->masked(gFast.p, gRowA.p, gGray, gN, inv);
		differ += !Same();
	}
	Report(fast->name, "masked", differ);

	for(i = differ = 0; i < CASES; i++)
	{
		int param = (int)(Next() % 8), level = (int)(Next() % 0x101), base = 0x100 - ((1 << param) + 1) * level;
		Begin();
		Gray();
		kBlitRowsPlain.throughGray(gPlain.p, gRowA.p, gGray, gN, base, param);
		fast->throughGray(gFast.p, gRowA.p, gGray, gN, base, param);
		differ += !Same();
	}
	Report(fast->name, "through gray", differ);

	for(i = differ = 0; i < 2 * CASES; i++)
	{
		uint32_t colour = Next();
		if(i % 16 < 2)
			colour = i % 32 < 2 ? 0x00ffffffu : 0;
		Begin();
		Gray();
		if(i & 1)
		{
			kBlitRowsPlain.colourGrayAlpha(gPlain.p, gGray, gN, colour);
			fast->colourGrayAlpha(gFast.p, gGray, gN, colour);
		}
		else
		{
			kBlitRowsPlain.colourGray(gPlain.p, gGray, gN, colour);
			fast->colourGray(gFast.p, gGray, gN, colour);
		}
		differ += !Same();
	}
	Report(fast->name, "a colour through gray", differ);

	/* a row of a scaled picture: rows of every width, places that begin before the row and run past its end, steps
	 * in both directions; now and then a step so large that the places wrap */
	for(i = differ = 0; i < CASES; i++)
	{
		int w = 1 + (int)(Next() % MAXN);
		uint32_t x = (uint32_t)(((int32_t)(Next() % (uint32_t)(w + 16)) - 8) * 0x10000 + (int32_t)(Next() & 0xffff));
		uint32_t dx = (uint32_t)((int32_t)(Next() % 0x60001) - 0x30000);
		if(i % 64 < 2)
			dx = Next();
		if(i % 16 < 2)
			x &= 0xffff0000u; // on a pixel: the second one has no weight
		Begin();
		kBlitRowsPlain.scaleRow(gPlain.p, gN, gRowA.p, w, x, dx);
		fast->scaleRow(gFast.p, gN, gRowA.p, w, x, dx);
		differ += !Same();
	}
	Report(fast->name, "a row of a scaled picture", differ);

	for(i = differ = 0; i < CASES; i++)
	{
		int wa = (int)(Next() % 129);
		Begin();
		kBlitRowsPlain.mixRows(gPlain.p, gRowA.p, gRowB.p, gN, wa);
		fast->mixRows(gFast.p, gRowA.p, gRowB.p, gN, wa);
		differ += !Same();
	}
	Report(fast->name, "two rows mixed", differ);

	for(i = differ = 0; i < 3 * CASES; i++)
	{
		int bySource = (int)(Next() & 1), level;
		Begin();
		switch(i % 3)
		{
			case 0:
				kBlitRowsPlain.overlayFull(gPlain.p, gRowA.p, gN, bySource);
				fast->overlayFull(gFast.p, gRowA.p, gN, bySource);
				break;
			case 1:
				level = 1 + (int)(Next() % 0xff);
				kBlitRowsPlain.overlayLevel(gPlain.p, gRowA.p, gN, level, bySource);
				fast->overlayLevel(gFast.p, gRowA.p, gN, level, bySource);
				break;
			default:
				level = 1 + (int)(Next() % 0x180);
				kBlitRowsPlain.overlayAlpha(gPlain.p, gRowA.p, gN, level, bySource);
				fast->overlayAlpha(gFast.p, gRowA.p, gN, level, bySource);
				break;
		}
		differ += !Same();
	}
	Report(fast->name, "overlay and hard light", differ);

	for(i = differ = 0; i < 2 * CASES; i++)
	{
		int add[3], inv = (int)(Next() % 0x101), k;
		for(k = 0; k < 3; k++)
			add[k] = (int)(Next() % (i & 1 ? 0x100 : 0x200)); // the plain add takes more than a byte
		Begin();
		if(i & 1)
		{
			kBlitRowsPlain.tintKeep(gPlain.p, gRowA.p, gN, inv, add);
			fast->tintKeep(gFast.p, gRowA.p, gN, inv, add);
		}
		else
		{
			kBlitRowsPlain.addColour(gPlain.p, gRowA.p, gN, add);
			fast->addColour(gFast.p, gRowA.p, gN, add);
		}
		differ += !Same();
	}
	Report(fast->name, "a colour added", differ);

	for(i = differ = 0; i < CASES; i++)
	{
		uint32_t colour = Next();
		int l2 = (int)(Next() % 129);
		Begin();
		kBlitRowsPlain.xorTint(gPlain.p, gRowA.p, gN, colour, l2);
		fast->xorTint(gFast.p, gRowA.p, gN, colour, l2);
		differ += !Same();
	}
	Report(fast->name, "toward the picture XOR a colour", differ);

	for(i = differ = 0; i < CASES; i++)
	{
		uint16_t table[0x80 * 4];
		uint32_t colour = Next();
		int level = (int)(Next() % 0x101), k, c;
		if(i % 16 == 0)
			level = 0x100; // the one level whose last entry is held below 0x8000
		if(i % 32 == 1)
			colour = 0x00ffffffu;
		for(k = 0; k < 0x80; k++) // (as Blit_FilterKind2 fills it)
		{
			int v = (k + 1) * level;
			if(v == 0x8000)
				v = 0x7fff;
			for(c = 0; c < 3; c++)
				table[k * 4 + c] = (uint16_t)((((v * (int)((colour >> (c * 8)) & 0xff)) >> 16) << 1) & 0xffff);
			table[k * 4 + 3] = 0;
		}
		Begin();
		if(i % 16 == 0)
			for(k = 0; k < gN; k += 3)
				gRowA.p[k] |= 0x00ffffffu; // white: the last entry of the table
		kBlitRowsPlain.lumaTint(gPlain.p, gRowA.p, gN, colour, level, table);
		fast->lumaTint(gFast.p, gRowA.p, gN, colour, level, table);
		differ += !Same();
	}
	Report(fast->name, "the tint by luminance", differ);

	for(i = differ = 0; i < CASES; i++)
	{
		uint32_t colour = Next();
		int param = (int)(Next() % 8), level = (int)(Next() % 0x101), base = 0x100 - ((1 << param) + 1) * level;
		Begin();
		Gray();
		kBlitRowsPlain.tintGray(gPlain.p, gGray, gN, colour, base, param);
		fast->tintGray(gFast.p, gGray, gN, colour, base, param);
		differ += !Same();
	}
	Report(fast->name, "a tint through gray", differ);

	/* a row read through vectors: rows above, in and below a small picture, from columns before it to past its end;
	 * vectors of a few pixels mostly, some of none, some far outside; each of the three kinds at every level */
	for(i = differ = 0; i < CASES; i++)
	{
		int kind = (int)(Next() % 3), level = (int)(Next() % 0x100), k;
		int x = (int)(Next() % (PW + 5)) - 5, y = (int)(Next() % (PH + 6)) - 3;
		Begin();
		for(k = 0; k < MAXN; k++)
		{
			uint32_t r = Next(), far = Next() % 16 == 0 ? 0xffffu : 0x7fu, none = Next() % 8 == 0 ? 0u : 0xffffffffu;
			gRowA.p[k] = ((uint32_t)(uint16_t)((int)(r & far) - (int)(far >> 1)) | (uint32_t)(uint16_t)((int)((r >> 16) & far) - (int)(far >> 1)) << 16) & none;
			r = Next();
			gRowB.p[k] = (uint32_t)(uint16_t)((int)(r & far) - (int)(far >> 1)) | (uint32_t)(uint16_t)((int)((r >> 16) & far) - (int)(far >> 1)) << 16;
		}
		if(i % 512 == 0)
			Picture();
		kBlitRowsPlain.displace(gPlain.p, gN, &gPicture, x, y, gRowA.p, kind == 2 ? gRowB.p : NULL, kind, level);
		fast->displace(gFast.p, gN, &gPicture, x, y, gRowA.p, kind == 2 ? gRowB.p : NULL, kind, level);
		differ += !Same();
	}
	Report(fast->name, "a row through vectors", differ);

	// the end of the blur: every width of the window, with its divisor and shift, and any sums such a window can have
	for(i = differ = 0; i < CASES; i++)
	{
		static uint64_t sums[MAXN + 1];
		int n = 3 + 2 * (i % 255), shift = n < 0x40 ? 0 : (n < 0x80 ? 1 : 2), q = 0x10003 / n, off = (int)(Next() & 1), k, c;
		uint32_t most = (uint32_t)n * (0xffu >> shift) + 1;
		for(k = 0; k <= MAXN; k++)
			for(sums[k] = 0, c = 0; c < 4; c++)
				sums[k] |= (uint64_t)(i % 16 == 15 ? most - 1 : Next() % most) << (c * 16); // (now and then all of them full)
		Begin();
		kBlitRowsPlain.blurFinish(gPlain.p, sums + off, gN, q, shift);
		fast->blurFinish(gFast.p, sums + off, gN, q, shift);
		differ += !Same();
	}
	Report(fast->name, "the end of the blur", differ);

	// the blends of the later builds
#define LATER(what, setup, call) \
	for(i = differ = 0; i < CASES; i++) \
	{ \
		setup; \
		Begin(); \
		kBlitRowsPlain.call; \
		gSwap = 1; \
		fast->call; \
		gSwap = 0; \
		differ += !Same(); \
	} \
	Report(fast->name, what, differ)
	{
		int level, by, late;
		uint32_t colour;
		LATER("later tint", (level = (int)(Next() % 0x101), colour = i % 16 ? Next() & 0x00ffffffu : i % 32 ? 0x00ffffffu : 0), tintLater(OUT, gRowA.p, gN, colour, level));
		LATER("later overlay, full", by = (int)(Next() & 1), overlayFullLater(OUT, gRowA.p, gN, by));
		LATER("later overlay at a level", (level = 1 + (int)(Next() % 0xff), by = (int)(Next() & 1), late = (int)(Next() & 1)), overlayLevelLater(OUT, gRowA.p, gN, level, by, late));
		LATER("later overlay with alpha", (level = 1 + (int)(Next() % 0x100), by = (int)(Next() & 1)), overlayAlphaLater(OUT, gRowA.p, gN, level, by));
		LATER("later screen with alpha", level = 1 + (int)(Next() % 0x100), screenAlphaLater(OUT, gRowA.p, gN, level));
		LATER("later dim with alpha", level = (int)(Next() % 0x101), dimAlphaLater(OUT, gRowA.p, gN, level));
		LATER("later monochrome tint", (level = (int)(Next() % 0x101), colour = i % 16 ? Next() & 0x00ffffffu : i % 32 ? 0x00ffffffu : 0), lumaTintLater(OUT, gRowA.p, gN, colour, level));
		LATER("later over, whole numbers", level = i % 4 ? 1 + (int)(Next() % 0x100) : 0x100, overAlphaLater(OUT, gRowA.p, gN, level, 0));
		LATER("later over, pairs", level = i % 4 ? 1 + (int)(Next() % 0x100) : 0x100, overAlphaLater(OUT, gRowA.p, gN, level, 1));
		LATER("alpha into colour", late = (int)(Next() & 1), premultiply(OUT, gRowA.p, gN, late));
	}
#undef LATER
}

/* The loops that divide by an alpha, over every pair of alphas: source
 * and destination for the two "over" and the colour through gray, the
 * two sources at every ratio for the cross fade.  (A fast loop divides
 * in another way than the plain one; here no pair is left to chance.) */
static void TestEveryAlpha(const BlitRows_t* fast)
{
	enum
	{
		PAIRS = 0x10000
	};
	static uint32_t a[PAIRS], b[PAIRS], save[PAIRS], plain[PAIRS], quick[PAIRS];
	static uint8_t g[PAIRS];
	int i, k, differ = 0;
	for(i = 0; i < PAIRS; i++)
	{
		a[i] = (Next() & 0x00ffffffu) | (uint32_t)(i & 0xff) << 24;
		b[i] = (Next() & 0x00ffffffu) | (uint32_t)(i >> 8) << 24;
		save[i] = (Next() & 0x00ffffffu) | (uint32_t)(i >> 8) << 24;
		g[i] = (uint8_t)i;
	}
	memcpy(plain, save, sizeof plain);
	memcpy(quick, save, sizeof quick);
	kBlitRowsPlain.overAlpha(plain, a, PAIRS);
	fast->overAlpha(quick, a, PAIRS);
	differ += memcmp(plain, quick, sizeof plain) != 0;
	memcpy(plain, save, sizeof plain);
	memcpy(quick, save, sizeof quick);
	kBlitRowsPlain.colourGrayAlpha(plain, g, PAIRS, 0x00a1b2c3u);
	fast->colourGrayAlpha(quick, g, PAIRS, 0x00a1b2c3u);
	differ += memcmp(plain, quick, sizeof plain) != 0;
	for(k = 0; k <= 0x100; k++)
	{
		memcpy(plain, save, sizeof plain);
		memcpy(quick, save, sizeof quick);
		kBlitRowsPlain.overAlphaLevel(plain, a, PAIRS, k);
		fast->overAlphaLevel(quick, a, PAIRS, k);
		differ += memcmp(plain, quick, sizeof plain) != 0;
		kBlitRowsPlain.crossfadeToAlpha(plain, a, b, PAIRS, k);
		fast->crossfadeToAlpha(quick, a, b, PAIRS, k);
		differ += memcmp(plain, quick, sizeof plain) != 0;
		if(k > 0)
		{
			int pairs;
			for(pairs = 0; pairs < 2; pairs++)
			{
				memcpy(plain, save, sizeof plain);
				memcpy(quick, save, sizeof quick);
				kBlitRowsPlain.overAlphaLater(plain, a, PAIRS - 1, k, pairs); // (an odd row: its last pixel has the rule of its own)
				fast->overAlphaLater(quick, a, PAIRS - 1, k, pairs);
				differ += memcmp(plain, quick, sizeof plain) != 0;
			}
		}
	}
	Report(fast->name, "every pair of alphas", differ);
}

// the choice of the rows the blitters call (BlitRows_Choose)
static void TestChoice(void)
{
	int fast = kBlitRows.alphaCopy != kBlitRowsPlain.alphaCopy, avx2 = RunsAvx2();
	// what a choice without AVX2 gives: the build's fast rows, or the plain ones in a build that has none (BGI_NO_SIMD)
	const BlitRows_t* build = fast ? &kBlitRows : &kBlitRowsPlain;
	CHECK(BlitRows_Current() == &kBlitRows); // before any engine chose
	CHECK(BlitRows_Choose(0, "none") && BlitRows_Current() == &kBlitRowsPlain);
	CHECK(BlitRows_Choose(0, NULL) && BlitRows_Current() == build);
	CHECK(BlitRows_Choose(0, "") && BlitRows_Current() == build);
	// by name, in any case; rows that are not there are not chosen, and the widest are
	CHECK(BlitRows_Choose(0, "SSE2") == (fast && strcmp(kBlitRows.name, "SSE2") == 0) && BlitRows_Current() == build);
	CHECK(BlitRows_Choose(0, "neon") == (fast && strcmp(kBlitRows.name, "NEON") == 0) && BlitRows_Current() == build);
	CHECK(!BlitRows_Choose(0, "avx2") && BlitRows_Current() == build);
	CHECK(!BlitRows_Choose(avx2, "mmx") && BlitRows_Current() == (avx2 ? &kBlitRowsAvx2 : build));
	if(avx2)
	{
		CHECK(BlitRows_Choose(1, NULL) && BlitRows_Current() == &kBlitRowsAvx2 && strcmp(BlitRows_Current()->name, "AVX2") == 0);
		CHECK(BlitRows_Choose(1, "sse2") && BlitRows_Current() == build);
		CHECK(BlitRows_Choose(1, "Avx2") && BlitRows_Current() == &kBlitRowsAvx2);
	}
	else
		CHECK(kBlitRowsAvx2.name == NULL || !BlitRows_Choose(0, "avx2"));
	BlitRows_Choose(0, NULL);
}

// the test must see a fault: another level gives other rows
static void TestSees(void)
{
	int i, differ = 0;
	for(i = 0; i < 2000; i++)
	{
		Begin();
		kBlitRowsPlain.blendAlpha(gPlain.p, gRowA.p, gN, 0x80);
		kBlitRows.blendAlpha(gFast.p, gRowA.p, gN, 0x60);
		differ += !Same();
	}
	CHECK(differ > 1000);
}

// ---- `time` ------------------------------------------------------------------------------------

enum
{
	TW = 1920,
	TH = 1080,
	BAND = 6 // rows of a band: 11 520 pixels, 45 KB (the compositor's bands are about that)
};

static uint32_t *gTa, *gTb, *gTd, *gTsave;
static uint8_t* gTg; // a gray picture: a slope from left to right with some noise, as a wipe's pattern is
static const int gTadd[3] = {0x20, 0x30, 0x40};
static uint16_t gTtable[0x80 * 4]; // for the tint by luminance: colour 0xc0a060 at level 0x80
static uint32_t* gTv;              // a map of vectors: up to sixteen pixels each way
static uint64_t gTsums[TW];        // the sums of a blur over 17 pixels
static Bmp_t gTsrc; // gTa as a picture
static const BlitRows_t* gRows;

static double Now(void)
{
	struct timespec t;
	clock_gettime(CLOCK_MONOTONIC, &t);
	return (double)t.tv_sec * 1e3 + (double)t.tv_nsec / 1e6;
}

/* one pass over the source pictures.  `band` 0: onto a picture of the
 * same size, row for row (a blit between two large pictures).  Else onto
 * the same few rows again and again, as a band of the frame is painted:
 * the destination stays in the processor's cache and the sources stream
 * past, layer after layer. */
static void Pass(int which, int band)
{
	int y;
	for(y = 0; y < TH; y++)
	{
		uint32_t* d = gTd + (size_t)(band ? y % BAND : y) * TW;
		const uint32_t* a = gTa + (size_t)y * TW;
		const uint32_t* b = gTb + (size_t)y * TW;
		switch(which)
		{
			case 0: gRows->alphaCopy(d, a, TW); break;
			case 1: gRows->blendAlpha(d, a, TW, 0x80); break;
			case 2: gRows->blendPlain(d, a, TW, 0x40); break;
			case 3: gRows->crossfade(d, a, b, TW, 0x60, 0x100); break;
			case 4: gRows->addAlpha(d, a, TW, 0x100, 0); break;
			case 5: gRows->addPlain(d, a, TW, 0x80, 0); break;
			case 6: gRows->subAlpha(d, a, TW, 0x100); break;
			case 7: gRows->mulPlain(d, a, TW, 0x100); break;
			case 8: gRows->mulAlpha(d, a, TW, 0x100); break;
			case 9: gRows->screenPlain(d, a, TW, 0x100); break;
			case 10: gRows->screenAlpha(d, a, TW, 0x100); break;
			case 11: gRows->dim(d, a, TW, 0x80); break;
			case 12: gRows->dimAlpha(d, a, TW, 0x80); break;
			case 13: gRows->tint(d, a, TW, 0x00ffffffu, 0x80); break;
			case 14: gRows->blendOver(d, a, TW, 0x80); break;
			case 15: gRows->dimKeep(d, a, TW, 0x80); break;
			// a picture turned a little and made a little larger: most of its samples inside, some across the edges
			case 16: gRows->sampleSmooth(d, TW, &gTsrc, 0x400000 - y * 0x1000, y * 0xf000, 0xf000, 0x1000); break;
			case 17: gRows->sampleNearest(d, TW, &gTsrc, 0x400000 - y * 0x1000, y * 0xf000, 0xf000, 0x1000); break;
			case 18: gRows->overAlpha(d, a, TW); break;
			case 19: gRows->overAlphaLevel(d, a, TW, 0x80); break;
			case 20: gRows->crossfadeTo(d, a, b, TW, 0x60); break;
			case 21: gRows->crossfadeToAlpha(d, a, b, TW, 0x60); break;
			// half way through a wipe whose edge is 32 grays wide
			case 22: gRows->wipe(d, a, gTg + (size_t)y * TW, TW, 9 * 0x80, 3, 0x100); break;
			case 23: gRows->wipeTo(d, a, gTg + (size_t)y * TW, TW, 9 * 0x80, 3); break;
			case 24: gRows->masked(d, a, gTg + (size_t)y * TW, TW, 0x100); break;
			case 25: gRows->throughGray(d, a, gTg + (size_t)y * TW, TW, 0x100 - 9 * 0x80, 3); break;
			case 26: gRows->colourGray(d, gTg + (size_t)y * TW, TW, 0x00c04020u); break;
			case 27: gRows->colourGrayAlpha(d, gTg + (size_t)y * TW, TW, 0x00c04020u); break;
			case 28: gRows->scaleRow(d, TW, a, TW, 0x8000, 0xe38e); break; // a row made a ninth wider
			case 29: gRows->mixRows(d, a, b, TW, 0x50); break;
			case 30: gRows->overlayFull(d, a, TW, 0); break;
			case 31: gRows->overlayLevel(d, a, TW, 0x80, 0); break;
			case 32: gRows->overlayAlpha(d, a, TW, 0x100, 1); break;
			case 33: gRows->addColour(d, a, TW, gTadd); break;
			case 34: gRows->tintKeep(d, a, TW, 0x80, gTadd); break;
			case 35: gRows->xorTint(d, a, TW, 0x00ffffffu, 0x40); break;
			case 36: gRows->lumaTint(d, a, TW, 0x00c0a060u, 0x80, gTtable); break;
			case 37: gRows->tintGray(d, gTg + (size_t)y * TW, TW, 0x00c04020u, 0x100 - 9 * 0x80, 3); break;
			case 38: gRows->displace(d, TW, &gTsrc, 0, y, gTv + (size_t)y * TW, NULL, 1, 0x80); break;
			default: gRows->blurFinish(d, gTsums, TW, 0x10003 / 17, 0); break;
		}
	}
}

static double Best(int which, int band)
{
	double best = 1e9;
	int i;
	for(i = 0; i < 9; i++)
	{
		double t;
		memcpy(gTd, gTsave, (size_t)TW * TH * 4);
		t = Now();
		Pass(which, band);
		t = Now() - t;
		if(t < best)
			best = t;
	}
	return best;
}

static void Time(void)
{
	enum
	{
		LOOPS = 40
	};
	static const char* const kNames[LOOPS] = {"alpha copy", "blend with alpha", "blend without alpha", "cross fade", "add with alpha", "add without alpha",
		"subtract", "multiply without alpha", "multiply with alpha", "screen without alpha", "screen with alpha", "dim without alpha", "dim with alpha", "tint",
		"blend at a level", "dim, alpha kept", "turned, smooth", "turned, nearest", "over, both alphas", "the same at a level", "cross fade to",
		"the same with alpha", "gray wipe", "gray wipe to", "masked", "through gray", "colour through gray", "the same with alpha", "scaled row", "two rows mixed", "overlay",
		"overlay at a level", "hard light with alpha", "colour added", "tint, alpha kept", "toward XOR", "tint by luminance", "tint through gray", "through vectors", "the end of the blur"};
	const BlitRows_t* rows[3];
	size_t count = (size_t)TW * TH, i;
	int which, band, n = 0, r;
	rows[n++] = &kBlitRowsPlain;
	if(kBlitRows.alphaCopy != kBlitRowsPlain.alphaCopy)
		rows[n++] = &kBlitRows;
	if(RunsAvx2())
		rows[n++] = &kBlitRowsAvx2;
	gTa = malloc(count * 4);
	gTb = malloc(count * 4);
	gTd = malloc(count * 4);
	gTsave = malloc(count * 4);
	gTg = malloc(count);
	if(!gTa || !gTb || !gTd || !gTsave || !gTg)
		return;
	for(i = 0; i < count; i++)
		gTg[i] = (uint8_t)((i % TW) * 240 / TW + Next() % 16);
	gTv = malloc(count * 4);
	if(!gTv)
		return;
	for(i = 0; i < count; i++)
	{
		uint32_t r = Next();
		gTv[i] = (uint32_t)(uint16_t)((int)(r & 0x1ff) - 0x100) | (uint32_t)(uint16_t)((int)((r >> 9) & 0x1ff) - 0x100) << 16;
	}
	for(i = 0; i < TW; i++)
		gTsums[i] = ((uint64_t)Next() << 32 | Next()) & 0x0fff0fff0fff0fffull;
	for(i = 0; i < 0x80; i++)
	{
		static const int kColour[3] = {0x60, 0xa0, 0xc0};
		int c;
		for(c = 0; c < 3; c++)
			gTtable[i * 4 + c] = (uint16_t)(((((int)(i + 1) * 0x80 * kColour[c]) >> 16) << 1) & 0xffff);
	}
	gTsrc.pixels = (uint8_t*)(void*)gTa;
	gTsrc.pitch = TW * 4;
	gTsrc.w = TW;
	gTsrc.h = TH;
	gTsrc.mode = PM_ARGB32;
	gTsrc.bpp = 4;
	// a sprite's kind of picture: long runs of clear and of solid pixels, soft ones between
	for(i = 0; i < count;)
	{
		uint32_t kind = Next() % 10, run = Next() % 200 + 1;
		for(; run && i < count; run--, i++)
		{
			uint32_t v = Next(), w = Next();
			gTa[i] = kind < 4 ? v & 0x00ffffffu : kind < 9 ? v | 0xff000000u : v;
			gTb[i] = kind < 4 ? w & 0x00ffffffu : kind < 9 ? w | 0xff000000u : w;
			gTsave[i] = Next() | 0xff000000u;
		}
	}
	for(band = 0; band < 2; band++)
	{
		printf("%s, milliseconds:\n%-22s", band ? "the same pass onto a band of 6 rows" : "one 1920 x 1080 pass onto a picture", "");
		for(r = 0; r < n; r++)
			printf(" %8s", r ? rows[r]->name : "plain");
		printf("\n");
		for(which = 0; which < LOOPS; which++)
		{
			printf("%-22s", kNames[which]);
			for(r = 0; r < n; r++)
			{
				gRows = rows[r];
				printf(" %8.2f", Best(which, band));
			}
			printf("\n");
		}
	}
}

int main(int argc, char** argv)
{
	if(argc > 1 && strcmp(argv[1], "time") == 0)
	{
		Time();
		return 0;
	}
	Picture();
	TestRows(&kBlitRows);
	TestEveryAlpha(&kBlitRows);
	if(RunsAvx2())
	{
		TestRows(&kBlitRowsAvx2);
		TestEveryAlpha(&kBlitRowsAvx2);
	}
	TestChoice();
	TestSees();
	if(gFails)
	{
		printf("blitrows: %d checks failed\n", gFails);
		return 1;
	}
	printf("blitrows: all tests passed (%d rows a loop, fast rows: %s%s)\n", CASES, kBlitRows.name, RunsAvx2() ? " and AVX2" : "");
	return 0;
}
