/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Measures each SIMD-enabled blitter against its scalar loop with the scalar, SSE2 and
// AVX2 paths forced in turn. The source is 25% transparent pixels, the destination is a
// 1024-pixel row with a one-pixel offset, and the depth and alpha rings are large enough
// not to wrap. Depth-reading kernels use z_min = 32768 against mixed depths; depth-writing
// kernels use z_min = -1 so every pixel keeps passing after it writes its depth. Each path
// runs 7 trials of 10000 calls and the best trial is reported in nanoseconds per pixel.
//
// Build with: cmake --build <build> --target BlitSimdBench --config Release
//
// Needs no game data.

#include "always.h"
#include "blitblit.h"
#include "blitsimd.h"

#include <windows.h>

#include <cstdio>
#include <memory>
#include <vector>

namespace {

unsigned int Random_State = 123456789u;


unsigned int Next_Random()
{
	Random_State ^= Random_State << 13;
	Random_State ^= Random_State >> 17;
	Random_State ^= Random_State << 5;
	return Random_State;
}


int const WIDTH = 1024;
int const RING_W = 1024;
int const RING_H = 4;
int const ITERATIONS = 10000;
int const TRIALS = 7;

unsigned short Table[256 * 63];
unsigned char Remap[256];
unsigned char const * RemapPtr = Remap;


struct Entry {
	char const * Name;
	std::unique_ptr<Blitter> (*Make)();
	bool Uses_Z;
	bool Uses_A;
	int ZMin;
};


template<class T, class... Args>
std::unique_ptr<Blitter> Make(Args... args)
{
	return std::unique_ptr<Blitter>(new T(args...));
}


std::vector<Entry> Build_Entries()
{
	std::vector<Entry> entries;
	#define ADD(name, make, uses_z, uses_a, zmin) entries.push_back({name, []() -> std::unique_ptr<Blitter> { return make; }, uses_z, uses_a, zmin})
	ADD("BlitPlainXlat", Make<BlitPlainXlat<unsigned short>>(Table), false, false, 32768);
	ADD("BlitPlainXlatAlpha", Make<BlitPlainXlatAlpha<unsigned short>>(Table, 63), false, true, 32768);
	ADD("BlitPlainXlatZRead", Make<BlitPlainXlatZRead<unsigned short>>(Table), true, false, 32768);
	ADD("BlitPlainXlatZReadWrite", Make<BlitPlainXlatZReadWrite<unsigned short>>(Table), true, false, -1);
	ADD("BlitTransXlat", Make<BlitTransXlat<unsigned short>>(Table), false, false, 32768);
	ADD("BlitTransXlatAlpha", Make<BlitTransXlatAlpha<unsigned short>>(Table, 63), false, true, 32768);
	ADD("BlitTransXlatAlphaZRead", Make<BlitTransXlatAlphaZRead<unsigned short>>(Table, 63), true, true, 32768);
	ADD("BlitTransXlatAlphaZReadWrite", Make<BlitTransXlatAlphaZReadWrite<unsigned short>>(Table, 63), true, true, -1);
	ADD("BlitTransXlatZRead", Make<BlitTransXlatZRead<unsigned short>>(Table), true, false, 32768);
	ADD("BlitTransXlatZReadWrite", Make<BlitTransXlatZReadWrite<unsigned short>>(Table), true, false, -1);
	ADD("BlitTransRemapXlat", Make<BlitTransRemapXlat<unsigned short>>(Remap, Table), false, false, 32768);
	ADD("BlitTransZRemapXlat", Make<BlitTransZRemapXlat<unsigned short>>(&RemapPtr, Table), false, false, 32768);
	ADD("BlitTransZRemapXlatAlpha", Make<BlitTransZRemapXlatAlpha<unsigned short>>(&RemapPtr, Table, 63), false, true, 32768);
	ADD("BlitTransZRemapXlatAlphaZRead", Make<BlitTransZRemapXlatAlphaZRead<unsigned short>>(&RemapPtr, Table, 63), true, true, 32768);
	ADD("BlitTransZRemapXlatAlphaZReadWrite", Make<BlitTransZRemapXlatAlphaZReadWrite<unsigned short>>(&RemapPtr, Table, 63), true, true, -1);
	ADD("BlitTransZRemapXlatZRead", Make<BlitTransZRemapXlatZRead<unsigned short>>(&RemapPtr, Table), true, false, 32768);
	ADD("BlitTransZRemapXlatZReadWrite", Make<BlitTransZRemapXlatZReadWrite<unsigned short>>(&RemapPtr, Table), true, false, -1);
	ADD("BlitTransDarken", Make<BlitTransDarken<unsigned short>>((unsigned short)0x7BEF), false, false, 32768);
	ADD("BlitTransDarkenZRead", Make<BlitTransDarkenZRead<unsigned short>>((unsigned short)0x7BEF), true, false, 32768);
	ADD("BlitTransDarkenZReadWrite", Make<BlitTransDarkenZReadWrite<unsigned short>>((unsigned short)0x7BEF), true, false, -1);
	ADD("BlitDarken", Make<BlitDarken<unsigned short>>((unsigned short)0x7BEF), false, false, 32768);
	ADD("BlitTransLucent50", Make<BlitTransLucent50<unsigned short>>(Table, (unsigned short)0x7BEF), false, false, 32768);
	ADD("BlitTransLucent50Alpha", Make<BlitTransLucent50Alpha<unsigned short>>(Table, 63, (unsigned short)0x7BEF), false, true, 32768);
	ADD("BlitTransLucent50AlphaZRead", Make<BlitTransLucent50AlphaZRead<unsigned short>>(Table, 63, (unsigned short)0x7BEF), true, true, 32768);
	ADD("BlitTransLucent50AlphaZReadWrite", Make<BlitTransLucent50AlphaZReadWrite<unsigned short>>(Table, 63, (unsigned short)0x7BEF), true, true, -1);
	ADD("BlitTransLucent50ZRead", Make<BlitTransLucent50ZRead<unsigned short>>(Table, (unsigned short)0x7BEF), true, false, 32768);
	ADD("BlitTransLucent50ZReadWrite", Make<BlitTransLucent50ZReadWrite<unsigned short>>(Table, (unsigned short)0x7BEF), true, false, -1);
	ADD("BlitTranslucent50NonzeroAlpha", Make<BlitTranslucent50NonzeroAlpha<unsigned short>>(Table, (unsigned short)0x7BEF), false, true, 32768);
	ADD("BlitTranslucent50ZeroAlpha", Make<BlitTranslucent50ZeroAlpha<unsigned short>>(Table, (unsigned short)0x7BEF), false, true, 32768);
	ADD("BlitTransLucent25", Make<BlitTransLucent25<unsigned short>>(Table, (unsigned short)0x39E7), false, false, 32768);
	ADD("BlitTransLucent25Alpha", Make<BlitTransLucent25Alpha<unsigned short>>(Table, 63, (unsigned short)0x39E7), false, true, 32768);
	ADD("BlitTransLucent25AlphaZRead", Make<BlitTransLucent25AlphaZRead<unsigned short>>(Table, 63, (unsigned short)0x39E7), true, true, 32768);
	ADD("BlitTransLucent25AlphaZReadWrite", Make<BlitTransLucent25AlphaZReadWrite<unsigned short>>(Table, 63, (unsigned short)0x39E7), true, true, -1);
	ADD("BlitTransLucent25ZRead", Make<BlitTransLucent25ZRead<unsigned short>>(Table, (unsigned short)0x39E7), true, false, 32768);
	ADD("BlitTransLucent25ZReadWrite", Make<BlitTransLucent25ZReadWrite<unsigned short>>(Table, (unsigned short)0x39E7), true, false, -1);
	ADD("BlitTransLucent75", Make<BlitTransLucent75<unsigned short>>(Table, (unsigned short)0x39E7), false, false, 32768);
	ADD("BlitTransLucent75Alpha", Make<BlitTransLucent75Alpha<unsigned short>>(Table, 63, (unsigned short)0x39E7), false, true, 32768);
	ADD("BlitTransLucent75AlphaZRead", Make<BlitTransLucent75AlphaZRead<unsigned short>>(Table, 63, (unsigned short)0x39E7), true, true, 32768);
	ADD("BlitTransLucent75AlphaZReadWrite", Make<BlitTransLucent75AlphaZReadWrite<unsigned short>>(Table, 63, (unsigned short)0x39E7), true, true, -1);
	ADD("BlitTransLucent75ZRead", Make<BlitTransLucent75ZRead<unsigned short>>(Table, (unsigned short)0x39E7), true, false, 32768);
	ADD("BlitTransLucent75ZReadWrite", Make<BlitTransLucent75ZReadWrite<unsigned short>>(Table, (unsigned short)0x39E7), true, false, -1);
	ADD("BlitTranslucent75NonzeroAlpha", Make<BlitTranslucent75NonzeroAlpha<unsigned short>>(Table, (unsigned short)0x39E7), false, true, 32768);
	ADD("BlitTranslucent75ZeroAlpha", Make<BlitTranslucent75ZeroAlpha<unsigned short>>(Table, (unsigned short)0x39E7), false, true, 32768);
	#undef ADD
	return entries;
}


double Measure(Blitter const & blitter, Entry const & entry, BlitVectorPath path,
	unsigned short * dest, unsigned char const * source, unsigned short * zptr, unsigned short * aptr)
{
	BlitSimd::Blit_Force_Vector_Path(path);

	for (int i = 0; i < 1000; ++i) {
		blitter.BlitForward(dest, source, WIDTH, entry.ZMin,
			entry.Uses_Z ? zptr : nullptr, entry.Uses_A ? aptr : nullptr, 1000, 0);
	}

	double best = 0.0;
	for (int trial = 0; trial < TRIALS; ++trial) {
		LARGE_INTEGER freq, start, end;
		QueryPerformanceFrequency(&freq);
		QueryPerformanceCounter(&start);
		for (int i = 0; i < ITERATIONS; ++i) {
			blitter.BlitForward(dest, source, WIDTH, entry.ZMin,
				entry.Uses_Z ? zptr : nullptr, entry.Uses_A ? aptr : nullptr, 1000, 0);
		}
		QueryPerformanceCounter(&end);

		double const seconds = (double)(end.QuadPart - start.QuadPart) / (double)freq.QuadPart;
		double const ns = seconds / ((double)ITERATIONS * (double)WIDTH) * 1e9;
		if (best == 0.0 || ns < best) {
			best = ns;
		}
	}

	// Keep the compiler from removing the work.
	volatile unsigned short sink = dest[0];
	(void)sink;
	return best;
}

}	// namespace


int main()
{
	for (int i = 0; i < 256 * 63; ++i) {
		Table[i] = (unsigned short)(i * 257 + 13);
	}
	for (int i = 0; i < 256; ++i) {
		Remap[i] = (unsigned char)((i * 37 + 11) & 0xFF);
	}

	ZBuffer depth(Rect(0, 0, RING_W, RING_H));
	ABuffer alpha(Rect(0, 0, RING_W, RING_H));
	DepthBuffer = &depth;
	AlphaBuffer = &alpha;

	int const ring_size = RING_W * RING_H;
	unsigned short * zstart = depth.Get_Buffer_End() - ring_size;
	unsigned short * astart = alpha.Get_Buffer_End() - ring_size;
	for (int i = 0; i < ring_size; ++i) {
		zstart[i] = (unsigned short)(Next_Random() & 0xFFFF);
		astart[i] = (unsigned short)(Next_Random() % 256);
	}

	std::vector<unsigned short> dest(WIDTH + 16);
	std::vector<unsigned char> source(WIDTH + 16);
	for (int i = 0; i < WIDTH + 16; ++i) {
		dest[i] = (unsigned short)Next_Random();
		source[i] = (i % 4 == 0) ? 0 : (unsigned char)(1 + (Next_Random() % 255));
	}

	unsigned short * dptr = dest.data() + 1;
	unsigned char const * sptr = source.data() + 3;
	unsigned short * zptr = zstart + 8;
	unsigned short * aptr = astart + 7;

	std::printf("SSE2=%d AVX2=%d auto=%d\n",
		(int)BlitSimd::Has_SSE2(), (int)BlitSimd::Has_AVX2(), (int)BlitSimd::Blit_Get_Vector_Path());
	std::printf("%-36s %10s %10s %10s %8s %8s\n",
		"blitter", "scalar_ns", "sse2_ns", "avx2_ns", "sse2_x", "avx2_x");

	for (Entry const & entry : Build_Entries()) {
		std::unique_ptr<Blitter> blitter(entry.Make());

		double const scalar = Measure(*blitter, entry, BLIT_VECTOR_SCALAR, dptr, sptr, zptr, aptr);
		double const sse2 = Measure(*blitter, entry, BLIT_VECTOR_SSE2, dptr, sptr, zptr, aptr);
		double const avx2 = BlitSimd::Has_AVX2()
			? Measure(*blitter, entry, BLIT_VECTOR_AVX2, dptr, sptr, zptr, aptr)
			: 0.0;

		std::printf("%-36s %10.3f %10.3f %10.3f %8.2f %8.2f\n", entry.Name,
			scalar, sse2, avx2, scalar / sse2, avx2 > 0.0 ? scalar / avx2 : 0.0);
	}

	BlitSimd::Blit_Force_Vector_Path(BLIT_VECTOR_AUTO);
	DepthBuffer = nullptr;
	AlphaBuffer = nullptr;
	return 0;
}
