/*
 * This file is part of OpenBGI (https://openbgi.net).
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * tests/blitgold.c - the blitters' pixels, byte for byte (src/gfx/blit*.c);
 *                    built as test_blitgold by `make test`
 *
 * The blitters repeat the original's arithmetic lane by lane, and a
 * faster way of writing a loop must give the same bytes.  This test
 * holds them to that: each case blits pictures of noise - every alpha,
 * runs of clear and of solid pixels, an odd size - and compares a sum of
 * the result with the one the plain lane-by-lane code gave when the test
 * was written.  `test_blitgold print` prints the table instead of
 * checking it (for a new case, or a blitter whose result is meant to
 * change).
 *
 * The cases: the alpha copy, the blend, the blend without alpha, the
 * add and the screen, each for every pair of 32-bit modes and a row of
 * levels; the rotating and scaling blit and its copy, with and without
 * smoothing, over transforms that leave the source on every side; the
 * subtract, the multiply and the tint; the cross fade into a third
 * picture; and the blits through a gray picture - the wipe, the wipe
 * into a picture, the rain screen's, the glyphs' colour and the
 * background's two; the scaled copy and the rotation, with and
 * without smoothing; the overlay and the hard light; the filters; the
 * displacement, the blur, the mosaic, the vertical scale and the skew.
 */
#include "bgi/gfx/bitmap.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "check.h"

enum
{
	W = 61,
	H = 37
};

static uint32_t gSeed;

static uint32_t Next(void)
{
	gSeed ^= gSeed << 13;
	gSeed ^= gSeed >> 17;
	gSeed ^= gSeed << 5;
	return gSeed;
}

/* noise with what the loops branch on: runs of clear pixels (alpha 0 and
 * 1), of solid ones (0xfe, 0xff), black ones, and everything between */
static void Noise(Bmp_t* b, uint32_t seed)
{
	int x, y, run = 0;
	uint32_t kind = 0;
	gSeed = seed * 2654435761u + 1;
	for(y = 0; y < b->h; y++)
		for(x = 0; x < b->w; x++)
		{
			uint32_t v = Next();
			if(run-- <= 0)
			{
				kind = Next() % 7;
				run = (int)(Next() % 9);
			}
			switch(kind)
			{
				case 0: v &= 0x00ffffffu; break;                    // clear
				case 1: v = (v & 0x00ffffffu) | 0x01000000u; break; // alpha 1: still clear to the blends
				case 2: v |= 0xff000000u; break;                    // solid
				case 3: v = (v & 0x00ffffffu) | 0xfe000000u; break;
				case 4: v &= 0xff000000u; break; // black
				default: break;
			}
			*(uint32_t*)(b->pixels + (size_t)y * (size_t)b->pitch + (size_t)x * 4) = v;
		}
}

static uint64_t Sum(const Bmp_t* b)
{
	uint64_t h = 1469598103934665603ull;
	int x, y;
	for(y = 0; y < b->h; y++)
		for(x = 0; x < b->w * 4; x++)
		{
			h ^= b->pixels[(size_t)y * (size_t)b->pitch + (size_t)x];
			h *= 1099511628211ull;
		}
	return h;
}

// the sums the lane-by-lane code gave, in the order the cases run
static const uint64_t kGold[] = {
#include "blitgold.inc"
};

static int gCase, gPrint;

static void Case(const char* name, const Bmp_t* dst)
{
	uint64_t sum = Sum(dst);
	if(gPrint)
		printf("\t0x%016llxull, // %s\n", (unsigned long long)sum, name);
	else if(gCase >= (int)(sizeof kGold / sizeof kGold[0]) || kGold[gCase] != sum)
	{
		printf("  FAIL case %d (%s): 0x%016llx\n", gCase, name, (unsigned long long)sum);
		gFails++;
	}
	gCase++;
}

static const int kModes[2] = {PM_RGB32, PM_ARGB32};
static const char* const kModeNames[2] = {"rgb", "argb"};

typedef void (*LevelBlit)(Bmp_t* dst, const Bmp_t* src, int level);

static void Levels(const char* what, LevelBlit blit, const int* levels, int count)
{
	char name[96];
	for(int dm = 0; dm < 2; dm++)
		for(int sm = 0; sm < 2; sm++)
			for(int i = 0; i < count; i++)
			{
				Bmp_t d, s;
				Bmp_Alloc(&d, W, H, kModes[dm]);
				Bmp_Alloc(&s, W, H, kModes[sm]);
				Noise(&d, 11 + (uint32_t)i);
				Noise(&s, 77 + (uint32_t)i * 3);
				blit(&d, &s, levels[i]);
				snprintf(name, sizeof name, "%s %s <- %s, level 0x%x", what, kModeNames[dm], kModeNames[sm], (unsigned)levels[i]);
				Case(name, &d);
				Bmp_Free(&d);
				Bmp_Free(&s);
			}
}

static void AlphaCopy(Bmp_t* dst, const Bmp_t* src, int level)
{
	(void)level;
	Blit_AlphaCopy(dst, src);
}

static void TestLevels(void)
{
	static const int kOne[1] = {0};
	static const int kBlend[7] = {1, 2, 0x3f, 0x80, 0x81, 0xfe, 0xff};
	static const int kAdd[8] = {1, 0x40, 0x7f, 0x80, 0xff, 0x100, 0x101, 0x1c0};
	Levels("alpha copy", AlphaCopy, kOne, 1);
	Levels("blend", Blit_Blend, kBlend, 7);
	Levels("over", Blit_Over, kBlend, 7);
	Levels("add", Blit_Add, kAdd, 8);
	Levels("screen", Blit_Fx06, kAdd, 8);
	Levels("dim", Blit_Dim, kBlend, 7);
}

// the transforms: where the source's centre goes, the turn and the two scales (16.16)
typedef struct Turn
{
	int32_t x, y, cx, cy, angle, sx, sy;
} Turn_t;

static const Turn_t kTurns[] = {
	{30 << 16, 18 << 16, 20 << 16, 12 << 16, 0, 0x10000, 0x10000},                       // a whole-pixel move: the plain copy
	{(30 << 16) + 0x4000, (18 << 16) + 0xc000, 20 << 16, 12 << 16, 0, 0x10000, 0x10000}, // a fraction of a pixel
	{30 << 16, 18 << 16, 20 << 16, 12 << 16, 0, 0x18000, 0x14000},                       // larger
	{30 << 16, 18 << 16, 20 << 16, 12 << 16, 0, 0x9000, 0xb000},                         // smaller: the source ends inside
	{28 << 16, 20 << 16, 20 << 16, 12 << 16, 17 << 16, 0x12000, 0x12000},                // turned
	{10 << 16, 30 << 16, 5 << 16, 30 << 16, 200 << 16, 0x20000, 0x8000},                 // turned far, stretched
	{-(3 << 16), -(2 << 16), 0, 0, 0, 0x10800, 0x10800},                                 // off the top left corner
	{(W - 2) << 16, (H - 2) << 16, 39 << 16, 22 << 16, 359 << 16, 0xffff, 0x10001},      // at the far corner
};

static void TestTurns(void)
{
	static const int kLevels[4] = {0, 1, 0x80, 0xff};
	char name[96];
	for(int copy = 0; copy < 2; copy++)
		for(int sm = 0; sm < 2; sm++)
			for(int smooth = 0; smooth < 2; smooth++)
				for(int t = 0; t < (int)(sizeof kTurns / sizeof kTurns[0]); t++)
					for(int l = 0; l < 4; l++)
					{
						const Turn_t* k = &kTurns[t];
						Bmp_t d, s;
						Bmp_Alloc(&d, W, H, copy ? kModes[sm] : PM_RGB32);
						Bmp_Alloc(&s, 40, 24, kModes[sm]);
						Noise(&d, 5 + (uint32_t)t);
						Noise(&s, 900 + (uint32_t)t * 7 + (uint32_t)l);
						if(copy)
							Blit_XformCopy(&d, k->x, k->y, &s, k->cx, k->cy, k->angle, k->sx, k->sy, kLevels[l], smooth);
						else
							Blit_Xform(&d, k->x, k->y, &s, k->cx, k->cy, k->angle, k->sx, k->sy, kLevels[l], smooth);
						snprintf(name, sizeof name, "%s <- %s, %s, turn %d, level 0x%x", copy ? "xform copy" : "xform", kModeNames[sm],
							smooth ? "smooth" : "nearest", t, (unsigned)kLevels[l]);
						Case(name, &d);
						Bmp_Free(&d);
						Bmp_Free(&s);
					}
}

static void TintColour(Bmp_t* dst, const Bmp_t* src, int level)
{
	Blit_Tint(dst, src, 0x00c04020u, level);
}

static void TintBlack(Bmp_t* dst, const Bmp_t* src, int level)
{
	Blit_Tint(dst, src, 0, level);
}

// the blits that got their fast rows later: after the others, so that the order of the sums stays
static void TestMore(void)
{
	static const int kAdd[8] = {1, 0x40, 0x7f, 0x80, 0xff, 0x100, 0x101, 0x1c0};
	static const int kTint[8] = {0, 1, 0x40, 0x80, 0xff, 0x100, 0x101, -1};
	Levels("subtract", Blit_Sub, kAdd, 8);
	Levels("multiply", Blit_Mul, kAdd, 8);
	Levels("tint", TintColour, kTint, 8);
	Levels("tint with black", TintBlack, kTint, 8);
}

// a gray picture with what the loops branch on: runs of 0, of 1, of 0xff, slopes, and everything between
static void NoiseGray(Bmp_t* b, uint32_t seed)
{
	int x, y, run = 0;
	uint32_t kind = 0;
	gSeed = seed * 2654435761u + 1;
	for(y = 0; y < b->h; y++)
		for(x = 0; x < b->w; x++)
		{
			uint32_t v = Next() & 0xff;
			if(run-- <= 0)
			{
				kind = Next() % 7;
				run = (int)(Next() % 9);
			}
			switch(kind)
			{
				case 0: v = 0; break;
				case 1: v = 1; break;
				case 2: v = 0xff; break;
				case 3: v = (uint32_t)(x * 4 + y) & 0xff; break; // a slope
				case 4: v = 0x80 + (v & 3); break;
				default: break;
			}
			b->pixels[(size_t)y * (size_t)b->pitch + (size_t)x] = (uint8_t)v;
		}
}

// the cross fade into a third picture, and the blits through a gray picture (the same remark about the order)
static void TestGray(void)
{
	static const int kRatios[7] = {0, 1, 0x40, 0x80, 0xc1, 0xff, 0x100};
	static const int kWipeModes[4] = {0, 1, 3, 5};
	static const int kProgress[5] = {1, 0x40, 0x80, 0xc0, 0xff};
	static const int kWipeLevels[3] = {0, 0x60, 0xff};
	static const int kMasked[4] = {0, 1, 0x80, 0xff};
	static const uint32_t kColours[3] = {0x00c04020u, 0x00ffffffu, 0};
	static const int kParams[8] = {0, 1, 3, 7, 8, 10, 15, 4};
	static const int kThrough[7] = {0, 1, 0x40, 0x80, 0xc0, 0xff, 0x100};
	char name[96];
	Bmp_t d, s, s2, g, big;
	Bmp_Alloc(&g, W, H, PM_GRAY8);
	Bmp_Alloc(&big, W + 9, H + 5, PM_GRAY8);
	for(int m = 0; m < 2; m++)
		for(int i = 0; i < 7; i++)
		{
			Bmp_Alloc(&d, W, H, kModes[m]);
			Bmp_Alloc(&s, W, H, kModes[m]);
			Bmp_Alloc(&s2, W, H, kModes[m]);
			Noise(&d, 3);
			Noise(&s, 300 + (uint32_t)i);
			Noise(&s2, 400 + (uint32_t)i * 5);
			Blit_CrossfadeTo(&d, &s, &s2, kRatios[i]);
			snprintf(name, sizeof name, "crossfade to, %s, ratio 0x%x", kModeNames[m], (unsigned)kRatios[i]);
			Case(name, &d);
			Bmp_Free(&d);
			Bmp_Free(&s);
			Bmp_Free(&s2);
		}
	Bmp_Alloc(&s, W, H, PM_ARGB32);
	for(int m = 0; m < 4; m++)
		for(int p = 0; p < 5; p++)
		{
			NoiseGray(&g, 50 + (uint32_t)(m * 5 + p));
			Noise(&s, 500 + (uint32_t)(m * 5 + p));
			for(int l = 0; l < 3; l++)
			{
				Bmp_Alloc(&d, W, H, PM_RGB32);
				Noise(&d, 21 + (uint32_t)l);
				Blit_GrayWipe(&d, &s, &g, kWipeModes[m], kProgress[p], kWipeLevels[l]);
				snprintf(name, sizeof name, "gray wipe, mode %d, progress 0x%x, level 0x%x", kWipeModes[m], (unsigned)kProgress[p], (unsigned)kWipeLevels[l]);
				Case(name, &d);
				Bmp_Free(&d);
			}
			Bmp_Alloc(&d, W, H, PM_ARGB32);
			Noise(&d, 24);
			Blit_GrayWipeTo(&d, &s, &g, kWipeModes[m], kProgress[p]);
			snprintf(name, sizeof name, "gray wipe to, mode %d, progress 0x%x", kWipeModes[m], (unsigned)kProgress[p]);
			Case(name, &d);
			Bmp_Free(&d);
		}
	for(int l = 0; l < 4; l++)
	{
		Bmp_Alloc(&d, W, H, PM_RGB32);
		Noise(&d, 31 + (uint32_t)l);
		NoiseGray(&g, 60 + (uint32_t)l);
		Noise(&s, 600 + (uint32_t)l);
		Blit_Masked(&d, &s, &g, kMasked[l]);
		snprintf(name, sizeof name, "masked, level 0x%x", (unsigned)kMasked[l]);
		Case(name, &d);
		Bmp_Free(&d);
	}
	Bmp_Free(&s);
	for(int m = 0; m < 2; m++)
		for(int c = 0; c < 3; c++)
		{
			Bmp_Alloc(&d, W, H, kModes[m]);
			Noise(&d, 41 + (uint32_t)c);
			NoiseGray(&g, 70 + (uint32_t)c);
			Blit_ColourThroughGray(&d, &g, kColours[c]);
			snprintf(name, sizeof name, "colour through gray, %s, colour %06x", kModeNames[m], (unsigned)kColours[c]);
			Case(name, &d);
			Bmp_Free(&d);
		}
	Bmp_Alloc(&s, W, H, PM_RGB32);
	for(int p = 0; p < 8; p++)
		for(int l = 0; l < 7; l++)
		{
			Bmp_Alloc(&d, W, H, PM_RGB32);
			Noise(&d, 51 + (uint32_t)l);
			Noise(&s, 700 + (uint32_t)(p * 7 + l));
			NoiseGray(&g, 80 + (uint32_t)(p * 7 + l));
			Blit_ThroughGray(&d, 0, 0, &s, &g, kParams[p], kThrough[l]);
			snprintf(name, sizeof name, "through gray, param %d, level 0x%x", kParams[p], (unsigned)kThrough[l]);
			Case(name, &d);
			if(p % 3 == 0)
			{
				NoiseGray(&big, 90 + (uint32_t)(p * 7 + l));
				Blit_ThroughGrayScreen(&d, 7 - p, l - 3, &s, &big, kParams[p] + (l & 1), kThrough[6 - l]);
				snprintf(name, sizeof name, "through gray screen, at %d %d, param %d, level 0x%x", 7 - p, l - 3, kParams[p] + (l & 1), (unsigned)kThrough[6 - l]);
				Case(name, &d);
			}
			Bmp_Free(&d);
		}
	Bmp_Free(&s);
	Bmp_Free(&g);
	Bmp_Free(&big);
}

static void Overlay(Bmp_t* dst, const Bmp_t* src, int level)
{
	Blit_Fx08(dst, src, level);
}

static void HardLight(Bmp_t* dst, const Bmp_t* src, int level)
{
	Blit_Fx09(dst, src, level);
}

// the scaled copies: where the source's corner goes, the size taken as the whole picture, and the two factors (16.16)
typedef struct Scaled
{
	int32_t ox, oy, fullW, fullH, sx, sy;
} Scaled_t;

static const Scaled_t kScaled[] = {
	{0, 0, 40 << 16, 24 << 16, 0x10000, 0x10000},                          // as it is
	{0, 0, 40 << 16, 24 << 16, 0x18000, 0x18000},                          // larger
	{0x4000, 0xc000, 40 << 16, 24 << 16, 0x12345, 0x1f000},                // larger, from a fraction of a pixel
	{0, 0, 40 << 16, 24 << 16, 0xc000, 0xa000},                            // smaller: the source ends inside, and the samples move half a pixel
	{-(5 << 16), 3 << 16, 30 << 16, 20 << 16, 0x30000, 0x10001},           // off the left edge
	{(7 << 16) + 0x8000, -(2 << 16), 61 << 16, 37 << 16, 0x10000, 0x8000}, // rows squeezed
	{0, 0, 2 << 16, 2 << 16, 0x200000, 0x200000},                          // four pixels over everything
};

// the scaled copy and the rotation, the overlay and the hard light, the filters (after the others, as before)
static void TestLater(void)
{
	static const int kLevels[9] = {1, 2, 0x3f, 0x80, 0x81, 0xfe, 0xff, 0x100, 0x140};
	static const int kFilter[6] = {0, 1, 0x7f, 0x80, 0xff, 0x100};
	static const uint32_t kColours[4] = {0x00c04020u, 0x00ffffffu, 0, 0x00010080u};
	char name[112];
	Bmp_t d, s, g;
	for(int sm = 0; sm < 2; sm++)
		for(int smooth = 0; smooth < 2; smooth++)
		{
			for(int t = 0; t < (int)(sizeof kScaled / sizeof kScaled[0]); t++)
			{
				const Scaled_t* k = &kScaled[t];
				Bmp_Alloc(&d, W, H, kModes[sm]);
				Bmp_Alloc(&s, 40, 24, kModes[sm]);
				Noise(&d, 5 + (uint32_t)t);
				Noise(&s, 1000 + (uint32_t)t * 3);
				Blit_Scale2(&d, &s, k->ox, k->oy, k->fullW, k->fullH, k->sx, k->sy, smooth);
				snprintf(name, sizeof name, "scaled copy, %s, %s, case %d", kModeNames[sm], smooth ? "smooth" : "nearest", t);
				Case(name, &d);
				Bmp_Free(&d);
				Bmp_Free(&s);
			}
			for(int t = 0; t < 8; t++)
			{
				Bmp_Alloc(&d, W, H, kModes[sm]);
				Bmp_Alloc(&s, 41, 25, kModes[sm]);
				Noise(&d, 6 + (uint32_t)t);
				Noise(&s, 1100 + (uint32_t)t * 3);
				Blit_Rotate(&d, &s, 0x8000 + t * 0x5000, (t * 50) << 16, (t * 6) << 16, (20 - t * 3) << 16, smooth);
				snprintf(name, sizeof name, "rotation, %s, %s, case %d", kModeNames[sm], smooth ? "smooth" : "nearest", t);
				Case(name, &d);
				Bmp_Free(&d);
				Bmp_Free(&s);
			}
		}
	// wider than one piece of the scaled copy's rows, larger and smaller
	for(int t = 0; t < 4; t++)
	{
		Bmp_Alloc(&d, 700, 23, PM_ARGB32);
		Bmp_Alloc(&s, t & 1 ? 900 : 300, 19, PM_ARGB32);
		Noise(&d, 7 + (uint32_t)t);
		Noise(&s, 1150 + (uint32_t)t);
		Blit_Scale2(&d, &s, t & 2 ? -(9 << 16) : 0x2800, t & 2 ? 0x18000 : 0, s.w << 16, s.h << 16, t & 1 ? 0xc800 : 0x25555, t & 1 ? 0x13000 : 0xe000, 1);
		snprintf(name, sizeof name, "scaled copy, wide, case %d", t);
		Case(name, &d);
		Bmp_Free(&d);
		Bmp_Free(&s);
	}
	Levels("overlay", Overlay, kLevels, 9);
	Levels("hard light", HardLight, kLevels, 9);
	Bmp_Alloc(&g, W, H, PM_GRAY8);
	for(int c = 0; c < 4; c++)
		for(int l = 0; l < 6; l++)
		{
			for(int m = 0; m < 2; m++)
				for(int kind = 0; kind < 5; kind++)
				{
					Bmp_Alloc(&d, W, H, kModes[m]);
					Bmp_Alloc(&s, W, H, kModes[m]);
					Noise(&d, 61 + (uint32_t)l);
					Noise(&s, 1200 + (uint32_t)(c * 6 + l));
					switch(kind)
					{
						case 0: Blit_FilterKind1(&d, &s, kColours[c], kFilter[l]); break;
						case 1: Blit_FilterKind2(&d, &s, kColours[c], kFilter[l]); break;
						case 2: Blit_FilterKind3(&d, &s, kColours[c], kFilter[l]); break;
						case 3: Blit_TintKeepAlpha(&d, &s, kColours[c], kFilter[l]); break;
						default: Blit_AddColour(&d, &s, kColours[c], kFilter[l]); break;
					}
					snprintf(name, sizeof name, "filter %d, %s, colour %06x, level 0x%x", kind, kModeNames[m], (unsigned)kColours[c], (unsigned)kFilter[l]);
					Case(name, &d);
					Bmp_Free(&d);
					Bmp_Free(&s);
				}
			Bmp_Alloc(&d, W, H, PM_RGB32);
			Noise(&d, 71 + (uint32_t)l);
			NoiseGray(&g, 1300 + (uint32_t)(c * 6 + l));
			Blit_TintByGray(&d, kColours[c], &g, (c * 2 + l) % 8, kFilter[l]);
			snprintf(name, sizeof name, "tint by gray, colour %06x, param %d, level 0x%x", (unsigned)kColours[c], (c * 2 + l) % 8, (unsigned)kFilter[l]);
			Case(name, &d);
			Bmp_Free(&d);
		}
	Bmp_Free(&g);
}

/* a map of vectors (two 12.4 numbers a pixel): mostly a few pixels' worth, some of them whole pixels, some none, some
 * far outside the picture */
static void NoiseVectors(Bmp_t* b, uint32_t seed)
{
	int x, y, run = 0;
	uint32_t kind = 0;
	gSeed = seed * 2654435761u + 1;
	for(y = 0; y < b->h; y++)
		for(x = 0; x < b->w; x++)
		{
			uint32_t v = Next();
			int dx = (int)(v & 0x1ff) - 0x100, dy = (int)((v >> 9) & 0x1ff) - 0x100;
			if(run-- <= 0)
			{
				kind = Next() % 8;
				run = (int)(Next() % 9);
			}
			switch(kind)
			{
				case 0: dx = dy = 0; break;
				case 1:
					dx &= ~15;
					dy &= ~15;
					break;
				case 2:
					dx = (int)(int16_t)(v >> 16); // anywhere
					dy = (int)(int16_t)(v >> 3);
					break;
				case 3: dy = 0; break;
				default: break;
			}
			*(uint32_t*)(b->pixels + (size_t)y * (size_t)b->pitch + (size_t)x * 4) = (uint32_t)(uint16_t)dx | (uint32_t)(uint16_t)dy << 16;
		}
}

// the displacement, the blur, the mosaic, the vertical scale and the skew (after the others, as before)
static void TestLast(void)
{
	static const int kLevels[6] = {0, 1, 0x55, 0x80, 0xff, 0x100};
	static const int kBlur[10] = {0, 1, 2, 31, 32, 63, 64, 100, 255, 256};
	static const int kBlock[4] = {1, 2, 7, 40};
	static const int kExtra[4] = {0, 1, 0x80, 0xff};
	static const int32_t kScales[5] = {0x10000, 0x18000, 0xc000, 0x12345, 0x40000};
	char name[112];
	Bmp_t d, s, v1, v2;
	Bmp_Alloc(&v1, W, H, PM_VECTOR);
	Bmp_Alloc(&v2, W, H, PM_VECTOR);
	for(int m = 0; m < 2; m++)
	{
		Bmp_Alloc(&s, W, H, kModes[m]);
		for(int two = 0; two < 2; two++)
			for(int smooth = 0; smooth < 2; smooth++)
				for(int l = 0; l < 6; l++)
				{
					Bmp_Alloc(&d, W, H, kModes[m]);
					Noise(&d, 81 + (uint32_t)l);
					Noise(&s, 1400 + (uint32_t)(two * 12 + smooth * 6 + l));
					NoiseVectors(&v1, 1500 + (uint32_t)(two * 12 + smooth * 6 + l));
					NoiseVectors(&v2, 1600 + (uint32_t)(two * 12 + smooth * 6 + l));
					Blit_Displace(&d, &s, &v1, two ? &v2 : NULL, kLevels[l], smooth);
					snprintf(name, sizeof name, "displace, %s, %s, %s, level 0x%x", kModeNames[m], two ? "two maps" : "one map", smooth ? "smooth" : "nearest", (unsigned)kLevels[l]);
					Case(name, &d);
					Bmp_Free(&d);
				}
		for(int type = 0; type < 2; type++)
			for(int l = 0; l < 10; l++)
			{
				Bmp_Alloc(&d, W, H, kModes[m]);
				Noise(&d, 91 + (uint32_t)l);
				Noise(&s, 1700 + (uint32_t)(type * 10 + l));
				Blit_Gradient(&d, &s, type, kBlur[l]);
				snprintf(name, sizeof name, "blur, %s, type %d, level %d", kModeNames[m], type, kBlur[l]);
				Case(name, &d);
				Bmp_Free(&d);
			}
		for(int b = 0; b < 4; b++)
			for(int e = 0; e < 4; e++)
			{
				Bmp_Alloc(&d, W, H, kModes[m]);
				Noise(&d, 101 + (uint32_t)e);
				Noise(&s, 1800 + (uint32_t)(b * 4 + e));
				Blit_Flip(&d, &s, kBlock[b], 0, kExtra[e]);
				snprintf(name, sizeof name, "mosaic, %s, blocks of %d, level 0x%x", kModeNames[m], kBlock[b] + 1, (unsigned)kExtra[e]);
				Case(name, &d);
				Bmp_Free(&d);
			}
		// the vertical scale: an even and an odd width, the source's centre on the destination's and beside it
		for(int k = 0; k < 5; k++)
			for(int at = 0; at < 4; at++)
			{
				Bmp_Alloc(&d, at & 1 ? 44 : 45, 30, kModes[m]);
				Noise(&d, 111 + (uint32_t)k);
				Noise(&s, 1900 + (uint32_t)(k * 4 + at));
				Blit_XformVscale(&d, (22 + (at & 2 ? 15 : 0)) << 16, (15 << 16) + (at & 2 ? 0x6000 : 0), &s, (W / 2) << 16, (H / 2) << 16, kScales[k]);
				snprintf(name, sizeof name, "vertical scale, %s, factor 0x%x, case %d", kModeNames[m], (unsigned)kScales[k], at);
				Case(name, &d);
				Bmp_Free(&d);
			}
		// the skew: a destination wider than the source by what the wave needs, as the sprite makes it, and two others
		for(int k = 0; k < 6; k++)
		{
			static const int32_t kAmount[6] = {0x4000, 0x10000, 0x800, 0x4000, 0x4000, 0};
			static const int kWider[6] = {16, 62, 2, 0, -9, 0};
			Bmp_Alloc(&d, W + kWider[k], H, kModes[m]);
			Noise(&d, 121 + (uint32_t)k);
			Noise(&s, 2000 + (uint32_t)k);
			Blit_Skew(&d, &s, 7 + k * 5, k * 3, kAmount[k]);
			snprintf(name, sizeof name, "skew, %s, case %d", kModeNames[m], k);
			Case(name, &d);
			Bmp_Free(&d);
		}
		Bmp_Free(&s);
	}
	// skews far wider than the destination: rows that begin and end outside it, and a source one pixel wide
	for(int k = 0; k < 4; k++)
	{
		Bmp_Alloc(&d, k == 3 ? 9 : W + 2, H, PM_ARGB32);
		Bmp_Alloc(&s, k == 3 ? 1 : W, H, PM_ARGB32);
		Noise(&d, 131 + (uint32_t)k);
		Noise(&s, 2100 + (uint32_t)k);
		Blit_Skew(&d, &s, 5 + k * 4, k, k == 3 ? 0x100000 : 0x40000 << k);
		snprintf(name, sizeof name, "skew, far, case %d", k);
		Case(name, &d);
		Bmp_Free(&d);
		Bmp_Free(&s);
	}
	// vertical scales whose rows end past the source, lie wholly to its right, and wholly to its left
	for(int k = 0; k < 3; k++)
	{
		static const int kAt[3] = {40, -100, 300};
		Bmp_Alloc(&d, 80, 30, PM_ARGB32);
		Bmp_Alloc(&s, W, H, PM_ARGB32);
		Noise(&d, 141 + (uint32_t)k);
		Noise(&s, 2200 + (uint32_t)k);
		Blit_XformVscale(&d, kAt[k] * 0x10000, 15 << 16, &s, (W / 2) << 16, (H / 2) << 16, 0x14000);
		snprintf(name, sizeof name, "vertical scale, far, case %d", k);
		Case(name, &d);
		Bmp_Free(&d);
		Bmp_Free(&s);
	}
	Bmp_Free(&v1);
	Bmp_Free(&v2);
}

// may the rows for AVX2 run here (as tests/blitrows.c asks)
static int RunsAvx2(void)
{
#if defined(__GNUC__) && (defined(__x86_64__) || defined(__i386__))
	return kBlitRowsAvx2.name != NULL && __builtin_cpu_supports("avx2");
#else
	return 0;
#endif
}

int main(int argc, char** argv)
{
	char with[64] = "";
	int kind;
	gPrint = argc > 1 && strcmp(argv[1], "print") == 0;
	if(gPrint)
		printf("// This file is part of OpenBGI (https://openbgi.net).\n// SPDX-License-Identifier: GPL-2.0-only\n//\n"
			   "// what the blitters draw, as a hash for each case: written by `test_blitgold print` (tests/blitgold.c)\n");
	// the same sums whatever rows the blitters call: the build's, the plain ones, and those for AVX2 where they run
	for(kind = 0; kind < (gPrint ? 1 : 3); kind++)
	{
		static const char* const kKinds[3] = {NULL, "none", "avx2"};
		if(kind == 2 && !RunsAvx2())
			continue;
		CHECK(BlitRows_Choose(kind == 2, kKinds[kind]));
		gCase = 0;
		TestLevels();
		TestTurns();
		TestMore();
		TestGray();
		TestLater();
		TestLast();
		if(gPrint)
			return 0;
		CHECK(gCase == (int)(sizeof kGold / sizeof kGold[0]));
		snprintf(with + strlen(with), sizeof with - strlen(with), "%s%s", with[0] ? ", " : "", BlitRows_Current()->name);
	}
	if(gFails)
	{
		printf("blitgold: %d checks failed\n", gFails);
		return 1;
	}
	printf("blitgold: all tests passed (%d cases; rows: %s)\n", gCase, with);
	return 0;
}
