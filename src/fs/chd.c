/*
 * This file is part of OpenBGI (https://openbgi.net).
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * chd.c - CHD files, for the volumes (src/include/bgi/vol.h): the container
 *         alone; not part of the original engine
 *
 * A CHD ("compressed hunks of data", MAME's format, written by its
 * chdman) keeps a disc in hunks of a fixed size, each compressed by
 * itself with the best of up to four codecs, so that any place of the
 * disc is read by unpacking one hunk.  This file hands iso.c and udf.c
 * the disc as the plain image they read: its data track in sectors of
 * 2048 bytes.
 *
 * What is read: version 5 of the format (chdman of 2012 on), compressed
 * or not, with
 *
 *   - the codecs of a CD - "cdlz" (LZMA), "cdzl" (deflate), "cdfl"
 *     (FLAC) - whose hunks are frames of 2448 bytes, the sector's 2352
 *     and 96 of subcode; the error correction a frame was stored without
 *     is made again, since the hunk's check value counts it;
 *   - the codecs of any other disc - "lzma", "zlib", "huff", "flac" - a
 *     DVD's ("createdvd") or a plain image's ("createhd", "createraw"),
 *     whose hunks are the image's bytes;
 *   - hunks kept as they are, and hunks that repeat an earlier one.
 *
 * Every hunk is checked against its CRC-16 when it is unpacked.
 *
 * A CD's tracks are in its metadata ("CHT2", "CHTR").  The image is the
 * disc's data tracks at their places: sector n of it is the frame of
 * logical block n, of which the 2048 bytes of user data are taken where
 * the track's mode keeps them; audio tracks are no part of it.  The file
 * system is looked for where a disc for a PC has it, in the first track
 * (iso.c: from sector 16 on).
 *
 * Not read: the versions before 5 (chdman rewrites them: "chdman copy"),
 * a CHD that needs its parent, the Zstandard codecs "zstd" and "cdzs"
 * (chdman uses them only when asked to), the codec "avhu" (laser discs),
 * GD-ROMs.  Chd_Open says which it is.
 */
#include "vol_internal.h"

#include "bgi/bytes.h"
#include "bgi/deflate.h"

#define TAG(a, b, c, d) (((uint32_t)(a) << 24) | ((uint32_t)(b) << 16) | ((uint32_t)(c) << 8) | (uint32_t)(d))

#define HEADER_V5       124u
#define MAP_ENTRY       12u         // bytes of a hunk's entry in the map as it is kept here: type, length (3), offset (6), CRC-16 (2)
#define HUNK_MAX        0x1000000u  // a hunk larger than 16 MB is taken for a damaged header (chdman's are 4 KB to 1 MB)
#define HUNKS_MAX       0x10000000u // .. and so are more hunks than this
#define META_MAX        4096u       // metadata entries looked at
#define TRACKS_MAX      99

#define CD_FRAME        2448u // a hunk's frame: the sector, then its subcode
#define CD_SECTOR       2352u
#define CD_SUBCODE      96u
#define SECTOR          2048u

// a hunk's type in the map: how its bytes are kept
enum
{
	HUNK_CODEC0 = 0, // .. 3: compressed with that codec of the header's
	HUNK_NONE = 4,   // as it is
	HUNK_SELF = 5,   // the same as another hunk (its number in `offset`)
	HUNK_PARENT = 6, // in the parent CHD
	// (7 .. 13 are forms of these in the compressed map only)
	HUNK_RAW = 14, // a CHD without compression: as it is, no check value
	HUNK_ZERO = 15 // .. and a hunk that was never written: zeros
};

#define CACHE_HUNKS 8 // unpacked hunks a reader keeps

// a data track of a CD
typedef struct ChdTrack
{
	uint32_t lba;     // the logical block of its first sector of data
	uint32_t frames;  // sectors of data
	uint32_t frame;   // the frame of that sector in the CHD
	uint32_t dataOff; // where a frame's 2048 bytes of user data start
} ChdTrack_t;

struct Chd
{
	int refs;
	uint32_t hunkBytes, hunkCount;
	uint64_t logical;  // bytes of all hunks' contents
	uint32_t codec[4]; // the codecs' tags, 0 where there is none
	uint8_t* map;      // MAP_ENTRY bytes for each hunk
	int cd;            // the hunks are a CD's frames
	ChdTrack_t* tracks;
	int trackCount;
	uint64_t imageSize; // bytes of the image handed out
};

// ---- bits, most significant first ------------------------------------------------------------------

typedef struct Bits
{
	const uint8_t* p;
	size_t n, at;
	uint64_t buf;
	int have;
} Bits_t;

static void Bits_Init(Bits_t* b, const uint8_t* p, size_t n)
{
	b->p = p;
	b->n = n;
	b->at = 0;
	b->buf = 0;
	b->have = 0;
}

// the next `n` bits (at most 32) without taking them; past the end they are zeros
static uint32_t Bits_Peek(Bits_t* b, int n)
{
	if(!n)
		return 0;
	while(b->have < n)
	{
		b->buf = (b->buf << 8) | (b->at < b->n ? b->p[b->at] : 0u);
		b->at++;
		b->have += 8;
	}
	return (uint32_t)((b->buf >> (b->have - n)) & (0xffffffffu >> (32 - n)));
}

static void Bits_Drop(Bits_t* b, int n)
{
	b->have -= n;
}

static uint32_t Bits_Read(Bits_t* b, int n)
{
	uint32_t v = Bits_Peek(b, n);
	Bits_Drop(b, n);
	return v;
}

// whether more bits were taken than there were
static int Bits_Over(const Bits_t* b)
{
	return b->at - (size_t)(b->have / 8) > b->n;
}

// the bytes taken so far, a started byte counted whole
static size_t Bits_Bytes(const Bits_t* b)
{
	return b->at - (size_t)(b->have / 8);
}

// ---- the format's Huffman codes --------------------------------------------------------------------

#define HUFF_CODES 256

/* a code of up to HUFF_CODES symbols and `maxBits` bits: the lengths, and
 * the table that gives, for the next maxBits bits, a symbol and its length
 * (symbol << 5 | length) */
typedef struct Huff
{
	int codes, maxBits;
	uint8_t len[HUFF_CODES];
	uint16_t* table; // 1 << maxBits entries, the caller's
} Huff_t;

/* the canonical codes of the lengths - the longest codes have the lowest
 * values - into the table; 0 when the lengths are no code */
static int Huff_Build(Huff_t* h)
{
	uint32_t histo[33], start = 0, code[HUFF_CODES];
	int i, len;
	memset(histo, 0, sizeof histo);
	for(i = 0; i < h->codes; i++)
	{
		if(h->len[i] > h->maxBits)
			return 0;
		histo[h->len[i]]++;
	}
	for(len = 32; len > 0; len--)
	{
		uint32_t next = (start + histo[len]) >> 1;
		if(len != 1 && next * 2 != start + histo[len])
			return 0;
		histo[len] = start;
		start = next;
	}
	for(i = 0; i < h->codes; i++)
		if(h->len[i])
			code[i] = histo[h->len[i]]++;
	memset(h->table, 0, sizeof(uint16_t) << h->maxBits);
	for(i = 0; i < h->codes; i++)
	{
		uint32_t at, end;
		if(!h->len[i])
			continue;
		at = code[i] << (h->maxBits - h->len[i]);
		end = (code[i] + 1) << (h->maxBits - h->len[i]);
		if(end > (1u << h->maxBits))
			return 0;
		for(; at < end; at++)
			h->table[at] = (uint16_t)((i << 5) | h->len[i]);
	}
	return 1;
}

static int Huff_Next(const Huff_t* h, Bits_t* b)
{
	uint16_t e = h->table[Bits_Peek(b, h->maxBits)];
	Bits_Drop(b, e & 0x1f);
	return e >> 5;
}

// the lengths as the hunk map has them: plain numbers, a 1 before a run
static int Huff_ReadRle(Huff_t* h, Bits_t* b)
{
	int bits = h->maxBits >= 16 ? 5 : h->maxBits >= 8 ? 4
													  : 3,
		i = 0;
	while(i < h->codes)
	{
		int len = (int)Bits_Read(b, bits);
		if(len != 1)
			h->len[i++] = (uint8_t)len;
		else
		{
			len = (int)Bits_Read(b, bits);
			if(len == 1)
				h->len[i++] = 1;
			else
			{
				int rep = (int)Bits_Read(b, bits) + 3;
				if(rep > h->codes - i)
					return 0;
				while(rep--)
					h->len[i++] = (uint8_t)len;
			}
		}
	}
	return !Bits_Over(b) && Huff_Build(h);
}

// the lengths as the "huff" codec has them: coded with a small code of their own
static int Huff_ReadCoded(Huff_t* h, Bits_t* b)
{
	uint16_t smallTable[64];
	Huff_t small;
	int start, count = 0, i, last = 0, rleBits = 0;
	uint32_t t;
	small.codes = 24;
	small.maxBits = 6;
	small.table = smallTable;
	small.len[0] = (uint8_t)Bits_Read(b, 3);
	start = (int)Bits_Read(b, 3) + 1;
	for(i = 1; i < 24; i++)
	{
		if(i < start || count == 7)
			small.len[i] = 0;
		else
		{
			count = (int)Bits_Read(b, 3);
			small.len[i] = (uint8_t)(count == 7 ? 0 : count);
		}
	}
	if(!Huff_Build(&small))
		return 0;
	for(t = (uint32_t)h->codes - 9; t; t >>= 1)
		rleBits++;
	for(i = 0; i < h->codes;)
	{
		int v = Huff_Next(&small, b);
		if(v)
			h->len[i++] = (uint8_t)(last = v - 1);
		else
		{
			int rep = (int)Bits_Read(b, 3) + 2;
			if(rep == 7 + 2)
				rep += (int)Bits_Read(b, rleBits);
			for(; rep && i < h->codes; rep--)
				h->len[i++] = (uint8_t)last;
		}
		if(Bits_Over(b))
			return 0;
	}
	return Huff_Build(h);
}

// ---- the check values ------------------------------------------------------------------------------

// CRC-16 as the format counts it (the polynomial 0x1021, begun at 0xffff)
static uint32_t Crc16(const uint8_t* d, size_t n)
{
	static uint16_t table[256];
	static int made;
	uint32_t crc = 0xffff;
	size_t i;
	if(!made)
	{
		uint32_t k, j;
		for(k = 0; k < 256; k++)
		{
			uint32_t c = k << 8;
			for(j = 0; j < 8; j++)
				c = (c & 0x8000) ? (c << 1) ^ 0x1021 : c << 1;
			table[k] = (uint16_t)c;
		}
		made = 1;
	}
	for(i = 0; i < n; i++)
		crc = ((crc << 8) ^ table[((crc >> 8) ^ d[i]) & 0xff]) & 0xffff;
	return crc;
}

// ---- a CD sector's error correction ----------------------------------------------------------------

static const uint8_t kSync[12] = {0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00};

/* The sync pattern and the P and Q parity of a sector of 2352 bytes made
 * again from the rest of it: a frame kept without them is whole again,
 * byte for byte.  The parity is two Reed-Solomon bytes over each of 86
 * columns of 24 bytes (P) and each of 52 diagonals of 43 bytes (Q, which
 * go through the sector's bytes in pairs) of the sector from its header
 * on; a mode 2 sector counts its header as zeros. */
static void Ecc_Fill(uint8_t* s)
{
	static uint8_t low[256], high[256];
	static int made;
	int major, minor, pass;
	if(!made)
	{
		int i;
		for(i = 0; i < 256; i++)
		{
			int j = (i << 1) ^ ((i & 0x80) ? 0x11d : 0);
			low[i] = (uint8_t)j;
			high[i ^ j] = (uint8_t)i;
		}
		made = 1;
	}
	memcpy(s, kSync, sizeof kSync);
	for(pass = 0; pass < 2; pass++)
	{ // the P parity, then the Q parity (which counts the P bytes)
		int majors = pass ? 52 : 86, minors = pass ? 43 : 24;
		uint8_t* out = s + (pass ? 0x8c8 : 0x81c);
		for(major = 0; major < majors; major++)
		{
			uint8_t a = 0, b = 0;
			for(minor = 0; minor < minors; minor++)
			{
				int at = pass ? ((major >> 1) * 86 + (major & 1) + minor * 88) % 2236 : major + minor * 86;
				uint8_t v = s[15] == 2 && at < 4 ? 0 : s[12 + at];
				a ^= v;
				b ^= v;
				a = low[a];
			}
			a = high[low[a] ^ b];
			out[major] = a;
			out[majors + major] = a ^ b;
		}
	}
}

// ---- LZMA ------------------------------------------------------------------------------------------

/* The LZMA stream of a hunk: the properties are the format's fixed ones
 * (lc 3, lp 0, pb 2), there is no header, and the dictionary is the hunk
 * itself. */
#define LZMA_LC     3
#define LZMA_PB     2
#define LZMA_STATES 12
#define LZMA_POS    (1 << LZMA_PB)
#define LZMA_INIT   1024

typedef struct LzmaLen
{
	uint16_t choice, choice2;
	uint16_t low[LZMA_POS][8], mid[LZMA_POS][8], high[256];
} LzmaLen_t;

typedef struct Lzma
{
	uint16_t isMatch[LZMA_STATES][LZMA_POS], isRep[LZMA_STATES], isRepG0[LZMA_STATES], isRepG1[LZMA_STATES], isRepG2[LZMA_STATES];
	uint16_t isRep0Long[LZMA_STATES][LZMA_POS];
	uint16_t slot[4][64], spec[128], align[16];
	LzmaLen_t matchLen, repLen;
	uint16_t lit[0x300 << LZMA_LC];
	// the range decoder
	const uint8_t* p;
	const uint8_t* end;
	uint32_t range, code;
	int over; // bytes taken past the end
} Lzma_t;

static int Lzma_Bit(Lzma_t* z, uint16_t* prob)
{
	uint32_t bound;
	if(z->range < (1u << 24))
	{
		z->range <<= 8;
		z->code = (z->code << 8) | (z->p < z->end ? *z->p++ : (z->over++, 0u));
	}
	bound = (z->range >> 11) * *prob;
	if(z->code < bound)
	{
		z->range = bound;
		*prob = (uint16_t)(*prob + ((2048 - *prob) >> 5));
		return 0;
	}
	z->range -= bound;
	z->code -= bound;
	*prob = (uint16_t)(*prob - (*prob >> 5));
	return 1;
}

static uint32_t Lzma_Direct(Lzma_t* z, int n)
{
	uint32_t r = 0;
	while(n--)
	{
		if(z->range < (1u << 24))
		{
			z->range <<= 8;
			z->code = (z->code << 8) | (z->p < z->end ? *z->p++ : (z->over++, 0u));
		}
		z->range >>= 1;
		if(z->code >= z->range)
		{
			z->code -= z->range;
			r = (r << 1) | 1;
		}
		else
			r <<= 1;
	}
	return r;
}

static uint32_t Lzma_Tree(Lzma_t* z, uint16_t* probs, int bits)
{
	uint32_t m = 1;
	int i;
	for(i = 0; i < bits; i++)
		m = (m << 1) | (uint32_t)Lzma_Bit(z, &probs[m]);
	return m - (1u << bits);
}

// (probs[base + m] for the tree's node m)
static uint32_t Lzma_TreeRev(Lzma_t* z, uint16_t* probs, int base, int bits)
{
	uint32_t m = 1, r = 0;
	int i;
	for(i = 0; i < bits; i++)
	{
		uint32_t b = (uint32_t)Lzma_Bit(z, &probs[base + (int)m]);
		m = (m << 1) | b;
		r |= b << i;
	}
	return r;
}

static uint32_t Lzma_Len(Lzma_t* z, LzmaLen_t* l, uint32_t posState)
{
	if(!Lzma_Bit(z, &l->choice))
		return Lzma_Tree(z, l->low[posState], 3);
	if(!Lzma_Bit(z, &l->choice2))
		return 8 + Lzma_Tree(z, l->mid[posState], 3);
	return 16 + Lzma_Tree(z, l->high, 8);
}

// `n` bytes from the stream; 1 when it gave them
static int Lzma_Decode(Lzma_t* z, const uint8_t* src, size_t srcLen, uint8_t* dst, size_t n)
{
	uint32_t state = 0, rep0 = 0, rep1 = 0, rep2 = 0, rep3 = 0;
	size_t out = 0, i;
	uint16_t* probs = (uint16_t*)z;
	if(srcLen < 5 || src[0] != 0)
		return 0;
	for(i = 0; i < offsetof(Lzma_t, p) / sizeof(uint16_t); i++)
		probs[i] = LZMA_INIT;
	z->p = src + 5;
	z->end = src + srcLen;
	z->range = 0xffffffffu;
	z->code = Be32(src + 1);
	z->over = 0;
	while(out < n)
	{
		uint32_t posState = (uint32_t)out & (LZMA_POS - 1), len;
		if(z->over)
			return 0;
		if(!Lzma_Bit(z, &z->isMatch[state][posState]))
		{ // a literal: in the context of the byte before, and after a match of the byte the match would have given
			uint16_t* lit = z->lit + 0x300u * ((out ? dst[out - 1] : 0u) >> (8 - LZMA_LC));
			uint32_t sym = 1;
			if(state < 7)
			{
				do
					sym = (sym << 1) | (uint32_t)Lzma_Bit(z, &lit[sym]);
				while(sym < 0x100);
			}
			else
			{
				uint32_t match, offs = 0x100;
				if(rep0 >= out)
					return 0;
				match = dst[out - rep0 - 1];
				do
				{
					uint32_t bit, b;
					match <<= 1;
					bit = match & offs;
					b = (uint32_t)Lzma_Bit(z, &lit[offs + bit + sym]);
					sym = (sym << 1) | b;
					offs &= b ? bit : ~bit;
				} while(sym < 0x100);
			}
			dst[out++] = (uint8_t)sym;
			state = state < 4 ? 0 : state < 10 ? state - 3
											   : state - 6;
			continue;
		}
		if(Lzma_Bit(z, &z->isRep[state]))
		{ // one of the four distances used last
			if(!Lzma_Bit(z, &z->isRepG0[state]))
			{
				if(!Lzma_Bit(z, &z->isRep0Long[state][posState]))
				{ // a single byte at the last distance
					if(rep0 >= out)
						return 0;
					dst[out] = dst[out - rep0 - 1];
					out++;
					state = state < 7 ? 9 : 11;
					continue;
				}
			}
			else
			{
				uint32_t dist;
				if(!Lzma_Bit(z, &z->isRepG1[state]))
					dist = rep1;
				else
				{
					if(!Lzma_Bit(z, &z->isRepG2[state]))
						dist = rep2;
					else
					{
						dist = rep3;
						rep3 = rep2;
					}
					rep2 = rep1;
				}
				rep1 = rep0;
				rep0 = dist;
			}
			len = Lzma_Len(z, &z->repLen, posState);
			state = state < 7 ? 8 : 11;
		}
		else
		{ // a new distance
			uint32_t slot;
			rep3 = rep2;
			rep2 = rep1;
			rep1 = rep0;
			len = Lzma_Len(z, &z->matchLen, posState);
			state = state < 7 ? 7 : 10;
			slot = Lzma_Tree(z, z->slot[len < 4 ? len : 3], 6);
			if(slot < 4)
				rep0 = slot;
			else
			{
				int bits = (int)(slot >> 1) - 1;
				rep0 = (2 | (slot & 1)) << bits;
				if(slot < 14)
					rep0 += Lzma_TreeRev(z, z->spec, (int)rep0 - (int)slot - 1, bits);
				else
				{
					rep0 += Lzma_Direct(z, bits - 4) << 4;
					rep0 += Lzma_TreeRev(z, z->align, 0, 4);
				}
			}
		}
		len += 2;
		if(rep0 >= out || len > n - out)
			return 0;
		for(; len; len--, out++)
			dst[out] = dst[out - rep0 - 1];
	}
	return !z->over;
}

// ---- FLAC ------------------------------------------------------------------------------------------

#define FLAC_BLOCK 4608 // samples of a frame at most (chdman's are 2048 at most)

/* the samples of one channel of a frame: `bps` bits each, `n` of them; 0
 * when the stream is none */
static int Flac_Subframe(Bits_t* b, int32_t* s, int n, int bps)
{
	int type, wasted = 0, order = 0, i;
	if(Bits_Read(b, 1))
		return 0;
	type = (int)Bits_Read(b, 6);
	if(Bits_Read(b, 1))
	{
		wasted = 1;
		while(!Bits_Read(b, 1))
			if(++wasted > 32 || Bits_Over(b))
				return 0;
		bps -= wasted;
	}
	if(bps < 1 || bps > 32)
		return 0;
#define SIGNED(v, bits) ((int32_t)((uint32_t)(v) << (32 - (bits))) >> (32 - (bits)))
	if(type == 0)
	{ // one value
		int32_t v = SIGNED(Bits_Read(b, bps), bps);
		for(i = 0; i < n; i++)
			s[i] = v;
	}
	else if(type == 1)
	{ // as they are
		for(i = 0; i < n; i++)
			s[i] = SIGNED(Bits_Read(b, bps), bps);
	}
	else if((type >= 8 && type <= 12) || type >= 32)
	{ // predicted: by a fixed polynomial of up to four samples, or by coefficients of its own
		int32_t coef[32];
		int shift = 0, method, partOrder, parts, p;
		order = type >= 32 ? type - 31 : type - 8;
		if(order > n)
			return 0;
		for(i = 0; i < order; i++)
			s[i] = SIGNED(Bits_Read(b, bps), bps);
		if(type >= 32)
		{
			int prec = (int)Bits_Read(b, 4) + 1;
			if(prec == 16)
				return 0;
			shift = (int)Bits_Read(b, 5);
			if(shift & 0x10)
				return 0; // (a negative shift: no encoder writes it)
			for(i = 0; i < order; i++)
				coef[i] = SIGNED(Bits_Read(b, prec), prec);
		}
		else
		{
			static const int32_t kFixed[5][4] = {{0, 0, 0, 0}, {1, 0, 0, 0}, {2, -1, 0, 0}, {3, -3, 1, 0}, {4, -6, 4, -1}};
			for(i = 0; i < order; i++)
				coef[i] = kFixed[order][i];
		}
		// the residual: Rice codes in partitions, each with its parameter
		method = (int)Bits_Read(b, 2);
		if(method > 1)
			return 0;
		partOrder = (int)Bits_Read(b, 4);
		parts = 1 << partOrder;
		if((n >> partOrder) << partOrder != n && partOrder)
			return 0;
		i = order;
		for(p = 0; p < parts; p++)
		{
			int count = (n >> partOrder) - (p ? 0 : order);
			int param = (int)Bits_Read(b, method ? 5 : 4);
			if(count < 0 || i + count > n)
				return 0;
			if(param == (method ? 31 : 15))
			{ // not coded
				int raw = (int)Bits_Read(b, 5);
				for(; count; count--, i++)
					s[i] = raw ? SIGNED(Bits_Read(b, raw), raw) : 0;
			}
			else
			{
				for(; count; count--, i++)
				{
					uint32_t q = 0, v;
					while(!Bits_Read(b, 1))
						if(++q > 0x100000 || Bits_Over(b))
							return 0;
					v = (q << param) | Bits_Read(b, param);
					s[i] = (int32_t)(v >> 1) ^ -(int32_t)(v & 1);
				}
			}
			if(Bits_Over(b))
				return 0;
		}
		for(i = order; i < n; i++)
		{
			int64_t sum = 0;
			int j;
			for(j = 0; j < order; j++)
				sum += (int64_t)coef[j] * s[i - 1 - j];
			s[i] += (int32_t)(sum >> shift);
		}
	}
	else
		return 0;
#undef SIGNED
	if(wasted)
		for(i = 0; i < n; i++)
			s[i] = (int32_t)((uint32_t)s[i] << wasted);
	return !Bits_Over(b);
}

/* FLAC frames of 16-bit stereo, as the format's codecs write them
 * (without the stream's header), into `samples` pairs of two bytes each -
 * the high byte first when `bigEndian`.  The bytes of the stream the
 * frames took, 0 when it is none.  `work` has room for two channels of
 * FLAC_BLOCK samples. */
static size_t Flac_Decode(const uint8_t* src, size_t srcLen, uint8_t* dst, size_t samples, int bigEndian, int32_t* work)
{
	static const int kBlock[16] = {0, 192, 576, 1152, 2304, 4608, 0, 0, 256, 512, 1024, 2048, 4096, 8192, 16384, 32768};
	static const int kBps[8] = {16, 8, 12, 0, 16, 20, 24, 0};
	size_t at = 0, done = 0;
	while(done < samples)
	{
		Bits_t b;
		int blockCode, rateCode, chan, bps, n, i, lead;
		int32_t *l = work, *r = work + FLAC_BLOCK;
		if(at + 6 > srcLen || src[at] != 0xff || (src[at + 1] & 0xfe) != 0xf8)
			return 0;
		Bits_Init(&b, src + at, srcLen - at);
		Bits_Read(&b, 16);
		blockCode = (int)Bits_Read(&b, 4);
		rateCode = (int)Bits_Read(&b, 4);
		chan = (int)Bits_Read(&b, 4);
		bps = kBps[Bits_Read(&b, 3)];
		Bits_Read(&b, 1);
		// the frame's number, coded as UTF-8 codes a character
		lead = (int)Bits_Read(&b, 8);
		for(i = 0x80; lead & i; i >>= 1)
			if(i != 0x80)
				Bits_Read(&b, 8);
		if(lead >= 0x80 && lead < 0xc0)
			return 0;
		n = blockCode == 6 ? (int)Bits_Read(&b, 8) + 1 : blockCode == 7 ? (int)Bits_Read(&b, 16) + 1
																		: kBlock[blockCode];
		if(rateCode == 12)
			Bits_Read(&b, 8);
		else if(rateCode == 13 || rateCode == 14)
			Bits_Read(&b, 16);
		Bits_Read(&b, 8); // (the header's check value)
		if(n < 1 || n > FLAC_BLOCK || (size_t)n > samples - done || bps != 16 || (chan != 1 && chan != 8 && chan != 9 && chan != 10))
			return 0;
		// two channels: as they are, or one of them the difference of both
		if(!Flac_Subframe(&b, l, n, bps + (chan == 9)) || !Flac_Subframe(&b, r, n, bps + (chan == 8 || chan == 10)))
			return 0;
		for(i = 0; i < n; i++)
		{
			int32_t x = l[i], y = r[i];
			uint8_t* out = dst + (done + (size_t)i) * 4;
			if(chan == 8)
				y = x - y;
			else if(chan == 9)
				x += y;
			else if(chan == 10)
			{
				int32_t mid = (int32_t)((uint32_t)x << 1) | (y & 1);
				x = (mid + y) >> 1;
				y = (mid - y) >> 1;
			}
			out[bigEndian ? 1 : 0] = (uint8_t)x;
			out[bigEndian ? 0 : 1] = (uint8_t)((uint32_t)x >> 8);
			out[bigEndian ? 3 : 2] = (uint8_t)y;
			out[bigEndian ? 2 : 3] = (uint8_t)((uint32_t)y >> 8);
		}
		at += ((Bits_Bytes(&b) * 8 - (size_t)(b.have % 8)) + 7) / 8 + 2; // to the next byte, then the frame's check value
		if(at > srcLen)
			return 0;
		done += (size_t)n;
	}
	return at;
}

// ---- the readers of a hunk -------------------------------------------------------------------------

struct ChdReader
{
	Chd_t* c;
	OpenBGI_t* o;
	HostFile_t* f; // its own stream of the file
	uint8_t* hunk[CACHE_HUNKS];
	uint32_t hunkNo[CACHE_HUNKS]; // the hunk each holds, ~0 for none
	uint32_t used[CACHE_HUNKS];   // when it was read last
	uint32_t clock;
	uint8_t* packed; // a hunk as the file has it
	uint8_t* work;   // a CD's hunk before its frames are put together
	Lzma_t* lzma;
	int32_t* flac;
	uint16_t* huff;
};

static int ReadAt(ChdReader_t* r, uint64_t off, void* buf, size_t n)
{
	return Host_FileSeek(r->o, r->f, off) && Host_FileRead(r->o, r->f, buf, (uint32_t)n) == n;
}

// a raw deflate stream that gives exactly `n` bytes
static int Inflate(const uint8_t* src, size_t srcLen, uint8_t* dst, size_t n)
{
	size_t got = 0;
	uint8_t* d = Deflate_InflateRaw(src, srcLen, n, &got);
	int ok = d && got == n;
	if(ok)
		memcpy(dst, d, n);
	free(d);
	return ok;
}

// the bytes of one of the plain codecs `tag` ('lzma', 'zlib', 'huff', 'flac')
static int Unpack(ChdReader_t* r, uint32_t tag, const uint8_t* src, size_t srcLen, uint8_t* dst, size_t n)
{
	switch(tag)
	{
		case TAG('z', 'l', 'i', 'b'): return Inflate(src, srcLen, dst, n);
		case TAG('l', 'z', 'm', 'a'):
			if(!r->lzma && !(r->lzma = (Lzma_t*)malloc(sizeof *r->lzma)))
				return 0;
			return Lzma_Decode(r->lzma, src, srcLen, dst, n);
		case TAG('h', 'u', 'f', 'f'):
		{
			Huff_t h;
			Bits_t b;
			size_t i;
			if(!r->huff && !(r->huff = (uint16_t*)malloc(sizeof(uint16_t) << 16)))
				return 0;
			h.codes = 256;
			h.maxBits = 16;
			h.table = r->huff;
			Bits_Init(&b, src, srcLen);
			if(!Huff_ReadCoded(&h, &b))
				return 0;
			for(i = 0; i < n; i++)
				dst[i] = (uint8_t)Huff_Next(&h, &b);
			return !Bits_Over(&b);
		}
		case TAG('f', 'l', 'a', 'c'):
			if(srcLen < 1 || (src[0] != 'L' && src[0] != 'B') || (n & 3))
				return 0;
			if(!r->flac && !(r->flac = (int32_t*)malloc(2 * FLAC_BLOCK * sizeof(int32_t))))
				return 0;
			return Flac_Decode(src + 1, srcLen - 1, dst, n / 4, src[0] == 'B', r->flac) != 0;
		default: return 0;
	}
}

/* a CD's hunk: the sectors of all its frames packed together by the
 * codec's first part, their subcode by its second, the frames put
 * together from both */
static int UnpackCd(ChdReader_t* r, uint32_t tag, const uint8_t* src, size_t srcLen, uint8_t* dst, size_t n)
{
	size_t frames = n / CD_FRAME, sectors = frames * CD_SECTOR, sub = frames * CD_SUBCODE, i;
	const uint8_t* ecc = NULL;
	if(!r->work && !(r->work = (uint8_t*)malloc(sectors + sub)))
		return 0;
	if(tag == TAG('c', 'd', 'f', 'l'))
	{ // FLAC frames, then the subcode deflated
		size_t used;
		if(!r->flac && !(r->flac = (int32_t*)malloc(2 * FLAC_BLOCK * sizeof(int32_t))))
			return 0;
		used = Flac_Decode(src, srcLen, r->work, sectors / 4, 1, r->flac);
		if(!used || !Inflate(src + used, srcLen - used, r->work + sectors, sub))
			return 0;
	}
	else
	{ // a bit for each frame kept without its error correction, the length of the first part, the two parts
		size_t eccBytes = (frames + 7) / 8, lenBytes = n < 65536 ? 2 : 3, head = eccBytes + lenBytes, baseLen;
		uint32_t base = tag == TAG('c', 'd', 'l', 'z') ? TAG('l', 'z', 'm', 'a') : TAG('z', 'l', 'i', 'b');
		if(srcLen < head)
			return 0;
		baseLen = lenBytes == 2 ? Be16(src + eccBytes) : ((size_t)Be16(src + eccBytes) << 8) | src[eccBytes + 2];
		if(baseLen > srcLen - head)
			return 0;
		if(!Unpack(r, base, src + head, baseLen, r->work, sectors))
			return 0;
		if(!Inflate(src + head + baseLen, srcLen - head - baseLen, r->work + sectors, sub))
			return 0;
		ecc = src;
	}
	for(i = 0; i < frames; i++)
	{
		uint8_t* frame = dst + i * CD_FRAME;
		memcpy(frame, r->work + i * CD_SECTOR, CD_SECTOR);
		memcpy(frame + CD_SECTOR, r->work + sectors + i * CD_SUBCODE, CD_SUBCODE);
		if(ecc && (ecc[i / 8] & (1u << (i % 8))))
			Ecc_Fill(frame);
	}
	return 1;
}

static int IsCdCodec(uint32_t tag)
{
	return tag == TAG('c', 'd', 'l', 'z') || tag == TAG('c', 'd', 'z', 'l') || tag == TAG('c', 'd', 'f', 'l');
}

static int IsCodec(uint32_t tag)
{
	return tag == TAG('l', 'z', 'm', 'a') || tag == TAG('z', 'l', 'i', 'b') || tag == TAG('h', 'u', 'f', 'f') || tag == TAG('f', 'l', 'a', 'c');
}

// hunk `no` into `dst`; 1 when it was read and is what its check value says
static int ReadHunk(ChdReader_t* r, uint32_t no, uint8_t* dst, int depth)
{
	const Chd_t* c = r->c;
	const uint8_t* m = c->map + (size_t)no * MAP_ENTRY;
	uint32_t length = ((uint32_t)m[1] << 16) | ((uint32_t)m[2] << 8) | m[3];
	uint64_t offset = ((uint64_t)Be16(m + 4) << 32) | Be32(m + 6);
	switch(m[0])
	{
		case HUNK_CODEC0:
		case HUNK_CODEC0 + 1:
		case HUNK_CODEC0 + 2:
		case HUNK_CODEC0 + 3:
		{
			uint32_t tag = c->codec[m[0]];
			if(length > c->hunkBytes || !ReadAt(r, offset, r->packed, length))
				return 0;
			if(!(IsCdCodec(tag) ? UnpackCd(r, tag, r->packed, length, dst, c->hunkBytes) : Unpack(r, tag, r->packed, length, dst, c->hunkBytes)))
				return 0;
			return Crc16(dst, c->hunkBytes) == Be16(m + 10);
		}
		case HUNK_NONE: return ReadAt(r, offset, dst, c->hunkBytes) && Crc16(dst, c->hunkBytes) == Be16(m + 10);
		case HUNK_SELF: return offset < c->hunkCount && depth < 4 && ReadHunk(r, (uint32_t)offset, dst, depth + 1);
		case HUNK_RAW: return ReadAt(r, offset, dst, c->hunkBytes);
		case HUNK_ZERO:
			memset(dst, 0, c->hunkBytes);
			return 1;
		default: return 0;
	}
}

// hunk `no` unpacked, the reader's until its next call; NULL when it cannot be read
static const uint8_t* Hunk(ChdReader_t* r, uint32_t no)
{
	int i, pick = 0;
	if(no >= r->c->hunkCount)
		return NULL;
	r->clock++;
	for(i = 0; i < CACHE_HUNKS; i++)
	{
		if(r->hunk[i] && r->hunkNo[i] == no)
		{
			r->used[i] = r->clock;
			return r->hunk[i];
		}
		if(!r->hunk[i] || r->hunkNo[i] == 0xffffffffu)
			pick = -1 - i; // a free place
		else if(pick >= 0 && r->used[i] < r->used[pick])
			pick = i;
	}
	if(pick < 0)
		pick = -1 - pick;
	if(!r->hunk[pick] && !(r->hunk[pick] = (uint8_t*)malloc(r->c->hunkBytes)))
		return NULL;
	r->hunkNo[pick] = 0xffffffffu;
	if(!ReadHunk(r, no, r->hunk[pick], 0))
		return NULL;
	r->hunkNo[pick] = no;
	r->used[pick] = r->clock;
	return r->hunk[pick];
}

// `n` of the hunks' bytes at `off`
static int ReadLogical(ChdReader_t* r, uint64_t off, uint8_t* buf, size_t n)
{
	const Chd_t* c = r->c;
	if(off > c->logical || n > c->logical - off)
		return 0;
	while(n)
	{
		uint32_t in = (uint32_t)(off % c->hunkBytes);
		size_t take = c->hunkBytes - in < n ? c->hunkBytes - in : n;
		const uint8_t* h = Hunk(r, (uint32_t)(off / c->hunkBytes));
		if(!h)
			return 0;
		memcpy(buf, h + in, take);
		buf += take;
		off += take;
		n -= take;
	}
	return 1;
}

int ChdReader_Read(ChdReader_t* r, uint64_t off, void* buf, size_t n)
{
	const Chd_t* c = r->c;
	uint8_t* out = (uint8_t*)buf;
	if(off > c->imageSize || n > c->imageSize - off)
		return 0;
	if(!c->cd)
		return ReadLogical(r, off, out, n);
	while(n)
	{ // sector by sector: each is in its frame
		uint64_t lba = off / SECTOR;
		uint32_t in = (uint32_t)(off % SECTOR);
		size_t take = SECTOR - in < n ? SECTOR - in : n;
		int t;
		for(t = 0; t < c->trackCount; t++)
			if(lba >= c->tracks[t].lba && lba - c->tracks[t].lba < c->tracks[t].frames)
				break;
		if(t == c->trackCount)
			return 0; // (between the data tracks: no data)
		if(!ReadLogical(r, (uint64_t)(c->tracks[t].frame + (lba - c->tracks[t].lba)) * CD_FRAME + c->tracks[t].dataOff + in, out, take))
			return 0;
		out += take;
		off += take;
		n -= take;
	}
	return 1;
}

ChdReader_t* ChdReader_New(Chd_t* c, OpenBGI_t* o, HostFile_t* f)
{
	ChdReader_t* r = f ? (ChdReader_t*)calloc(1, sizeof *r) : NULL;
	if(r)
		r->packed = (uint8_t*)malloc(c->hunkBytes);
	if(!r || !r->packed)
	{
		free(r);
		Host_FileClose(o, f);
		return NULL;
	}
	r->c = c;
	r->o = o;
	r->f = f;
	c->refs++;
	return r;
}

void ChdReader_Free(ChdReader_t* r)
{
	int i;
	if(!r)
		return;
	for(i = 0; i < CACHE_HUNKS; i++)
		free(r->hunk[i]);
	free(r->packed);
	free(r->work);
	free(r->lzma);
	free(r->flac);
	free(r->huff);
	Host_FileClose(r->o, r->f);
	Chd_Release(r->c);
	free(r);
}

// ---- opening ---------------------------------------------------------------------------------------

static void PutEntry(uint8_t* m, int type, uint32_t length, uint64_t offset, uint32_t crc)
{
	m[0] = (uint8_t)type;
	m[1] = (uint8_t)(length >> 16), m[2] = (uint8_t)(length >> 8), m[3] = (uint8_t)length;
	m[4] = (uint8_t)(offset >> 40), m[5] = (uint8_t)(offset >> 32);
	PutBe32(m + 6, (uint32_t)offset);
	m[10] = (uint8_t)(crc >> 8), m[11] = (uint8_t)crc;
}

/* The map of a compressed CHD: the hunks' types as Huffman codes with
 * runs, then for each hunk what its type needs - a length and a check
 * value, or the hunk it repeats. */
static int ReadMap(Chd_t* c, const VolIn_t* in, uint64_t mapOff, uint32_t unitBytes, uint64_t fileSize)
{
	uint8_t head[16], *packed;
	uint16_t table[256];
	Huff_t h;
	Bits_t b;
	uint32_t len, i, lastSelf = 0, rep = 0;
	uint64_t at, lastParent = 0;
	int lengthBits, selfBits, parentBits, last = 0, ok;
	if(mapOff > fileSize || fileSize - mapOff < 16 || !VolIn_ReadAt(in, mapOff, head, 16))
		return 0;
	len = Be32(head);
	at = ((uint64_t)Be16(head + 4) << 32) | Be32(head + 6);
	lengthBits = head[12];
	selfBits = head[13];
	parentBits = head[14];
	if(len > fileSize - mapOff - 16 || len > 0x40000000u || lengthBits > 32 || selfBits > 32 || parentBits > 32)
		return 0;
	packed = (uint8_t*)malloc(len ? len : 1);
	if(!packed || !VolIn_ReadAt(in, mapOff + 16, packed, len))
	{
		free(packed);
		return 0;
	}
	Bits_Init(&b, packed, len);
	h.codes = 16;
	h.maxBits = 8;
	h.table = table;
	ok = Huff_ReadRle(&h, &b);
	for(i = 0; ok && i < c->hunkCount; i++)
	{
		if(rep)
			rep--;
		else
		{
			int v = Huff_Next(&h, &b);
			if(v == 7) // a short run of the type before
				rep = 2 + (uint32_t)Huff_Next(&h, &b);
			else if(v == 8)
			{ // a long one
				rep = 2 + 16 + ((uint32_t)Huff_Next(&h, &b) << 4);
				rep += (uint32_t)Huff_Next(&h, &b);
			}
			else
				last = v;
		}
		c->map[(size_t)i * MAP_ENTRY] = (uint8_t)last;
	}
	for(i = 0; ok && i < c->hunkCount; i++)
	{
		uint8_t* m = c->map + (size_t)i * MAP_ENTRY;
		uint32_t length = 0, crc = 0;
		uint64_t offset = at;
		int type = m[0];
		switch(type)
		{
			case 0:
			case 1:
			case 2:
			case 3:
				length = Bits_Read(&b, lengthBits);
				at += length;
				crc = Bits_Read(&b, 16);
				break;
			case HUNK_NONE:
				length = c->hunkBytes;
				at += length;
				crc = Bits_Read(&b, 16);
				break;
			case HUNK_SELF: lastSelf = (uint32_t)(offset = Bits_Read(&b, selfBits)); break;
			case HUNK_PARENT: lastParent = offset = Bits_Read(&b, parentBits); break;
			case 10:
				lastSelf++; // (the hunk after the one repeated last)
			// fall through
			case 9: // (the one repeated last)
				type = HUNK_SELF;
				offset = lastSelf;
				break;
			case 11:
				type = HUNK_PARENT;
				lastParent = offset = (uint64_t)i * c->hunkBytes / unitBytes;
				break;
			case 13: lastParent += c->hunkBytes / unitBytes;
			// fall through
			case 12:
				type = HUNK_PARENT;
				offset = lastParent;
				break;
			default: ok = 0; break;
		}
		if(length > 0xffffffu || offset >> 48)
			ok = 0;
		PutEntry(m, type, length, offset, crc);
	}
	ok = ok && !Bits_Over(&b) && Crc16(c->map, (size_t)c->hunkCount * MAP_ENTRY) == Be16(head + 10);
	free(packed);
	return ok;
}

// the map of a CHD without compression: a hunk's place in the file, in hunks
static int ReadPlainMap(Chd_t* c, const VolIn_t* in, uint64_t mapOff, uint64_t fileSize)
{
	uint8_t* raw;
	uint32_t i;
	if(mapOff > fileSize || (fileSize - mapOff) / 4 < c->hunkCount)
		return 0;
	raw = (uint8_t*)malloc((size_t)c->hunkCount * 4 + 1);
	if(!raw || !VolIn_ReadAt(in, mapOff, raw, (size_t)c->hunkCount * 4))
	{
		free(raw);
		return 0;
	}
	for(i = 0; i < c->hunkCount; i++)
	{
		uint64_t at = (uint64_t)Be32(raw + (size_t)i * 4) * c->hunkBytes;
		PutEntry(c->map + (size_t)i * MAP_ENTRY, at ? HUNK_RAW : HUNK_ZERO, c->hunkBytes, at & 0xffffffffffffull, 0);
	}
	free(raw);
	return 1;
}

// where a track of the type `type` keeps a sector's user data in its frame; -1 when it has none
static int DataOffset(const char* type)
{
	static const struct
	{
		const char* name;
		int off;
	} kTypes[] = {{"MODE1", 0}, {"MODE1/2048", 0}, {"MODE1_RAW", 16}, {"MODE1/2352", 16}, {"MODE2", 8}, {"MODE2/2336", 8}, {"MODE2_FORM1", 0},
		{"MODE2/2048", 0}, {"MODE2_FORM_MIX", 8}, {"MODE2_RAW", 24}, {"MODE2/2352", 24}, {"CDI/2352", 24}};
	size_t i;
	for(i = 0; i < BGI_COUNTOF(kTypes); i++)
		if(strcmp(type, kTypes[i].name) == 0)
			return kTypes[i].off;
	return -1;
}

/* The metadata: a chain of tagged entries.  A CD has one for each track,
 * in the tracks' order: its type, its frames, the gap before it (kept in
 * the CHD or not) and after it.  In the CHD every track begins at a
 * frame that is a multiple of four.  1 when the chain could be followed;
 * *gd when the disc is a GD-ROM. */
static int ReadTracks(Chd_t* c, const VolIn_t* in, uint64_t metaOff, uint64_t fileSize, int* gd)
{
	uint32_t count = 0, frame = 0, lba = 0, prevData = 0, prevPost = 0;
	int tracks = 0;
	while(metaOff && count++ < META_MAX)
	{
		uint8_t head[16];
		char text[256];
		uint32_t tag, len;
		if(metaOff > fileSize || fileSize - metaOff < 16 || !VolIn_ReadAt(in, metaOff, head, 16))
			return 0;
		tag = Be32(head);
		len = Be32(head + 4) & 0xffffff;
		if(tag == TAG('C', 'H', 'G', 'D') || tag == TAG('C', 'H', 'G', 'T'))
			*gd = 1;
		if((tag == TAG('C', 'H', 'T', '2') || tag == TAG('C', 'H', 'T', 'R')) && len && len < sizeof text && tracks < TRACKS_MAX)
		{
			char type[64] = "", sub[64] = "", pgType[64] = "", pgSub[64] = "";
			int no = 0, frames = 0, pregap = 0, postgap = 0, off, stored;
			if(!VolIn_ReadAt(in, metaOff + 16, text, len))
				return 0;
			text[len] = 0;
			if(tag == TAG('C', 'H', 'T', '2'))
			{
				if(sscanf(text, "TRACK:%d TYPE:%63s SUBTYPE:%63s FRAMES:%d PREGAP:%d PGTYPE:%63s PGSUB:%63s POSTGAP:%d", &no, type, sub, &frames,
					   &pregap, pgType, pgSub, &postgap) != 8)
					return 0;
			}
			else if(sscanf(text, "TRACK:%d TYPE:%63s SUBTYPE:%63s FRAMES:%d", &no, type, sub, &frames) != 4)
				return 0;
			if(frames < 0 || pregap < 0 || postgap < 0 || frames > 0x1000000 || pregap > 0x1000000 || postgap > 0x1000000)
				return 0;
			stored = pgType[0] == 'V' ? pregap : 0; // frames of the gap that are among the track's
			if(stored > frames)
				return 0;
			/* the logical block of the track's first sector of data: the
			 * first track's is 0; a later one follows the data of the
			 * track before, that track's gap after it and its own before it */
			if(tracks)
				lba += prevData + prevPost + (uint32_t)pregap;
			off = DataOffset(type);
			if(off >= 0 && frames > stored)
			{
				ChdTrack_t* t = (ChdTrack_t*)realloc(c->tracks, ((size_t)c->trackCount + 1) * sizeof *t);
				if(!t)
					return 0;
				c->tracks = t;
				t += c->trackCount++;
				t->lba = lba;
				t->frames = (uint32_t)(frames - stored);
				t->frame = frame + (uint32_t)stored;
				t->dataOff = (uint32_t)off;
			}
			prevData = (uint32_t)(frames - stored);
			prevPost = (uint32_t)postgap;
			frame += ((uint32_t)frames + 3) / 4 * 4;
			tracks++;
		}
		metaOff = ((uint64_t)Be32(head + 8) << 32) | Be32(head + 12);
	}
	c->cd = tracks > 0;
	return 1;
}

static uint64_t Be64(const uint8_t* p)
{
	return ((uint64_t)Be32(p) << 32) | Be32(p + 4);
}

// (the description goes; the reason stays)
static Chd_t* Fail(Chd_t* c, const char** why, const char* text)
{
	*why = text;
	Chd_Release(c);
	return NULL;
}

Chd_t* Chd_Open(const VolIn_t* in, uint64_t fileSize, const char** why)
{
	uint8_t h[HEADER_V5];
	Chd_t* c;
	uint32_t version, unitBytes;
	uint64_t mapOff, metaOff, hunks;
	int i, gd = 0;
	*why = NULL;
	if(fileSize < 16 || !VolIn_ReadAt(in, 0, h, 16) || memcmp(h, "MComprHD", 8) != 0)
		return NULL;
	version = Be32(h + 12);
	if(version < 5)
	{
		*why = "a CHD of a version before 5, which is not read (\"chdman copy\" makes a current one of it)";
		return NULL;
	}
	if(version != 5 || Be32(h + 8) != HEADER_V5 || fileSize < HEADER_V5 || !VolIn_ReadAt(in, 0, h, HEADER_V5))
	{
		*why = "a CHD of a version that is not known";
		return NULL;
	}
	c = (Chd_t*)calloc(1, sizeof *c);
	if(!c)
		return NULL;
	c->refs = 1;
	for(i = 0; i < 4; i++)
		c->codec[i] = Be32(h + 16 + i * 4);
	c->logical = Be64(h + 32);
	mapOff = Be64(h + 40);
	metaOff = Be64(h + 48);
	c->hunkBytes = Be32(h + 56);
	unitBytes = Be32(h + 60);
	if(!c->hunkBytes || c->hunkBytes > HUNK_MAX || !unitBytes || c->hunkBytes % unitBytes || !c->logical)
		return Fail(c, why, "a CHD with a damaged header");
	hunks = (c->logical + c->hunkBytes - 1) / c->hunkBytes;
	if(hunks > HUNKS_MAX)
		return Fail(c, why, "a CHD with a damaged header");
	for(i = 0; i < 20; i++)
		if(h[104 + i])
			return Fail(c, why, "a CHD that holds only what differs from its parent CHD, which is not read (\"chdman copy\" without the parent's "
								"name does not make a whole one: name the parent with -ip)");
	for(i = 0; i < 4; i++)
		if(c->codec[i] == TAG('z', 's', 't', 'd') || c->codec[i] == TAG('c', 'd', 'z', 's'))
			return Fail(c, why, "a CHD compressed with Zstandard, which is not read (chdman's own choice of compression is: make it without -c)");
	for(i = 0; i < 4; i++)
		if(c->codec[i] && !IsCodec(c->codec[i]) && !IsCdCodec(c->codec[i]))
			return Fail(c, why, "a CHD of something else than a data disc (its compression is not one of a CD's, a DVD's or a plain image's)");
	c->hunkCount = (uint32_t)hunks;
	c->map = (uint8_t*)malloc((size_t)c->hunkCount * MAP_ENTRY);
	if(!c->map)
		return Fail(c, why, NULL);
	if(!(c->codec[0] ? ReadMap(c, in, mapOff, unitBytes, fileSize) : ReadPlainMap(c, in, mapOff, fileSize)))
		return Fail(c, why, "a CHD whose table of hunks is damaged");
	if(!ReadTracks(c, in, metaOff, fileSize, &gd))
		return Fail(c, why, "a CHD whose description of the disc is damaged");
	if(gd)
		return Fail(c, why, "a CHD of a GD-ROM, which is not read");
	if(c->cd)
	{
		if(c->hunkBytes % CD_FRAME)
			return Fail(c, why, "a CHD whose description of the disc is damaged");
		for(i = 0; i < c->trackCount; i++)
		{
			uint64_t end = ((uint64_t)c->tracks[i].lba + c->tracks[i].frames) * SECTOR;
			if(((uint64_t)c->tracks[i].frame + c->tracks[i].frames) * CD_FRAME > c->logical)
				return Fail(c, why, "a CHD whose description of the disc is damaged");
			if(end > c->imageSize)
				c->imageSize = end;
		}
		if(!c->trackCount)
			return Fail(c, why, "a CHD of a disc without a data track");
	}
	else
	{
		for(i = 0; i < 4; i++)
			if(IsCdCodec(c->codec[i]))
				return Fail(c, why, "a CHD whose description of the disc is damaged");
		c->imageSize = c->logical;
	}
	return c;
}

void Chd_Release(Chd_t* c)
{
	if(!c || --c->refs > 0)
		return;
	free(c->map);
	free(c->tracks);
	free(c);
}

uint64_t Chd_ImageSize(const Chd_t* c)
{
	return c->imageSize;
}
