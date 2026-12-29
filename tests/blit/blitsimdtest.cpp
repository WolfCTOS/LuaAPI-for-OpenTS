/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Compares every SIMD-enabled software blitter against its scalar path for unaligned
// pointers, tails of every length, transparent pixels, failed depth tests, and depth and
// alpha rings that wrap at different points.
//
// Needs no game data.

#include <algorithm>
#include <cstddef>
#include <cstring>
#include <functional>
#include <memory>
#include <utility>
#include <vector>

#include "abuffer.h"
#include "blitblit.h"
#include "blitsimd.h"
#include "rect.h"
#include "zbuffer.h"

#include "doctest/doctest.h"

namespace {

unsigned int Random_State = 2463534242u;


unsigned int Next_Random()
{
	Random_State ^= Random_State << 13;
	Random_State ^= Random_State >> 17;
	Random_State ^= Random_State << 5;
	return Random_State;
}


char const * Path_Name(BlitVectorPath path)
{
	switch (path) {
		case BLIT_VECTOR_SCALAR: return "scalar";
		case BLIT_VECTOR_SSE2: return "SSE2";
		case BLIT_VECTOR_AVX2: return "AVX2";
		default: return "auto";
	}
}


/// <summary>
/// Holds the depth and alpha rings a blit wraps through and makes them the active
/// global buffers for its lifetime.
/// </summary>
class Ring_Buffers {
	public:
		Ring_Buffers(int width, int height)
			: Width(width), Height(height),
			Depth(Rect(0, 0, width, height)),
			Alpha(Rect(0, 0, width, height))
		{
			DepthSize = Width * Height;
			ZStart = Depth.Get_Buffer_End() - DepthSize;
			AStart = Alpha.Get_Buffer_End() - DepthSize;
			DepthBuffer = &Depth;
			AlphaBuffer = &Alpha;
		}

		~Ring_Buffers()
		{
			DepthBuffer = nullptr;
			AlphaBuffer = nullptr;
		}

		int Width;
		int Height;
		int DepthSize = 0;
		ZBuffer Depth;
		ABuffer Alpha;
		unsigned short * ZStart = nullptr;
		unsigned short * AStart = nullptr;
};


struct Blit_Case {
	int Length;
	int Dest_Offset;
	int Source_Offset;
	int Z_Index;
	int A_Index;
	int ZMin;
	int AlphaLevel;
	int Warp_Offset;
};


struct Blit_Entry {
	char const * Name;
	std::function<std::unique_ptr<Blitter>()> Make;
};


struct Blit_Result {
	std::vector<unsigned short> Dest;
	std::vector<unsigned short> Z;
	std::vector<unsigned short> A;
};


int First_Difference(std::vector<unsigned short> const & expected, std::vector<unsigned short> const & got)
{
	size_t const count = expected.size() < got.size() ? expected.size() : got.size();
	for (size_t i = 0; i < count; ++i) {
		if (expected[i] != got[i]) {
			return (int)i;
		}
	}
	if (expected.size() != got.size()) {
		return (int)count;
	}
	return -1;
}


/// <summary>
/// Runs one blitter through every case with the scalar path, then repeats each case with
/// every supported SIMD path and requires the destination, depth and alpha buffers to match.
/// </summary>
void Check_Blitter(Blit_Entry const & entry, std::vector<Blit_Case> const & cases, int ring_width, int ring_height)
{
	Ring_Buffers ring(ring_width, ring_height);
	std::unique_ptr<Blitter> blitter = entry.Make();

	std::vector<unsigned short> z_initial(ring.DepthSize);
	std::vector<unsigned short> a_initial(ring.DepthSize);
	for (int i = 0; i < ring.DepthSize; ++i) {
		z_initial[i] = (unsigned short)Next_Random();
		a_initial[i] = (unsigned short)(Next_Random() % 256);
	}

	for (Blit_Case const & c : cases) {
		std::vector<unsigned char> source(c.Length + c.Source_Offset);
		for (unsigned char & byte : source) {
			unsigned int const r = Next_Random();
			byte = (r % 5 == 0) ? 0 : (unsigned char)(1 + r % 255);
		}

		std::vector<unsigned short> dest(c.Length + c.Dest_Offset);
		for (unsigned short & pixel : dest) {
			pixel = (unsigned short)Next_Random();
		}

		auto run = [&](BlitVectorPath path) -> Blit_Result {
			BlitSimd::Blit_Force_Vector_Path(path);
			std::memcpy(ring.ZStart, z_initial.data(), ring.DepthSize * sizeof(unsigned short));
			std::memcpy(ring.AStart, a_initial.data(), ring.DepthSize * sizeof(unsigned short));

			std::vector<unsigned short> d = dest;
			unsigned short * zp = ring.ZStart + c.Z_Index;
			unsigned short * ap = ring.AStart + c.A_Index;
			blitter->BlitForward(d.data() + c.Dest_Offset, source.data() + c.Source_Offset, c.Length,
				c.ZMin, zp, ap, c.AlphaLevel, c.Warp_Offset);

			Blit_Result result;
			result.Dest = std::move(d);
			result.Z.assign(ring.ZStart, ring.ZStart + ring.DepthSize);
			result.A.assign(ring.AStart, ring.AStart + ring.DepthSize);
			return result;
		};

		Blit_Result const expected = run(BLIT_VECTOR_SCALAR);

		std::vector<BlitVectorPath> paths;
		if (BlitSimd::Has_SSE2()) {
			paths.push_back(BLIT_VECTOR_SSE2);
		}
		if (BlitSimd::Has_AVX2()) {
			paths.push_back(BLIT_VECTOR_AVX2);
		}

		for (BlitVectorPath path : paths) {
			Blit_Result const got = run(path);

			int const dest_diff = First_Difference(expected.Dest, got.Dest);
			int const z_diff = First_Difference(expected.Z, got.Z);
			int const a_diff = First_Difference(expected.A, got.A);

			CHECK_MESSAGE(dest_diff < 0, entry.Name, " (", Path_Name(path),
				") destination differs at index ", dest_diff,
				" for length ", c.Length, ", dest offset ", c.Dest_Offset, ", source offset ", c.Source_Offset,
				", z index ", c.Z_Index, ", alpha index ", c.A_Index, ", z_min ", c.ZMin);
			CHECK_MESSAGE(z_diff < 0, entry.Name, " (", Path_Name(path),
				") depth differs at index ", z_diff,
				" for length ", c.Length, ", z index ", c.Z_Index, ", z_min ", c.ZMin);
			CHECK_MESSAGE(a_diff < 0, entry.Name, " (", Path_Name(path),
				") alpha differs at index ", a_diff,
				" for length ", c.Length, ", alpha index ", c.A_Index);
		}
	}

	BlitSimd::Blit_Force_Vector_Path(BLIT_VECTOR_AUTO);
}


std::vector<Blit_Case> Make_Cases()
{
	int const lengths[] = {
		0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 15, 16, 17, 23, 31, 32, 33, 47
	};
	int const depths[] = {-1, 0, 200, 32768, 65534, 65535};

	std::vector<Blit_Case> cases;
	int k = 0;
	for (int length : lengths) {
		// z and alpha start near the end of the 19x5 ring so a row crosses each boundary.
		cases.push_back({length, 0, 0, 86, 88, depths[k % 6], 1000, 0});
		cases.push_back({length, 1, 3, 86, 88, depths[(k + 2) % 6], 1500, 0});
		cases.push_back({length, 7, 5, 1, 2, depths[(k + 4) % 6], 500, 3});
		++k;
	}
	return cases;
}


std::vector<Blit_Entry> Make_Entries(unsigned short const * table, unsigned char const * remap, unsigned char const * const * remap_ptr)
{
	unsigned short const half = 0x7BEF;
	unsigned short const quarter = 0x39E7;

	std::vector<Blit_Entry> entries;
	#define ADD(name, make) entries.push_back({name, [=]() -> std::unique_ptr<Blitter> { return make; }})
	ADD("BlitPlainXlat", std::unique_ptr<Blitter>(new BlitPlainXlat<unsigned short>(table)));
	ADD("BlitPlainXlatAlpha", std::unique_ptr<Blitter>(new BlitPlainXlatAlpha<unsigned short>(table, 63)));
	ADD("BlitPlainXlatZRead", std::unique_ptr<Blitter>(new BlitPlainXlatZRead<unsigned short>(table)));
	ADD("BlitPlainXlatZReadWrite", std::unique_ptr<Blitter>(new BlitPlainXlatZReadWrite<unsigned short>(table)));
	ADD("BlitTransXlat", std::unique_ptr<Blitter>(new BlitTransXlat<unsigned short>(table)));
	ADD("BlitTransXlatAlpha", std::unique_ptr<Blitter>(new BlitTransXlatAlpha<unsigned short>(table, 63)));
	ADD("BlitTransXlatAlphaZRead", std::unique_ptr<Blitter>(new BlitTransXlatAlphaZRead<unsigned short>(table, 63)));
	ADD("BlitTransXlatAlphaZReadWrite", std::unique_ptr<Blitter>(new BlitTransXlatAlphaZReadWrite<unsigned short>(table, 63)));
	ADD("BlitTransXlatZRead", std::unique_ptr<Blitter>(new BlitTransXlatZRead<unsigned short>(table)));
	ADD("BlitTransXlatZReadWrite", std::unique_ptr<Blitter>(new BlitTransXlatZReadWrite<unsigned short>(table)));
	ADD("BlitTransRemapXlat", std::unique_ptr<Blitter>(new BlitTransRemapXlat<unsigned short>(remap, table)));
	ADD("BlitTransZRemapXlat", std::unique_ptr<Blitter>(new BlitTransZRemapXlat<unsigned short>(remap_ptr, table)));
	ADD("BlitTransZRemapXlatAlpha", std::unique_ptr<Blitter>(new BlitTransZRemapXlatAlpha<unsigned short>(remap_ptr, table, 63)));
	ADD("BlitTransZRemapXlatAlphaZRead", std::unique_ptr<Blitter>(new BlitTransZRemapXlatAlphaZRead<unsigned short>(remap_ptr, table, 63)));
	ADD("BlitTransZRemapXlatAlphaZReadWrite", std::unique_ptr<Blitter>(new BlitTransZRemapXlatAlphaZReadWrite<unsigned short>(remap_ptr, table, 63)));
	ADD("BlitTransZRemapXlatZRead", std::unique_ptr<Blitter>(new BlitTransZRemapXlatZRead<unsigned short>(remap_ptr, table)));
	ADD("BlitTransZRemapXlatZReadWrite", std::unique_ptr<Blitter>(new BlitTransZRemapXlatZReadWrite<unsigned short>(remap_ptr, table)));
	ADD("BlitTransDarken", std::unique_ptr<Blitter>(new BlitTransDarken<unsigned short>(half)));
	ADD("BlitTransDarkenZRead", std::unique_ptr<Blitter>(new BlitTransDarkenZRead<unsigned short>(half)));
	ADD("BlitTransDarkenZReadWrite", std::unique_ptr<Blitter>(new BlitTransDarkenZReadWrite<unsigned short>(half)));
	ADD("BlitDarken", std::unique_ptr<Blitter>(new BlitDarken<unsigned short>(half)));
	ADD("BlitTransLucent50", std::unique_ptr<Blitter>(new BlitTransLucent50<unsigned short>(table, half)));
	ADD("BlitTransLucent50Alpha", std::unique_ptr<Blitter>(new BlitTransLucent50Alpha<unsigned short>(table, 63, half)));
	ADD("BlitTransLucent50AlphaZRead", std::unique_ptr<Blitter>(new BlitTransLucent50AlphaZRead<unsigned short>(table, 63, half)));
	ADD("BlitTransLucent50AlphaZReadWrite", std::unique_ptr<Blitter>(new BlitTransLucent50AlphaZReadWrite<unsigned short>(table, 63, half)));
	ADD("BlitTransLucent50ZRead", std::unique_ptr<Blitter>(new BlitTransLucent50ZRead<unsigned short>(table, half)));
	ADD("BlitTransLucent50ZReadWrite", std::unique_ptr<Blitter>(new BlitTransLucent50ZReadWrite<unsigned short>(table, half)));
	ADD("BlitTranslucent50NonzeroAlpha", std::unique_ptr<Blitter>(new BlitTranslucent50NonzeroAlpha<unsigned short>(table, half)));
	ADD("BlitTranslucent50ZeroAlpha", std::unique_ptr<Blitter>(new BlitTranslucent50ZeroAlpha<unsigned short>(table, half)));
	ADD("BlitTransLucent25", std::unique_ptr<Blitter>(new BlitTransLucent25<unsigned short>(table, quarter)));
	ADD("BlitTransLucent25Alpha", std::unique_ptr<Blitter>(new BlitTransLucent25Alpha<unsigned short>(table, 63, quarter)));
	ADD("BlitTransLucent25AlphaZRead", std::unique_ptr<Blitter>(new BlitTransLucent25AlphaZRead<unsigned short>(table, 63, quarter)));
	ADD("BlitTransLucent25AlphaZReadWrite", std::unique_ptr<Blitter>(new BlitTransLucent25AlphaZReadWrite<unsigned short>(table, 63, quarter)));
	ADD("BlitTransLucent25ZRead", std::unique_ptr<Blitter>(new BlitTransLucent25ZRead<unsigned short>(table, quarter)));
	ADD("BlitTransLucent25ZReadWrite", std::unique_ptr<Blitter>(new BlitTransLucent25ZReadWrite<unsigned short>(table, quarter)));
	ADD("BlitTransLucent75", std::unique_ptr<Blitter>(new BlitTransLucent75<unsigned short>(table, quarter)));
	ADD("BlitTransLucent75Alpha", std::unique_ptr<Blitter>(new BlitTransLucent75Alpha<unsigned short>(table, 63, quarter)));
	ADD("BlitTransLucent75AlphaZRead", std::unique_ptr<Blitter>(new BlitTransLucent75AlphaZRead<unsigned short>(table, 63, quarter)));
	ADD("BlitTransLucent75AlphaZReadWrite", std::unique_ptr<Blitter>(new BlitTransLucent75AlphaZReadWrite<unsigned short>(table, 63, quarter)));
	ADD("BlitTransLucent75ZRead", std::unique_ptr<Blitter>(new BlitTransLucent75ZRead<unsigned short>(table, quarter)));
	ADD("BlitTransLucent75ZReadWrite", std::unique_ptr<Blitter>(new BlitTransLucent75ZReadWrite<unsigned short>(table, quarter)));
	ADD("BlitTranslucent75NonzeroAlpha", std::unique_ptr<Blitter>(new BlitTranslucent75NonzeroAlpha<unsigned short>(table, quarter)));
	ADD("BlitTranslucent75ZeroAlpha", std::unique_ptr<Blitter>(new BlitTranslucent75ZeroAlpha<unsigned short>(table, quarter)));
	#undef ADD
	return entries;
}

}	// namespace


TEST_CASE("the vector path honors the forced path and only selects supported paths")
{
	BlitSimd::Blit_Force_Vector_Path(BLIT_VECTOR_SCALAR);
	CHECK(BlitSimd::Blit_Get_Vector_Path() == BLIT_VECTOR_SCALAR);

	BlitSimd::Blit_Force_Vector_Path(BLIT_VECTOR_SSE2);
	if (BlitSimd::Has_SSE2()) {
		CHECK(BlitSimd::Blit_Get_Vector_Path() == BLIT_VECTOR_SSE2);
	} else {
		CHECK(BlitSimd::Blit_Get_Vector_Path() == BLIT_VECTOR_SCALAR);
	}

	BlitSimd::Blit_Force_Vector_Path(BLIT_VECTOR_AVX2);
	if (BlitSimd::Has_AVX2()) {
		CHECK(BlitSimd::Blit_Get_Vector_Path() == BLIT_VECTOR_AVX2);
	} else if (BlitSimd::Has_SSE2()) {
		CHECK(BlitSimd::Blit_Get_Vector_Path() == BLIT_VECTOR_SSE2);
	} else {
		CHECK(BlitSimd::Blit_Get_Vector_Path() == BLIT_VECTOR_SCALAR);
	}

	BlitSimd::Blit_Force_Vector_Path(BLIT_VECTOR_AUTO);
	CHECK(BlitSimd::Blit_Get_Vector_Path() == (BlitSimd::Has_AVX2() ? BLIT_VECTOR_AVX2 :
		(BlitSimd::Has_SSE2() ? BLIT_VECTOR_SSE2 : BLIT_VECTOR_SCALAR)));
}


TEST_CASE("the software blitter families match the scalar path for alignment, tails and wrapped buffers")
{
	static unsigned short table[256 * 63];
	static unsigned char remap[256];
	static unsigned char const * remap_ptr = remap;

	for (int i = 0; i < 256 * 63; ++i) {
		table[i] = (unsigned short)(i * 257 + 13);
	}
	for (int i = 0; i < 256; ++i) {
		remap[i] = (unsigned char)((i * 37 + 11) & 0xFF);
	}

	std::vector<Blit_Entry> const entries = Make_Entries(table, remap, &remap_ptr);
	std::vector<Blit_Case> const cases = Make_Cases();

	for (Blit_Entry const & entry : entries) {
		Check_Blitter(entry, cases, 19, 5);
	}
}


TEST_CASE("small rings wrap several times within one blit")
{
	static unsigned short table[256 * 63];
	static unsigned char remap[256];
	static unsigned char const * remap_ptr = remap;

	for (int i = 0; i < 256 * 63; ++i) {
		table[i] = (unsigned short)(i * 257 + 13);
	}
	for (int i = 0; i < 256; ++i) {
		remap[i] = (unsigned char)((i * 37 + 11) & 0xFF);
	}

	std::vector<Blit_Case> const cases = {
		{47, 0, 0, 13, 14, 32768, 1000, 0},
		{33, 1, 3, 20, 19, 0, 1500, 0},
		{63, 7, 5, 15, 16, 65534, 500, 0},
	};

	Check_Blitter({"BlitTransZRemapXlat", [&]() -> std::unique_ptr<Blitter> {
		return std::unique_ptr<Blitter>(new BlitTransZRemapXlat<unsigned short>(&remap_ptr, table));
	}}, cases, 7, 3);
	Check_Blitter({"BlitTransXlatZReadWrite", [&]() -> std::unique_ptr<Blitter> {
		return std::unique_ptr<Blitter>(new BlitTransXlatZReadWrite<unsigned short>(table));
	}}, cases, 7, 3);
	Check_Blitter({"BlitTransLucent50AlphaZReadWrite", [&]() -> std::unique_ptr<Blitter> {
		return std::unique_ptr<Blitter>(new BlitTransLucent50AlphaZReadWrite<unsigned short>(table, 63, 0x7BEF));
	}}, cases, 7, 3);
	Check_Blitter({"BlitTransDarkenZReadWrite", [&]() -> std::unique_ptr<Blitter> {
		return std::unique_ptr<Blitter>(new BlitTransDarkenZReadWrite<unsigned short>(0x7BEF));
	}}, cases, 7, 3);
}


TEST_CASE("transparent pixels and failed depth tests keep destination and depth values")
{
	static unsigned short table[256];
	static unsigned char remap[256];
	static unsigned char const * remap_ptr = remap;
	for (int i = 0; i < 256; ++i) {
		table[i] = (unsigned short)(0x0101 * (i + 1));
		remap[i] = (unsigned char)((i * 17 + 3) & 0xFF);
	}

	int const ring_width = 8;
	int const ring_height = 2;
	int const ring_size = ring_width * ring_height;
	int const length = 12;
	int const dest_offset = 2;
	int const source_offset = 1;
	int const z_index = 13;
	int const z_min = 300;

	Ring_Buffers ring(ring_width, ring_height);

	std::vector<unsigned short> z_initial = {
		100, 400, 300, 301, 299, 65535, 0, 512,
		1024, 250, 350, 400, 500, 200, 600, 700
	};
	std::vector<unsigned short> a_initial(ring_size, 0);

	std::vector<unsigned char> source = {9, 0, 1, 2, 0, 3, 4, 5, 0, 6, 7, 8, 9};
	std::vector<unsigned short> dest = {
		0x1111, 0x2222, 0x3333, 0x4444, 0x5555, 0x6666, 0x7777,
		0x8888, 0x9999, 0xAAAA, 0xBBBB, 0xCCCC, 0xDDDD, 0xEEEE, 0xFFFF
	};
	std::vector<unsigned short> expected_dest = dest;
	std::vector<unsigned short> expected_z = z_initial;

	for (int i = 0; i < length; ++i) {
		int const zi = (z_index + i) % ring_size;
		unsigned char const color = source[source_offset + i];
		if (z_min < (int)z_initial[zi] && color != 0) {
			expected_dest[dest_offset + i] = table[remap[color]];
			expected_z[zi] = (unsigned short)z_min;
		}
	}

	BlitTransZRemapXlatZReadWrite<unsigned short> blitter(&remap_ptr, table);

	std::vector<BlitVectorPath> paths;
	paths.push_back(BLIT_VECTOR_SCALAR);
	if (BlitSimd::Has_SSE2()) {
		paths.push_back(BLIT_VECTOR_SSE2);
	}
	if (BlitSimd::Has_AVX2()) {
		paths.push_back(BLIT_VECTOR_AVX2);
	}

	for (BlitVectorPath path : paths) {
		BlitSimd::Blit_Force_Vector_Path(path);
		std::memcpy(ring.ZStart, z_initial.data(), ring_size * sizeof(unsigned short));
		std::memcpy(ring.AStart, a_initial.data(), ring_size * sizeof(unsigned short));
		std::vector<unsigned short> d = dest;
		blitter.BlitForward(d.data() + dest_offset, source.data() + source_offset, length,
			z_min, ring.ZStart + z_index, ring.AStart, 1000);

		CHECK_MESSAGE(d == expected_dest, "destination differs on ", Path_Name(path));
		CHECK_MESSAGE(std::equal(expected_z.begin(), expected_z.end(), ring.ZStart), "depth differs on ", Path_Name(path));
	}
	BlitSimd::Blit_Force_Vector_Path(BLIT_VECTOR_AUTO);

	// The visible transparent pixels at 0 and 3 stay untouched.
	CHECK(source[source_offset + 0] == 0);
	CHECK(source[source_offset + 3] == 0);
	CHECK(expected_dest[dest_offset + 0] == dest[dest_offset + 0]);
	CHECK(expected_dest[dest_offset + 3] == dest[dest_offset + 3]);

	// Pixel 5 is opaque but its depth equals z_min, so both its color and depth stay untouched.
	CHECK(source[source_offset + 5] != 0);
	CHECK(z_initial[(z_index + 5) % ring_size] == z_min);
	CHECK(expected_dest[dest_offset + 5] == dest[dest_offset + 5]);
	CHECK(expected_z[(z_index + 5) % ring_size] == z_initial[(z_index + 5) % ring_size]);
}


TEST_CASE("depth and alpha pointers wrap at their own boundaries")
{
	static unsigned short table[256 * 63];
	static unsigned char remap[256];
	static unsigned char const * remap_ptr = remap;
	for (int i = 0; i < 256 * 63; ++i) {
		table[i] = (unsigned short)(i * 257 + 13);
	}
	for (int i = 0; i < 256; ++i) {
		remap[i] = (unsigned char)((i * 37 + 11) & 0xFF);
	}

	int const ring_width = 8;
	int const ring_height = 2;
	int const ring_size = ring_width * ring_height;
	int const length = 21;
	int const z_index = 13;
	int const a_index = 14;
	int const z_min = 256;

	Ring_Buffers ring(ring_width, ring_height);
	std::vector<unsigned short> z_initial(ring_size);
	std::vector<unsigned short> a_initial(ring_size);
	for (int i = 0; i < ring_size; ++i) {
		z_initial[i] = (unsigned short)((i % 4 == 0) ? 100 : 400 + i);
		a_initial[i] = (unsigned short)((i * 13) % 256);
	}

	std::vector<unsigned char> source(length);
	for (int i = 0; i < length; ++i) {
		source[i] = (unsigned char)((i % 7 == 0) ? 0 : 1 + (i * 19) % 255);
	}
	std::vector<unsigned short> dest(length);
	for (int i = 0; i < length; ++i) {
		dest[i] = (unsigned short)(0x1234 + i * 0x0101);
	}

	BlitTransLucent50AlphaZReadWrite<unsigned short> blitter(table, 63, 0x7BEF);

	auto run = [&](BlitVectorPath path) -> Blit_Result {
		BlitSimd::Blit_Force_Vector_Path(path);
		std::memcpy(ring.ZStart, z_initial.data(), ring_size * sizeof(unsigned short));
		std::memcpy(ring.AStart, a_initial.data(), ring_size * sizeof(unsigned short));
		std::vector<unsigned short> d = dest;
		blitter.BlitForward(d.data(), source.data(), length, z_min,
			ring.ZStart + z_index, ring.AStart + a_index, 1000);
		Blit_Result result;
		result.Dest = std::move(d);
		result.Z.assign(ring.ZStart, ring.ZStart + ring_size);
		result.A.assign(ring.AStart, ring.AStart + ring_size);
		return result;
	};

	Blit_Result const expected = run(BLIT_VECTOR_SCALAR);
	CHECK(expected.Dest != dest);
	CHECK(expected.Z != z_initial);

	std::vector<BlitVectorPath> paths;
	if (BlitSimd::Has_SSE2()) {
		paths.push_back(BLIT_VECTOR_SSE2);
	}
	if (BlitSimd::Has_AVX2()) {
		paths.push_back(BLIT_VECTOR_AVX2);
	}
	for (BlitVectorPath path : paths) {
		Blit_Result const got = run(path);
		CHECK_MESSAGE(got.Dest == expected.Dest, "destination differs on ", Path_Name(path));
		CHECK_MESSAGE(got.Z == expected.Z, "depth differs on ", Path_Name(path));
		CHECK_MESSAGE(got.A == expected.A, "alpha differs on ", Path_Name(path));
	}
	BlitSimd::Blit_Force_Vector_Path(BLIT_VECTOR_AUTO);
}
