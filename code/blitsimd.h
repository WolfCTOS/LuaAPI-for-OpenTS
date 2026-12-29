/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

/*
 * SIMD implementations of the software blitters in blitblit.h. Every kernel
 * keeps the scalar formula, including integer truncation, the per-pixel depth
 * test, transparent pixels and the ring wrapping of the depth and alpha buffers.
 *
 * Supported processors carry SSE2 (the engine builds with /arch:SSE2 and the
 * minimum hardware is SSE4.1), so SSE2 kernels need no dispatch beyond the
 * baseline. AVX2 is detected with CPUID and XGETBV at run time. When the
 * forced path or the detected path is scalar, the Run functions return false
 * and the blitter runs its original scalar loop.
 */

#pragma once

#include "abuffer.h"
#include "zbuffer.h"

#include <cstddef>
#include <cstdint>

#if defined(_MSC_VER) && (defined(_M_IX86) || defined(_M_X64))
#include <immintrin.h>
#include <intrin.h>
#define BLIT_SIMD_HAVE_SSE2
#define BLIT_SIMD_HAVE_AVX2
#elif defined(__SSE2__)
#include <emmintrin.h>
#define BLIT_SIMD_HAVE_SSE2
#if defined(__AVX2__)
#include <immintrin.h>
#define BLIT_SIMD_HAVE_AVX2
#endif
#endif

#if defined(_MSC_VER)
#define BLIT_SIMD_NOINLINE __declspec(noinline)
#elif defined(__GNUC__) || defined(__clang__)
#define BLIT_SIMD_NOINLINE __attribute__((noinline))
#else
#define BLIT_SIMD_NOINLINE
#endif


enum BlitVectorPath {
	BLIT_VECTOR_AUTO = 0,
	BLIT_VECTOR_SCALAR = 1,
	BLIT_VECTOR_SSE2 = 2,
	BLIT_VECTOR_AVX2 = 3,
};

namespace BlitSimd {

inline BlitVectorPath & Forced_Path_Slot()
{
	static BlitVectorPath path = BLIT_VECTOR_AUTO;
	return path;
}


/// <summary>
/// Forces the blitter vector path for the next blits.
/// A forced path that the processor does not support falls back to the best
/// supported path, and BLIT_VECTOR_AUTO restores detection.
/// </summary>
inline void Blit_Force_Vector_Path(BlitVectorPath path)
{
	Forced_Path_Slot() = path;
}


inline bool Detect_SSE2()
{
#if defined(_M_X64) || defined(_M_AMD64)
	return true;
#elif defined(_M_IX86)
	int regs[4];
	__cpuid(regs, 1);
	return (regs[3] & (1 << 26)) != 0;
#elif defined(BLIT_SIMD_HAVE_SSE2)
	return true;
#else
	return false;
#endif
}


inline bool Detect_AVX2()
{
#if defined(BLIT_SIMD_HAVE_AVX2)
	int regs[4];
	__cpuid(regs, 0);
	if (regs[0] < 7) {
		return false;
	}
	__cpuid(regs, 1);
	// OSXSAVE and AVX must both be advertised before XGETBV is meaningful.
	if ((regs[2] & (1 << 27)) == 0 || (regs[2] & (1 << 28)) == 0) {
		return false;
	}
	unsigned long long const xcr0 = _xgetbv(0);
	// The OS must save the XMM and YMM state across context switches.
	if ((xcr0 & 0x6) != 0x6) {
		return false;
	}
	__cpuidex(regs, 7, 0);
	// AVX2 is bit 5 of EBX in leaf 7.
	return (regs[1] & (1 << 5)) != 0;
#else
	return false;
#endif
}


inline bool Has_SSE2()
{
	static bool const supported = Detect_SSE2();
	return supported;
}


inline bool Has_AVX2()
{
	static bool const supported = Detect_AVX2();
	return supported;
}


/// <summary>
/// Returns the vector path the next blit will use.
/// </summary>
inline BlitVectorPath Blit_Get_Vector_Path()
{
	BlitVectorPath const forced = Forced_Path_Slot();

	if (forced == BLIT_VECTOR_SCALAR) {
		return BLIT_VECTOR_SCALAR;
	}
	if (forced == BLIT_VECTOR_SSE2) {
		return Has_SSE2() ? BLIT_VECTOR_SSE2 : BLIT_VECTOR_SCALAR;
	}
	if (forced == BLIT_VECTOR_AVX2) {
		if (Has_AVX2()) {
			return BLIT_VECTOR_AVX2;
		}
		return Has_SSE2() ? BLIT_VECTOR_SSE2 : BLIT_VECTOR_SCALAR;
	}

	if (Has_AVX2()) {
		return BLIT_VECTOR_AVX2;
	}
	return Has_SSE2() ? BLIT_VECTOR_SSE2 : BLIT_VECTOR_SCALAR;
}


#if defined(BLIT_SIMD_HAVE_SSE2)

inline __m128i Blend_SSE2(__m128i mask, __m128i value, __m128i background)
{
	return _mm_or_si128(_mm_and_si128(mask, value), _mm_andnot_si128(mask, background));
}


inline __m128i Nonzero_Mask_SSE2(unsigned char const * source)
{
	__m128i const zero = _mm_setzero_si128();
	__m128i const src8 = _mm_loadl_epi64((__m128i const *)source);
	__m128i const eq8 = _mm_cmpeq_epi8(src8, zero);
	__m128i const eq16 = _mm_unpacklo_epi8(eq8, eq8);
	return _mm_xor_si128(eq16, _mm_set1_epi16((short)-1));
}


inline __m128i ZPass_SSE2(unsigned short const * z_buff, int z_min)
{
	if (z_min < 0) {
		return _mm_set1_epi16((short)-1);
	}
	if (z_min >= 0xFFFF) {
		return _mm_setzero_si128();
	}
	__m128i const sign = _mm_set1_epi16((short)0x8000);
	__m128i const depth = _mm_loadu_si128((__m128i const *)z_buff);
	__m128i const threshold = _mm_set1_epi16((short)(z_min ^ 0x8000));
	return _mm_cmpgt_epi16(_mm_xor_si128(depth, sign), threshold);
}


inline void Write_Z_SSE2(unsigned short * z_buff, unsigned short value, __m128i mask)
{
	__m128i const old = _mm_loadu_si128((__m128i const *)z_buff);
	__m128i const fresh = _mm_set1_epi16((short)value);
	_mm_storeu_si128((__m128i *)z_buff, Blend_SSE2(mask, fresh, old));
}

#endif


#if defined(BLIT_SIMD_HAVE_AVX2)

inline __m256i Blend_AVX2(__m256i mask, __m256i value, __m256i background)
{
	return _mm256_or_si256(_mm256_and_si256(mask, value), _mm256_andnot_si256(mask, background));
}


inline __m256i Nonzero_Mask_AVX2(unsigned char const * source)
{
	__m128i const src8 = _mm_loadu_si128((__m128i const *)source);
	__m256i const src16 = _mm256_cvtepu8_epi16(src8);
	__m256i const eq = _mm256_cmpeq_epi16(src16, _mm256_setzero_si256());
	return _mm256_xor_si256(eq, _mm256_set1_epi16((short)-1));
}


inline __m256i ZPass_AVX2(unsigned short const * z_buff, int z_min)
{
	if (z_min < 0) {
		return _mm256_set1_epi16((short)-1);
	}
	if (z_min >= 0xFFFF) {
		return _mm256_setzero_si256();
	}
	__m256i const sign = _mm256_set1_epi16((short)0x8000);
	__m256i const depth = _mm256_loadu_si256((__m256i const *)z_buff);
	__m256i const threshold = _mm256_set1_epi16((short)(z_min ^ 0x8000));
	return _mm256_cmpgt_epi16(_mm256_xor_si256(depth, sign), threshold);
}


inline void Write_Z_AVX2(unsigned short * z_buff, unsigned short value, __m256i mask)
{
	__m256i const old = _mm256_loadu_si256((__m256i const *)z_buff);
	__m256i const fresh = _mm256_set1_epi16((short)value);
	_mm256_storeu_si256((__m256i *)z_buff, Blend_AVX2(mask, fresh, old));
}

#endif


/* --------------------------------------------------------------------------
 * Translate family: 8-bit source through a hicolor translation table, with
 * optional transparency, remap, alpha lighting, depth read and depth write.
 * -------------------------------------------------------------------------- */

template<bool Transparent, bool UseRemap, bool AlphaLight, bool ZTest, bool ZWrite, bool TruncateZ>
inline void Translate_Scalar(unsigned short * dest, unsigned char const * source, int start, int length,
	int z_min, unsigned short * z_buff, unsigned short * a_buff,
	unsigned short const * table, unsigned char const * remap, unsigned short const * alpha_table)
{
	for (int i = start; i < length; ++i) {
		unsigned int const color = source[i];

		if constexpr (Transparent) {
			if (color == 0) {
				continue;
			}
		}
		if constexpr (ZTest) {
			if (!(z_min < (int)z_buff[i])) {
				continue;
			}
		}

		unsigned int index = UseRemap ? remap[color] : color;
		if constexpr (AlphaLight) {
			index |= alpha_table[a_buff[i]];
		}

		dest[i] = table[index];

		if constexpr (ZWrite) {
			z_buff[i] = TruncateZ ? (unsigned short)(unsigned char)z_min : (unsigned short)z_min;
		}
	}
}


#if defined(BLIT_SIMD_HAVE_SSE2)

template<bool Transparent, bool UseRemap, bool AlphaLight, bool ZTest, bool ZWrite, bool TruncateZ>
static BLIT_SIMD_NOINLINE void Translate_Segment_SSE2(unsigned short * dest, unsigned char const * source, int length,
	int z_min, unsigned short * z_buff, unsigned short * a_buff,
	unsigned short const * table, unsigned char const * remap, unsigned short const * alpha_table)
{
	__m128i const all_ones = _mm_set1_epi16((short)-1);
	__m128i const zero = _mm_setzero_si128();
	__m128i const sign = _mm_set1_epi16((short)0x8000);

	int index = 0;
	for (; index + 8 <= length; index += 8) {
		auto lookup = [&](int lane) -> short {
			unsigned int const color = source[index + lane];
			if constexpr (Transparent) {
				if (color == 0) {
					return (short)table[0];
				}
			}
			unsigned int ti = UseRemap ? remap[color] : color;
			if constexpr (AlphaLight) {
				ti |= alpha_table[a_buff[index + lane]];
			}
			return (short)table[ti];
		};

		__m128i const values = _mm_setr_epi16(
			lookup(0), lookup(1), lookup(2), lookup(3),
			lookup(4), lookup(5), lookup(6), lookup(7));

		__m128i draw_mask = all_ones;
		if constexpr (Transparent) {
			draw_mask = Nonzero_Mask_SSE2(source + index);
		}
		if constexpr (ZTest) {
			draw_mask = _mm_and_si128(draw_mask, ZPass_SSE2(z_buff + index, z_min));
		}
		if constexpr (ZWrite) {
			unsigned short const zvalue = TruncateZ ? (unsigned short)(unsigned char)z_min : (unsigned short)z_min;
			Write_Z_SSE2(z_buff + index, zvalue, draw_mask);
		}

		__m128i const d = _mm_loadu_si128((__m128i const *)(dest + index));
		_mm_storeu_si128((__m128i *)(dest + index), Blend_SSE2(draw_mask, values, d));
	}

	Translate_Scalar<Transparent, UseRemap, AlphaLight, ZTest, ZWrite, TruncateZ>(
		dest, source, index, length, z_min, z_buff, a_buff, table, remap, alpha_table);
}

#endif


#if defined(BLIT_SIMD_HAVE_AVX2)

template<bool Transparent, bool UseRemap, bool AlphaLight, bool ZTest, bool ZWrite, bool TruncateZ>
static BLIT_SIMD_NOINLINE void Translate_Segment_AVX2(unsigned short * dest, unsigned char const * source, int length,
	int z_min, unsigned short * z_buff, unsigned short * a_buff,
	unsigned short const * table, unsigned char const * remap, unsigned short const * alpha_table)
{
	__m256i const all_ones = _mm256_set1_epi16((short)-1);

	int index = 0;
	for (; index + 16 <= length; index += 16) {
		auto lookup = [&](int lane) -> short {
			unsigned int const color = source[index + lane];
			if constexpr (Transparent) {
				if (color == 0) {
					return (short)table[0];
				}
			}
			unsigned int ti = UseRemap ? remap[color] : color;
			if constexpr (AlphaLight) {
				ti |= alpha_table[a_buff[index + lane]];
			}
			return (short)table[ti];
		};

		__m256i const values = _mm256_setr_epi16(
			lookup(0), lookup(1), lookup(2), lookup(3),
			lookup(4), lookup(5), lookup(6), lookup(7),
			lookup(8), lookup(9), lookup(10), lookup(11),
			lookup(12), lookup(13), lookup(14), lookup(15));

		__m256i draw_mask = all_ones;
		if constexpr (Transparent) {
			draw_mask = Nonzero_Mask_AVX2(source + index);
		}
		if constexpr (ZTest) {
			draw_mask = _mm256_and_si256(draw_mask, ZPass_AVX2(z_buff + index, z_min));
		}
		if constexpr (ZWrite) {
			unsigned short const zvalue = TruncateZ ? (unsigned short)(unsigned char)z_min : (unsigned short)z_min;
			Write_Z_AVX2(z_buff + index, zvalue, draw_mask);
		}

		__m256i const d = _mm256_loadu_si256((__m256i const *)(dest + index));
		_mm256_storeu_si256((__m256i *)(dest + index), Blend_AVX2(draw_mask, values, d));
	}

	Translate_Scalar<Transparent, UseRemap, AlphaLight, ZTest, ZWrite, TruncateZ>(
		dest, source, index, length, z_min, z_buff, a_buff, table, remap, alpha_table);
}

#endif


template<bool Transparent, bool UseRemap, bool AlphaLight, bool ZTest, bool ZWrite, bool TruncateZ>
inline bool Translate_Run(unsigned short * dest, void const * source, int length,
	int z_min, unsigned short * z_buff, unsigned short * a_buff,
	unsigned short const * table, unsigned char const * remap, unsigned short const * alpha_table)
{
#if !defined(BLIT_SIMD_HAVE_SSE2)
	(void)dest; (void)source; (void)length; (void)z_min; (void)z_buff; (void)a_buff;
	(void)table; (void)remap; (void)alpha_table;
	return false;
#else
	if (length <= 0) {
		return true;
	}

	BlitVectorPath const path = Blit_Get_Vector_Path();
	if (path == BLIT_VECTOR_SCALAR || length < 8) {
		return false;
	}
	bool const use_avx2 = path == BLIT_VECTOR_AVX2 && length >= 16;

	unsigned char const * const src = (unsigned char const *)source;
	int offset = 0;
	while (offset < length) {
		int chunk = length - offset;

		if constexpr (ZTest || ZWrite) {
			if (z_buff != nullptr && DepthBuffer != nullptr) {
				if (z_buff >= DepthBuffer->Get_Buffer_End()) {
					z_buff = Blit_Wrap_Z_Buffer(z_buff);
				}
				int const avail = (int)(DepthBuffer->Get_Buffer_End() - z_buff);
				if (avail < chunk) {
					chunk = avail;
				}
			}
		}

		if constexpr (AlphaLight) {
			if (a_buff != nullptr && AlphaBuffer != nullptr) {
				if (a_buff >= AlphaBuffer->Get_Buffer_End()) {
					a_buff = Blit_Wrap_A_Buffer(a_buff);
				}
				int const avail = (int)(AlphaBuffer->Get_Buffer_End() - a_buff);
				if (avail < chunk) {
					chunk = avail;
				}
			}
		}

		if (chunk <= 0) {
			return false;
		}

		if (use_avx2) {
#if defined(BLIT_SIMD_HAVE_AVX2)
			Translate_Segment_AVX2<Transparent, UseRemap, AlphaLight, ZTest, ZWrite, TruncateZ>(
				dest + offset, src + offset, chunk, z_min, z_buff, a_buff, table, remap, alpha_table);
#else
			Translate_Segment_SSE2<Transparent, UseRemap, AlphaLight, ZTest, ZWrite, TruncateZ>(
				dest + offset, src + offset, chunk, z_min, z_buff, a_buff, table, remap, alpha_table);
#endif
		} else {
			Translate_Segment_SSE2<Transparent, UseRemap, AlphaLight, ZTest, ZWrite, TruncateZ>(
				dest + offset, src + offset, chunk, z_min, z_buff, a_buff, table, remap, alpha_table);
		}

		offset += chunk;

		if constexpr (ZTest || ZWrite) {
			if (z_buff != nullptr) {
				z_buff += chunk;
				z_buff = Blit_Wrap_Z_Buffer(z_buff);
			}
		}
		if constexpr (AlphaLight) {
			if (a_buff != nullptr) {
				a_buff += chunk;
				a_buff = Blit_Wrap_A_Buffer(a_buff);
			}
		}
	}

	return true;
#endif
}


/* --------------------------------------------------------------------------
 * Translucent family: 25%, 50% and 75% blends, optionally alpha lit, depth
 * tested and depth written, or gated by the alpha buffer.
 * -------------------------------------------------------------------------- */

template<int Percent, bool AlphaLight, bool ZTest, bool ZWrite, int Gate>
inline void Lucent_Scalar(unsigned short * dest, unsigned char const * source, int start, int length,
	int z_min, unsigned short * z_buff, unsigned short * a_buff,
	unsigned short const * table, unsigned short mask, unsigned short const * alpha_table)
{
	for (int i = start; i < length; ++i) {
		unsigned char const color = source[i];
		if (color == 0) {
			continue;
		}

		if constexpr (Gate == 1) {
			if (a_buff[i] == 0) {
				continue;
			}
		} else if constexpr (Gate == 2) {
			if (a_buff[i] != 0) {
				continue;
			}
		}

		if constexpr (ZTest) {
			if (!(z_min < (int)z_buff[i])) {
				continue;
			}
		}

		unsigned int index = color;
		if constexpr (AlphaLight) {
			index |= alpha_table[a_buff[i]];
		}
		unsigned short const source_pixel = table[index];
		unsigned short const dest_pixel = dest[i];

		if constexpr (Percent == 25) {
			unsigned short const qsource = (unsigned short)((source_pixel >> 2) & mask);
			unsigned short const qdest = (unsigned short)((dest_pixel >> 2) & mask);
			dest[i] = (unsigned short)(qdest + qsource + qsource + qsource);
		} else if constexpr (Percent == 75) {
			unsigned short const qsource = (unsigned short)((source_pixel >> 2) & mask);
			unsigned short const qdest = (unsigned short)((dest_pixel >> 2) & mask);
			dest[i] = (unsigned short)(qdest + qdest + qdest + qsource);
		} else {
			unsigned short const qsource = (unsigned short)((source_pixel >> 1) & mask);
			unsigned short const qdest = (unsigned short)((dest_pixel >> 1) & mask);
			dest[i] = (unsigned short)(qdest + qsource);
		}

		if constexpr (ZWrite) {
			z_buff[i] = (unsigned short)z_min;
		}
	}
}


#if defined(BLIT_SIMD_HAVE_SSE2)

template<int Percent, bool AlphaLight, bool ZTest, bool ZWrite, int Gate>
static BLIT_SIMD_NOINLINE void Lucent_Segment_SSE2(unsigned short * dest, unsigned char const * source, int length,
	int z_min, unsigned short * z_buff, unsigned short * a_buff,
	unsigned short const * table, unsigned short mask, unsigned short const * alpha_table)
{
	__m128i const all_ones = _mm_set1_epi16((short)-1);
	__m128i const zero = _mm_setzero_si128();
	__m128i const vmask = _mm_set1_epi16((short)mask);

	int index = 0;
	for (; index + 8 <= length; index += 8) {
		auto lookup = [&](int lane) -> short {
			unsigned int const color = source[index + lane];
			if (color == 0) {
				return (short)table[0];
			}
			unsigned int index_value = color;
			if constexpr (AlphaLight) {
				index_value |= alpha_table[a_buff[index + lane]];
			}
			return (short)table[index_value];
		};

		__m128i const values = _mm_setr_epi16(
			lookup(0), lookup(1), lookup(2), lookup(3),
			lookup(4), lookup(5), lookup(6), lookup(7));

		__m128i draw_mask = Nonzero_Mask_SSE2(source + index);
		if constexpr (Gate != 0) {
			__m128i const alpha_values = _mm_loadu_si128((__m128i const *)(a_buff + index));
			__m128i const alpha_zero = _mm_cmpeq_epi16(alpha_values, zero);
			__m128i const gate = (Gate == 1) ? _mm_xor_si128(alpha_zero, all_ones) : alpha_zero;
			draw_mask = _mm_and_si128(draw_mask, gate);
		}
		if constexpr (ZTest) {
			draw_mask = _mm_and_si128(draw_mask, ZPass_SSE2(z_buff + index, z_min));
		}

		__m128i const d = _mm_loadu_si128((__m128i const *)(dest + index));

		__m128i qsource;
		__m128i qdest;
		if constexpr (Percent == 25 || Percent == 75) {
			qsource = _mm_and_si128(_mm_srli_epi16(values, 2), vmask);
			qdest = _mm_and_si128(_mm_srli_epi16(d, 2), vmask);
		} else {
			qsource = _mm_and_si128(_mm_srli_epi16(values, 1), vmask);
			qdest = _mm_and_si128(_mm_srli_epi16(d, 1), vmask);
		}

		__m128i blended;
		if constexpr (Percent == 25) {
			blended = _mm_add_epi16(_mm_add_epi16(qdest, qsource), _mm_add_epi16(qsource, qsource));
		} else if constexpr (Percent == 75) {
			blended = _mm_add_epi16(_mm_add_epi16(_mm_add_epi16(qdest, qdest), qdest), qsource);
		} else {
			blended = _mm_add_epi16(qdest, qsource);
		}

		if constexpr (ZWrite) {
			Write_Z_SSE2(z_buff + index, (unsigned short)z_min, draw_mask);
		}

		_mm_storeu_si128((__m128i *)(dest + index), Blend_SSE2(draw_mask, blended, d));
	}

	Lucent_Scalar<Percent, AlphaLight, ZTest, ZWrite, Gate>(
		dest, source, index, length, z_min, z_buff, a_buff, table, mask, alpha_table);
}

#endif


#if defined(BLIT_SIMD_HAVE_AVX2)

template<int Percent, bool AlphaLight, bool ZTest, bool ZWrite, int Gate>
static BLIT_SIMD_NOINLINE void Lucent_Segment_AVX2(unsigned short * dest, unsigned char const * source, int length,
	int z_min, unsigned short * z_buff, unsigned short * a_buff,
	unsigned short const * table, unsigned short mask, unsigned short const * alpha_table)
{
	__m256i const all_ones = _mm256_set1_epi16((short)-1);
	__m256i const zero = _mm256_setzero_si256();
	__m256i const vmask = _mm256_set1_epi16((short)mask);

	int index = 0;
	for (; index + 16 <= length; index += 16) {
		auto lookup = [&](int lane) -> short {
			unsigned int const color = source[index + lane];
			if (color == 0) {
				return (short)table[0];
			}
			unsigned int index_value = color;
			if constexpr (AlphaLight) {
				index_value |= alpha_table[a_buff[index + lane]];
			}
			return (short)table[index_value];
		};

		__m256i const values = _mm256_setr_epi16(
			lookup(0), lookup(1), lookup(2), lookup(3),
			lookup(4), lookup(5), lookup(6), lookup(7),
			lookup(8), lookup(9), lookup(10), lookup(11),
			lookup(12), lookup(13), lookup(14), lookup(15));

		__m256i draw_mask = Nonzero_Mask_AVX2(source + index);
		if constexpr (Gate != 0) {
			__m256i const alpha_values = _mm256_loadu_si256((__m256i const *)(a_buff + index));
			__m256i const alpha_zero = _mm256_cmpeq_epi16(alpha_values, zero);
			__m256i const gate = (Gate == 1) ? _mm256_xor_si256(alpha_zero, all_ones) : alpha_zero;
			draw_mask = _mm256_and_si256(draw_mask, gate);
		}
		if constexpr (ZTest) {
			draw_mask = _mm256_and_si256(draw_mask, ZPass_AVX2(z_buff + index, z_min));
		}

		__m256i const d = _mm256_loadu_si256((__m256i const *)(dest + index));

		__m256i qsource;
		__m256i qdest;
		if constexpr (Percent == 25 || Percent == 75) {
			qsource = _mm256_and_si256(_mm256_srli_epi16(values, 2), vmask);
			qdest = _mm256_and_si256(_mm256_srli_epi16(d, 2), vmask);
		} else {
			qsource = _mm256_and_si256(_mm256_srli_epi16(values, 1), vmask);
			qdest = _mm256_and_si256(_mm256_srli_epi16(d, 1), vmask);
		}

		__m256i blended;
		if constexpr (Percent == 25) {
			blended = _mm256_add_epi16(_mm256_add_epi16(qdest, qsource), _mm256_add_epi16(qsource, qsource));
		} else if constexpr (Percent == 75) {
			blended = _mm256_add_epi16(_mm256_add_epi16(_mm256_add_epi16(qdest, qdest), qdest), qsource);
		} else {
			blended = _mm256_add_epi16(qdest, qsource);
		}

		if constexpr (ZWrite) {
			Write_Z_AVX2(z_buff + index, (unsigned short)z_min, draw_mask);
		}

		_mm256_storeu_si256((__m256i *)(dest + index), Blend_AVX2(draw_mask, blended, d));
	}

	Lucent_Scalar<Percent, AlphaLight, ZTest, ZWrite, Gate>(
		dest, source, index, length, z_min, z_buff, a_buff, table, mask, alpha_table);
}

#endif


template<int Percent, bool AlphaLight, bool ZTest, bool ZWrite, int Gate>
inline bool Lucent_Run(unsigned short * dest, void const * source, int length,
	int z_min, unsigned short * z_buff, unsigned short * a_buff,
	unsigned short const * table, unsigned short mask, unsigned short const * alpha_table)
{
#if !defined(BLIT_SIMD_HAVE_SSE2)
	(void)dest; (void)source; (void)length; (void)z_min; (void)z_buff; (void)a_buff;
	(void)table; (void)mask; (void)alpha_table;
	return false;
#else
	if (length <= 0) {
		return true;
	}

	BlitVectorPath const path = Blit_Get_Vector_Path();
	if (path == BLIT_VECTOR_SCALAR || length < 8) {
		return false;
	}
	bool const use_avx2 = path == BLIT_VECTOR_AVX2 && length >= 16;

	unsigned char const * const src = (unsigned char const *)source;
	int offset = 0;
	while (offset < length) {
		int chunk = length - offset;

		if constexpr (ZTest || ZWrite) {
			if (z_buff != nullptr && DepthBuffer != nullptr) {
				if (z_buff >= DepthBuffer->Get_Buffer_End()) {
					z_buff = Blit_Wrap_Z_Buffer(z_buff);
				}
				int const avail = (int)(DepthBuffer->Get_Buffer_End() - z_buff);
				if (avail < chunk) {
					chunk = avail;
				}
			}
		}

		if constexpr (AlphaLight || Gate != 0) {
			if (a_buff != nullptr && AlphaBuffer != nullptr) {
				if (a_buff >= AlphaBuffer->Get_Buffer_End()) {
					a_buff = Blit_Wrap_A_Buffer(a_buff);
				}
				int const avail = (int)(AlphaBuffer->Get_Buffer_End() - a_buff);
				if (avail < chunk) {
					chunk = avail;
				}
			}
		}

		if (chunk <= 0) {
			return false;
		}

		if (use_avx2) {
#if defined(BLIT_SIMD_HAVE_AVX2)
			Lucent_Segment_AVX2<Percent, AlphaLight, ZTest, ZWrite, Gate>(
				dest + offset, src + offset, chunk, z_min, z_buff, a_buff, table, mask, alpha_table);
#else
			Lucent_Segment_SSE2<Percent, AlphaLight, ZTest, ZWrite, Gate>(
				dest + offset, src + offset, chunk, z_min, z_buff, a_buff, table, mask, alpha_table);
#endif
		} else {
			Lucent_Segment_SSE2<Percent, AlphaLight, ZTest, ZWrite, Gate>(
				dest + offset, src + offset, chunk, z_min, z_buff, a_buff, table, mask, alpha_table);
		}

		offset += chunk;

		if constexpr (ZTest || ZWrite) {
			if (z_buff != nullptr) {
				z_buff += chunk;
				z_buff = Blit_Wrap_Z_Buffer(z_buff);
			}
		}
		if constexpr (AlphaLight || Gate != 0) {
			if (a_buff != nullptr) {
				a_buff += chunk;
				a_buff = Blit_Wrap_A_Buffer(a_buff);
			}
		}
	}

	return true;
#endif
}


/* --------------------------------------------------------------------------
 * Darken family: halve the destination color where the source pixel is set,
 * optionally depth tested and depth written.
 * -------------------------------------------------------------------------- */

template<bool Transparent, bool ZTest, bool ZWrite>
inline void Darken_Scalar(unsigned short * dest, unsigned char const * source, int start, int length,
	int z_min, unsigned short * z_buff, unsigned short mask)
{
	for (int i = start; i < length; ++i) {
		if constexpr (Transparent) {
			if (source[i] == 0) {
				continue;
			}
		}
		if constexpr (ZTest) {
			if (!(z_min < (int)z_buff[i])) {
				continue;
			}
		}

		dest[i] = (unsigned short)(((dest[i] >> 1) & mask));

		if constexpr (ZWrite) {
			z_buff[i] = (unsigned short)z_min;
		}
	}
}


#if defined(BLIT_SIMD_HAVE_SSE2)

template<bool Transparent, bool ZTest, bool ZWrite>
static BLIT_SIMD_NOINLINE void Darken_Segment_SSE2(unsigned short * dest, unsigned char const * source, int length,
	int z_min, unsigned short * z_buff, unsigned short mask)
{
	__m128i const all_ones = _mm_set1_epi16((short)-1);
	__m128i const vmask = _mm_set1_epi16((short)mask);

	int index = 0;
	for (; index + 8 <= length; index += 8) {
		__m128i draw_mask = all_ones;
		if constexpr (Transparent) {
			draw_mask = Nonzero_Mask_SSE2(source + index);
		}
		if constexpr (ZTest) {
			draw_mask = _mm_and_si128(draw_mask, ZPass_SSE2(z_buff + index, z_min));
		}

		__m128i const d = _mm_loadu_si128((__m128i const *)(dest + index));
		__m128i const darkened = _mm_and_si128(_mm_srli_epi16(d, 1), vmask);

		if constexpr (ZWrite) {
			Write_Z_SSE2(z_buff + index, (unsigned short)z_min, draw_mask);
		}

		_mm_storeu_si128((__m128i *)(dest + index), Blend_SSE2(draw_mask, darkened, d));
	}

	Darken_Scalar<Transparent, ZTest, ZWrite>(dest, source, index, length, z_min, z_buff, mask);
}

#endif


#if defined(BLIT_SIMD_HAVE_AVX2)

template<bool Transparent, bool ZTest, bool ZWrite>
static BLIT_SIMD_NOINLINE void Darken_Segment_AVX2(unsigned short * dest, unsigned char const * source, int length,
	int z_min, unsigned short * z_buff, unsigned short mask)
{
	__m256i const all_ones = _mm256_set1_epi16((short)-1);
	__m256i const vmask = _mm256_set1_epi16((short)mask);

	int index = 0;
	for (; index + 16 <= length; index += 16) {
		__m256i draw_mask = all_ones;
		if constexpr (Transparent) {
			draw_mask = Nonzero_Mask_AVX2(source + index);
		}
		if constexpr (ZTest) {
			draw_mask = _mm256_and_si256(draw_mask, ZPass_AVX2(z_buff + index, z_min));
		}

		__m256i const d = _mm256_loadu_si256((__m256i const *)(dest + index));
		__m256i const darkened = _mm256_and_si256(_mm256_srli_epi16(d, 1), vmask);

		if constexpr (ZWrite) {
			Write_Z_AVX2(z_buff + index, (unsigned short)z_min, draw_mask);
		}

		_mm256_storeu_si256((__m256i *)(dest + index), Blend_AVX2(draw_mask, darkened, d));
	}

	Darken_Scalar<Transparent, ZTest, ZWrite>(dest, source, index, length, z_min, z_buff, mask);
}

#endif


template<bool Transparent, bool ZTest, bool ZWrite>
inline bool Darken_Run(unsigned short * dest, void const * source, int length,
	int z_min, unsigned short * z_buff, unsigned short mask)
{
#if !defined(BLIT_SIMD_HAVE_SSE2)
	(void)dest; (void)source; (void)length; (void)z_min; (void)z_buff; (void)mask;
	return false;
#else
	if (length <= 0) {
		return true;
	}

	BlitVectorPath const path = Blit_Get_Vector_Path();
	if (path == BLIT_VECTOR_SCALAR || length < 8) {
		return false;
	}
	bool const use_avx2 = path == BLIT_VECTOR_AVX2 && length >= 16;

	unsigned char const * const src = (unsigned char const *)source;
	int offset = 0;
	while (offset < length) {
		int chunk = length - offset;

		if constexpr (ZTest || ZWrite) {
			if (z_buff != nullptr && DepthBuffer != nullptr) {
				if (z_buff >= DepthBuffer->Get_Buffer_End()) {
					z_buff = Blit_Wrap_Z_Buffer(z_buff);
				}
				int const avail = (int)(DepthBuffer->Get_Buffer_End() - z_buff);
				if (avail < chunk) {
					chunk = avail;
				}
			}
		}

		if (chunk <= 0) {
			return false;
		}

		if (use_avx2) {
#if defined(BLIT_SIMD_HAVE_AVX2)
			Darken_Segment_AVX2<Transparent, ZTest, ZWrite>(
				dest + offset, src + offset, chunk, z_min, z_buff, mask);
#else
			Darken_Segment_SSE2<Transparent, ZTest, ZWrite>(
				dest + offset, src + offset, chunk, z_min, z_buff, mask);
#endif
		} else {
			Darken_Segment_SSE2<Transparent, ZTest, ZWrite>(
				dest + offset, src + offset, chunk, z_min, z_buff, mask);
		}

		offset += chunk;

		if constexpr (ZTest || ZWrite) {
			if (z_buff != nullptr) {
				z_buff += chunk;
				z_buff = Blit_Wrap_Z_Buffer(z_buff);
			}
		}
	}

	return true;
#endif
}

}	// namespace BlitSimd
