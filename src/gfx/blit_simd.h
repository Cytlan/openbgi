/*
 * This file is part of OpenBGI (https://openbgi.net).
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * blit_simd.h - sixteen bytes at a time: the few vector operations the
 *               row loops need (blit_rows.c), in SSE2 and in NEON
 *
 * The blitters' sums are the original's MMX ones: a byte of colour
 * widened to 16 bits, multiplied, shifted, packed back with saturation.
 * SSE2 and NEON have the same lanes and the same operations, twice as
 * wide, so a loop written with the names below is the original's
 * arithmetic four pixels at a time, on both.
 *
 * Which one is decided when the engine is built, by what the target
 * always has: SSE2 on every 64-bit x86 (and a 32-bit build made with
 * -msse2), NEON on every 64-bit ARM (and a 32-bit build made with it).
 * BLIT_SIMD is 0 anywhere else, and with -DBGI_NO_SIMD: the row loops
 * are then the word-lane ones alone.  Nothing is asked of the processor
 * while the engine runs.
 *
 * A Vec is sixteen bytes: four pixels, or - a half of them widened -
 * eight lanes of 16 bits, blue, green, red, alpha, twice.
 */
#ifndef BGI_GFX_BLIT_SIMD_H_
#define BGI_GFX_BLIT_SIMD_H_

#include <stdint.h>
#include <string.h>

#if !defined(BGI_NO_SIMD) && defined(BLIT_SIMD_WIDE) && defined(__AVX2__)

/* AVX2, for the one file that asks for it (blit_rows_avx2.c): the same
 * names on 32 bytes, eight pixels.  The widening and the packing work
 * on each half of the 32 bytes by itself, so V_Lo16 is pixels 0, 1, 4
 * and 5 and V_Hi16 is 2, 3, 6 and 7; V_Pack puts them back in order. */
#include <immintrin.h>

#define BLIT_SIMD 1
#define BLIT_SIMD_NAME "AVX2"
#define VEC_PIXELS 8

typedef __m256i Vec;

#define V_Load(p)       _mm256_loadu_si256((const __m256i*)(const void*)(p))
#define V_Store(p, v)   _mm256_storeu_si256((__m256i*)(void*)(p), (v))
#define V_Zero()        _mm256_setzero_si256()
#define V_Rep32(x)      _mm256_set1_epi32((int)(x))
#define V_Rep16(x)      _mm256_set1_epi16((short)(x))
#define V_Lo16(v)       _mm256_unpacklo_epi8((v), _mm256_setzero_si256())
#define V_Hi16(v)       _mm256_unpackhi_epi8((v), _mm256_setzero_si256())
#define V_Pack(lo, hi)  _mm256_packus_epi16((lo), (hi))
#define V_Add16(a, b)   _mm256_add_epi16((a), (b))
#define V_Sub16(a, b)   _mm256_sub_epi16((a), (b))
#define V_Mul16(a, b)   _mm256_mullo_epi16((a), (b))
#define V_Shr16(v, n)   _mm256_srli_epi16((v), (n))
#define V_Shr32(v, n)   _mm256_srli_epi32((v), (n))
#define V_Shl32(v, n)   _mm256_slli_epi32((v), (n))
#define V_And(a, b)     _mm256_and_si256((a), (b))
#define V_Or(a, b)      _mm256_or_si256((a), (b))
#define V_AndNot(m, v)  _mm256_andnot_si256((m), (v))
#define V_Sel(m, a, b)  _mm256_blendv_epi8((b), (a), (m))        // (the masks are whole lanes of ones or zeros)
#define V_Eq16(a, b)    _mm256_cmpeq_epi16((a), (b))
#define V_Eq32(a, b)    _mm256_cmpeq_epi32((a), (b))
#define V_AddSat8(a, b) _mm256_adds_epu8((a), (b))
#define V_SubSat8(a, b) _mm256_subs_epu8((a), (b))
#define V_Sar16(v, n)   _mm256_srai_epi16((v), (n))
#define V_MulHi16(a, b) _mm256_mulhi_epi16((a), (b))

#define V_Add32(a, b)   _mm256_add_epi32((a), (b))
#define V_Sar32(v, n)   _mm256_srai_epi32((v), (n))
#define V_Gt32(a, b)    _mm256_cmpgt_epi32((a), (b))
#define V_Mul32(a, b)   _mm256_mullo_epi32((a), (b))
#define V_Ramp()        _mm256_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7)
#define V_IsZero(v)     _mm256_testz_si256((v), (v))
#define V_Sub32(a, b)   _mm256_sub_epi32((a), (b))
#define V_Xor(a, b)     _mm256_xor_si256((a), (b))
#define V_PackInOrder(lo, hi) _mm256_permute4x64_epi64(_mm256_packus_epi16((lo), (hi)), 0xd8)
#define V_Bytes32(p)    _mm256_cvtepu8_epi32(_mm_loadl_epi64((const __m128i*)(const void*)(p)))
#define V_Div32(a, b)   _mm256_cvttps_epi32(_mm256_div_ps(_mm256_cvtepi32_ps(a), _mm256_cvtepi32_ps(b)))
#define V_Dup32Lo(v)    _mm256_unpacklo_epi32((v), (v))
#define V_Dup32Hi(v)    _mm256_unpackhi_epi32((v), (v))
#define V_SwapPairs(v)  _mm256_shuffle_epi32((v), 0xb1)

typedef __m256 VecF;
#define VF_From32(v)    _mm256_cvtepi32_ps(v)
#define VF_Cut(f)       _mm256_cvttps_epi32(f)
#define VF_Rep(x)       _mm256_set1_ps(x)
#define VF_Add(a, b)    _mm256_add_ps((a), (b))
#define VF_Sub(a, b)    _mm256_sub_ps((a), (b))
#define VF_Mul(a, b)    _mm256_mul_ps((a), (b))
#define VF_Div(a, b)    _mm256_div_ps((a), (b))

/* For each of the eight places in idx, the pixel there and the one after
 * it: base[idx[k]] into *first, base[idx[k] + 1] into *second.  Two
 * pixels are fetched as one 64-bit word; the words are then sorted into
 * the two results. */
static inline void V_GatherPairs(const uint32_t* base, Vec idx, Vec* first, Vec* second)
{
	const __m256i even = _mm256_setr_epi32(0, 2, 4, 6, 1, 3, 5, 7);
	__m256i lo = _mm256_i32gather_epi64((const long long*)(const void*)base, _mm256_castsi256_si128(idx), 4);
	__m256i hi = _mm256_i32gather_epi64((const long long*)(const void*)base, _mm256_extracti128_si256(idx, 1), 4);
	lo = _mm256_permutevar8x32_epi32(lo, even); // the four first pixels, then the four second ones
	hi = _mm256_permutevar8x32_epi32(hi, even);
	*first = _mm256_permute2x128_si256(lo, hi, 0x20);
	*second = _mm256_permute2x128_si256(lo, hi, 0x31);
}

#elif !defined(BGI_NO_SIMD) && defined(__SSE2__)

#include <emmintrin.h>

#define BLIT_SIMD 1
#define BLIT_SIMD_NAME "SSE2"
#define VEC_PIXELS 4

typedef __m128i Vec;

#define V_Load(p)       _mm_loadu_si128((const __m128i*)(const void*)(p)) // (no alignment asked)
#define V_Store(p, v)   _mm_storeu_si128((__m128i*)(void*)(p), (v))
#define V_Zero()        _mm_setzero_si128()
#define V_Rep32(x)      _mm_set1_epi32((int)(x))                  // the same 32 bits four times
#define V_Rep16(x)      _mm_set1_epi16((short)(x))                // the same 16 bits eight times
#define V_Lo16(v)       _mm_unpacklo_epi8((v), _mm_setzero_si128()) // the first two pixels' bytes as 16-bit lanes
#define V_Hi16(v)       _mm_unpackhi_epi8((v), _mm_setzero_si128()) // the last two's
#define V_Pack(lo, hi)  _mm_packus_epi16((lo), (hi))              // back to bytes, 0 .. 255 (packuswb)
#define V_Add16(a, b)   _mm_add_epi16((a), (b))
#define V_Sub16(a, b)   _mm_sub_epi16((a), (b))
#define V_Mul16(a, b)   _mm_mullo_epi16((a), (b))                 // the low 16 bits of each product
#define V_Shr16(v, n)   _mm_srli_epi16((v), (n))
#define V_Shr32(v, n)   _mm_srli_epi32((v), (n))
#define V_Shl32(v, n)   _mm_slli_epi32((v), (n))
#define V_And(a, b)     _mm_and_si128((a), (b))
#define V_Or(a, b)      _mm_or_si128((a), (b))
#define V_AndNot(m, v)  _mm_andnot_si128((m), (v))                // v where m is clear
#define V_Sel(m, a, b)  _mm_or_si128(_mm_and_si128((m), (a)), _mm_andnot_si128((m), (b))) // a where m is set, b elsewhere
#define V_Eq16(a, b)    _mm_cmpeq_epi16((a), (b))                 // all ones in the lanes that are equal
#define V_Eq32(a, b)    _mm_cmpeq_epi32((a), (b))
#define V_AddSat8(a, b) _mm_adds_epu8((a), (b))                   // paddusb
#define V_SubSat8(a, b) _mm_subs_epu8((a), (b))                   // psubusb
#define V_Sar16(v, n)   _mm_srai_epi16((v), (n))                  // the shift that keeps the sign
#define V_MulHi16(a, b) _mm_mulhi_epi16((a), (b))                 // the high 16 bits of each signed product (pmulhw)

#define V_Add32(a, b)   _mm_add_epi32((a), (b))
#define V_Sar32(v, n)   _mm_srai_epi32((v), (n))
#define V_Gt32(a, b)    _mm_cmpgt_epi32((a), (b))                 // all ones where a > b, as signed numbers
#define V_Ramp()        _mm_setr_epi32(0, 1, 2, 3)
#define V_IsZero(v)     (_mm_movemask_epi8(_mm_cmpeq_epi8((v), _mm_setzero_si128())) == 0xffff)
#define V_Sub32(a, b)   _mm_sub_epi32((a), (b))
#define V_Xor(a, b)     _mm_xor_si128((a), (b))
#define V_PackInOrder(lo, hi) V_Pack((lo), (hi))                  // V_Pack for lanes that lie in memory in the pixels' order (not from V_Lo16 and V_Hi16)
/* a / b in each 32-bit lane, for 0 <= a < 2^23 and 0 < b: the division of
 * two floats, cut off.  It is the whole number the integers give: where
 * a / b is not whole it lies at least 1 / b below the next one, and the
 * float is nearer to it than that. */
#define V_Div32(a, b)   _mm_cvttps_epi32(_mm_div_ps(_mm_cvtepi32_ps(a), _mm_cvtepi32_ps(b)))
#define V_Dup32Lo(v)    _mm_unpacklo_epi32((v), (v))              // each of the first two 32-bit lanes twice: one number under a widened pixel's lanes
#define V_Dup32Hi(v)    _mm_unpackhi_epi32((v), (v))              // the last two
#define V_SwapPairs(v)  _mm_shuffle_epi32((v), 0xb1)              // the 32-bit lanes of each pair of pixels exchanged: 1, 0, 3, 2

/* Single-precision lanes, one for each pixel, for the one blend the
 * originals do in floats (Fast_OverAlphaLater).  Each name is one IEEE
 * operation, so the lanes give what the same steps give one number at a
 * time. */
typedef __m128 VecF;
#define VF_From32(v)    _mm_cvtepi32_ps(v)                        // the 32-bit lanes as floats
#define VF_Cut(f)       _mm_cvttps_epi32(f)                       // back to whole numbers, the fraction dropped
#define VF_Rep(x)       _mm_set1_ps(x)
#define VF_Add(a, b)    _mm_add_ps((a), (b))
#define VF_Sub(a, b)    _mm_sub_ps((a), (b))
#define VF_Mul(a, b)    _mm_mul_ps((a), (b))
#define VF_Div(a, b)    _mm_div_ps((a), (b))

// four bytes (VEC_PIXELS of them) as 32-bit lanes
static inline Vec V_Bytes32(const uint8_t* p)
{
	int32_t w;
	memcpy(&w, p, 4);
	return _mm_unpacklo_epi16(_mm_unpacklo_epi8(_mm_cvtsi32_si128(w), _mm_setzero_si128()), _mm_setzero_si128());
}

// the low 32 bits of each product (SSE2 multiplies two lanes at a time, to 64 bits)
static inline Vec V_Mul32(Vec a, Vec b)
{
	__m128i even = _mm_mul_epu32(a, b), odd = _mm_mul_epu32(_mm_srli_si128(a, 4), _mm_srli_si128(b, 4));
	return _mm_unpacklo_epi32(_mm_shuffle_epi32(even, 8), _mm_shuffle_epi32(odd, 8));
}

/* For each of the four places in idx, the pixel there and the one after
 * it: base[idx[k]] into *first, base[idx[k] + 1] into *second.  Two
 * pixels are loaded as one 64-bit word; the four words are then sorted
 * into the two results. */
static inline void V_GatherPairs(const uint32_t* base, Vec idx, Vec* first, Vec* second)
{
	int32_t at[4];
	__m128i ab, cd;
	_mm_storeu_si128((__m128i*)(void*)at, idx);
	ab = _mm_unpacklo_epi32(_mm_loadl_epi64((const __m128i*)(const void*)(base + at[0])), _mm_loadl_epi64((const __m128i*)(const void*)(base + at[1])));
	cd = _mm_unpacklo_epi32(_mm_loadl_epi64((const __m128i*)(const void*)(base + at[2])), _mm_loadl_epi64((const __m128i*)(const void*)(base + at[3])));
	*first = _mm_unpacklo_epi64(ab, cd);
	*second = _mm_unpackhi_epi64(ab, cd);
}

#elif !defined(BGI_NO_SIMD) && (defined(__ARM_NEON) || defined(__ARM_NEON__)) && defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__

#include <arm_neon.h>

#define BLIT_SIMD 1
#define BLIT_SIMD_NAME "NEON"
#define VEC_PIXELS 4

typedef uint8x16_t Vec;

#define V_U16(v)        vreinterpretq_u16_u8(v)
#define V_U32(v)        vreinterpretq_u32_u8(v)
#define V_From16(v)     vreinterpretq_u8_u16(v)
#define V_From32(v)     vreinterpretq_u8_u32(v)

#define V_Load(p)       vld1q_u8((const uint8_t*)(const void*)(p))
#define V_Store(p, v)   vst1q_u8((uint8_t*)(void*)(p), (v))
#define V_Zero()        vdupq_n_u8(0)
#define V_Rep32(x)      V_From32(vdupq_n_u32((uint32_t)(x)))
#define V_Rep16(x)      V_From16(vdupq_n_u16((uint16_t)(x)))
#define V_Lo16(v)       V_From16(vmovl_u8(vget_low_u8(v)))
#define V_Hi16(v)       V_From16(vmovl_u8(vget_high_u8(v)))
#define V_Pack(lo, hi)  vcombine_u8(vqmovun_s16(vreinterpretq_s16_u8(lo)), vqmovun_s16(vreinterpretq_s16_u8(hi)))
#define V_Add16(a, b)   V_From16(vaddq_u16(V_U16(a), V_U16(b)))
#define V_Sub16(a, b)   V_From16(vsubq_u16(V_U16(a), V_U16(b)))
#define V_Mul16(a, b)   V_From16(vmulq_u16(V_U16(a), V_U16(b)))
#define V_Shr16(v, n)   V_From16(vshrq_n_u16(V_U16(v), (n)))
#define V_Shr32(v, n)   V_From32(vshrq_n_u32(V_U32(v), (n)))
#define V_Shl32(v, n)   V_From32(vshlq_n_u32(V_U32(v), (n)))
#define V_And(a, b)     vandq_u8((a), (b))
#define V_Or(a, b)      vorrq_u8((a), (b))
#define V_AndNot(m, v)  vbicq_u8((v), (m))
#define V_Sel(m, a, b)  vbslq_u8((m), (a), (b))
#define V_Eq16(a, b)    V_From16(vceqq_u16(V_U16(a), V_U16(b)))
#define V_Eq32(a, b)    V_From32(vceqq_u32(V_U32(a), V_U32(b)))
#define V_AddSat8(a, b) vqaddq_u8((a), (b))
#define V_SubSat8(a, b) vqsubq_u8((a), (b))
#define V_Sar16(v, n)   vreinterpretq_u8_s16(vshrq_n_s16(vreinterpretq_s16_u8(v), (n)))
#define V_MulHi16(a, b) vreinterpretq_u8_s16(vcombine_s16(vshrn_n_s32(vmull_s16(vget_low_s16(vreinterpretq_s16_u8(a)), vget_low_s16(vreinterpretq_s16_u8(b))), 16), \
	vshrn_n_s32(vmull_s16(vget_high_s16(vreinterpretq_s16_u8(a)), vget_high_s16(vreinterpretq_s16_u8(b))), 16)))

#define V_Add32(a, b)   V_From32(vaddq_u32(V_U32(a), V_U32(b)))
#define V_Sar32(v, n)   vreinterpretq_u8_s32(vshrq_n_s32(vreinterpretq_s32_u8(v), (n)))
#define V_Gt32(a, b)    V_From32(vcgtq_s32(vreinterpretq_s32_u8(a), vreinterpretq_s32_u8(b)))
#define V_Mul32(a, b)   V_From32(vmulq_u32(V_U32(a), V_U32(b)))
#define V_IsZero(v)     ((vgetq_lane_u64(vreinterpretq_u64_u8(v), 0) | vgetq_lane_u64(vreinterpretq_u64_u8(v), 1)) == 0)
#define V_Sub32(a, b)   V_From32(vsubq_u32(V_U32(a), V_U32(b)))
#define V_Xor(a, b)     veorq_u8((a), (b))
#define V_PackInOrder(lo, hi) V_Pack((lo), (hi))
#define V_Dup32Lo(v)    V_From32(vzipq_u32(V_U32(v), V_U32(v)).val[0])
#define V_Dup32Hi(v)    V_From32(vzipq_u32(V_U32(v), V_U32(v)).val[1])
#define V_SwapPairs(v)  V_From32(vrev64q_u32(V_U32(v)))

typedef float32x4_t VecF;
#define VF_From32(v)    vcvtq_f32_s32(vreinterpretq_s32_u8(v))
#define VF_Cut(f)       vreinterpretq_u8_s32(vcvtq_s32_f32(f))
#define VF_Rep(x)       vdupq_n_f32(x)
#define VF_Add(a, b)    vaddq_f32((a), (b))
#define VF_Sub(a, b)    vsubq_f32((a), (b))
#define VF_Mul(a, b)    vmulq_f32((a), (b))
#if defined(__aarch64__)
#define VF_Div(a, b)    vdivq_f32((a), (b))
#else
// (32-bit ARM has no division of lanes: one lane after the other)
static inline VecF VF_Div(VecF a, VecF b)
{
	float x[4], y[4];
	int i;
	vst1q_f32(x, a);
	vst1q_f32(y, b);
	for(i = 0; i < 4; i++)
		x[i] /= y[i];
	return vld1q_f32(x);
}
#endif

static inline Vec V_Bytes32(const uint8_t* p)
{
	uint32_t w;
	memcpy(&w, p, 4);
	return V_From32(vmovl_u16(vget_low_u16(vmovl_u8(vcreate_u8((uint64_t)w)))));
}

// a / b in each 32-bit lane, for 0 <= a < 2^23 and 0 < b
#if defined(__aarch64__)
#define V_Div32(a, b)   vreinterpretq_u8_s32(vcvtq_s32_f32(vdivq_f32(vcvtq_f32_s32(vreinterpretq_s32_u8(a)), vcvtq_f32_s32(vreinterpretq_s32_u8(b)))))
#else
// (32-bit ARM has no division of lanes: one lane after the other)
static inline Vec V_Div32(Vec a, Vec b)
{
	uint32_t x[4], y[4];
	int i;
	vst1q_u32(x, V_U32(a));
	vst1q_u32(y, V_U32(b));
	for(i = 0; i < 4; i++)
		x[i] /= y[i];
	return V_From32(vld1q_u32(x));
}
#endif

static inline Vec V_Ramp(void)
{
	static const uint32_t k[4] = {0, 1, 2, 3};
	return V_From32(vld1q_u32(k));
}

/* For each of the four places in idx, the pixel there and the one after
 * it: base[idx[k]] into *first, base[idx[k] + 1] into *second. */
static inline void V_GatherPairs(const uint32_t* base, Vec idx, Vec* first, Vec* second)
{
	int32_t at[4];
	uint32x4x2_t r;
	vst1q_s32(at, vreinterpretq_s32_u8(idx));
	r = vuzpq_u32(vcombine_u32(vld1_u32(base + at[0]), vld1_u32(base + at[1])), vcombine_u32(vld1_u32(base + at[2]), vld1_u32(base + at[3])));
	*first = V_From32(r.val[0]);
	*second = V_From32(r.val[1]);
}

#else

#define BLIT_SIMD 0
#define BLIT_SIMD_NAME "none"

#endif

#endif // BGI_GFX_BLIT_SIMD_H_
