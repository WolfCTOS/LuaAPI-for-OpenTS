/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Exercises the shroud and fog art fingerprint and shape-file validation without the engine.

#include "artfingerprint.h"

#include "doctest/doctest.h"

#include <array>
#include <cstdint>
#include <cstring>
#include <span>
#include <vector>


namespace
{
	using Bytes = std::vector<std::uint8_t>;

	struct Header
	{
		std::int16_t Flags;
		std::int16_t Width;
		std::int16_t Height;
		std::int16_t Count;
	};

	struct Record
	{
		std::int16_t X;
		std::int16_t Y;
		std::int16_t Width;
		std::int16_t Height;
		std::int16_t Flags;
		std::int16_t Size;
		std::uint8_t Color[3];
		std::uint8_t Unused[5];
		std::int32_t Data;
	};

	static_assert(sizeof(Header) == 8, "the SHP header is 8 bytes");
	static_assert(sizeof(Record) == 24, "a SHP frame record is 24 bytes");

	constexpr std::int16_t SFLAG_RLE = 0x02;


	template<typename T>
	void Append(Bytes & bytes, T const & value)
	{
		std::uint8_t const * first = reinterpret_cast<std::uint8_t const *>(&value);
		bytes.insert(bytes.end(), first, first + sizeof(value));
	}


	// One 2x2 frame at offset 32, followed by four pixels.
	Bytes Shape_File(std::uint8_t pixel = 1)
	{
		Header header = {0, 2, 2, 1};
		Record record = {0, 0, 2, 2, 0, 0, {1, 2, 3}, {0, 0, 0, 0, 0}, static_cast<std::int32_t>(sizeof(Header) + sizeof(Record))};
		Bytes bytes;
		Append(bytes, header);
		Append(bytes, record);
		for (int index = 0; index < 4; index++) {
			bytes.push_back(pixel);
		}
		return(bytes);
	}


	std::span<std::uint8_t const> Span(Bytes const & bytes)
	{
		return(std::span<std::uint8_t const>(bytes.data(), bytes.size()));
	}
}


TEST_CASE("the fingerprint format is versioned and carries two SHA-256 digests")
{
	CHECK(ShroudArt::CHECK_VERSION == 1u);
	CHECK(ShroudArt::DIGEST_SIZE == 32u);
	CHECK(sizeof(ShroudArt::Fingerprint) == 68u);

	ShroudArt::Digest shroud = {};
	ShroudArt::Digest fog = {};
	shroud[0] = 0x11;
	fog[0] = 0x22;
	ShroudArt::Fingerprint fingerprint = ShroudArt::Make_Fingerprint(shroud, fog);
	CHECK(fingerprint.Is_Supported());
	CHECK(fingerprint.Version == ShroudArt::CHECK_VERSION);
	CHECK(fingerprint.Shroud == shroud);
	CHECK(fingerprint.Fog == fog);
}


TEST_CASE("fingerprints match only when both peers support the check and both digests are equal")
{
	ShroudArt::Digest shroud = {};
	ShroudArt::Digest fog = {};
	shroud[0] = 1;
	fog[0] = 2;
	ShroudArt::Fingerprint one = ShroudArt::Make_Fingerprint(shroud, fog);
	ShroudArt::Fingerprint same = ShroudArt::Make_Fingerprint(shroud, fog);
	CHECK(one.Matches(same));

	ShroudArt::Digest other_shroud = shroud;
	other_shroud[0] = 3;
	CHECK_FALSE(one.Matches(ShroudArt::Make_Fingerprint(other_shroud, fog)));

	ShroudArt::Digest other_fog = fog;
	other_fog[0] = 4;
	CHECK_FALSE(one.Matches(ShroudArt::Make_Fingerprint(shroud, other_fog)));

	ShroudArt::Fingerprint unsupported = same;
	unsupported.Version = 0;
	CHECK_FALSE(unsupported.Is_Supported());
	CHECK_FALSE(one.Matches(unsupported));
	CHECK_FALSE(unsupported.Matches(one));
	CHECK(one != unsupported);
}


TEST_CASE("a shape file digest changes with state, bytes and length")
{
	Bytes first = Shape_File(1);
	Bytes same = Shape_File(1);
	Bytes pixel_changed = Shape_File(2);
	Bytes longer = first;
	longer.push_back(0);

	ShroudArt::Digest const present = ShroudArt::Digest_File(ShroudArt::FileState::PRESENT, Span(first));
	CHECK(present == ShroudArt::Digest_File(ShroudArt::FileState::PRESENT, Span(same)));
	CHECK(present != ShroudArt::Digest_File(ShroudArt::FileState::PRESENT, Span(pixel_changed)));
	CHECK(present != ShroudArt::Digest_File(ShroudArt::FileState::PRESENT, Span(longer)));

	ShroudArt::Digest const missing = ShroudArt::Digest_File(ShroudArt::FileState::MISSING, {});
	ShroudArt::Digest const malformed = ShroudArt::Digest_File(ShroudArt::FileState::MALFORMED, {});
	ShroudArt::Digest const empty = ShroudArt::Digest_File(ShroudArt::FileState::PRESENT, {});
	CHECK(missing != malformed);
	CHECK(missing != empty);
	CHECK(malformed != empty);
}


TEST_CASE("a shape file needs a complete header, record table and pixel data")
{
	Bytes valid = Shape_File();
	CHECK(ShroudArt::Validate_Shape_Data(Span(valid)));

	CHECK_FALSE(ShroudArt::Validate_Shape_Data(std::span<std::uint8_t const>()));

	Bytes short_header(valid.begin(), valid.begin() + 7);
	CHECK_FALSE(ShroudArt::Validate_Shape_Data(Span(short_header)));

	Bytes truncated(valid.begin(), valid.end() - 1);
	CHECK_FALSE(ShroudArt::Validate_Shape_Data(Span(truncated)));

	SUBCASE("a negative count")
	{
		Bytes bytes = valid;
		Header header = {0, 2, 2, -1};
		std::memcpy(bytes.data(), &header, sizeof(header));
		CHECK_FALSE(ShroudArt::Validate_Shape_Data(Span(bytes)));
	}

	SUBCASE("a record table past the end")
	{
		Bytes bytes = valid;
		Header header = {0, 2, 2, 2};
		std::memcpy(bytes.data(), &header, sizeof(header));
		CHECK_FALSE(ShroudArt::Validate_Shape_Data(Span(bytes)));
	}

	SUBCASE("a negative shape size")
	{
		Bytes bytes = valid;
		Record record = {0, 0, -1, 2, 0, 0, {0, 0, 0}, {0, 0, 0, 0, 0}, 32};
		std::memcpy(bytes.data() + sizeof(Header), &record, sizeof(record));
		CHECK_FALSE(ShroudArt::Validate_Shape_Data(Span(bytes)));
	}

	SUBCASE("a null data offset with a non-empty rectangle")
	{
		Bytes bytes = valid;
		Record record = {0, 0, 2, 2, 0, 0, {0, 0, 0}, {0, 0, 0, 0, 0}, 0};
		std::memcpy(bytes.data() + sizeof(Header), &record, sizeof(record));
		CHECK_FALSE(ShroudArt::Validate_Shape_Data(Span(bytes)));
	}

	SUBCASE("pixel data overlapping the header or record table")
	{
		Bytes bytes = valid;
		Record record = {0, 0, 2, 2, 0, 0, {0, 0, 0}, {0, 0, 0, 0, 0}, 8};
		std::memcpy(bytes.data() + sizeof(Header), &record, sizeof(record));
		CHECK_FALSE(ShroudArt::Validate_Shape_Data(Span(bytes)));
	}

	SUBCASE("pixels past the end")
	{
		Bytes bytes = valid;
		Record record = {0, 0, 2, 2, 0, 0, {0, 0, 0}, {0, 0, 0, 0, 0}, 32};
		std::memcpy(bytes.data() + sizeof(Header), &record, sizeof(record));
		bytes.pop_back();
		CHECK_FALSE(ShroudArt::Validate_Shape_Data(Span(bytes)));
	}

	SUBCASE("a compressed shape uses its stored size")
	{
		Bytes bytes = valid;
		Record record = {0, 0, 2, 2, SFLAG_RLE, 3, {0, 0, 0}, {0, 0, 0, 0, 0}, 32};
		std::memcpy(bytes.data() + sizeof(Header), &record, sizeof(record));
		CHECK(ShroudArt::Validate_Shape_Data(Span(bytes)));

		record.Size = 5;
		std::memcpy(bytes.data() + sizeof(Header), &record, sizeof(record));
		CHECK_FALSE(ShroudArt::Validate_Shape_Data(Span(bytes)));
	}
}
