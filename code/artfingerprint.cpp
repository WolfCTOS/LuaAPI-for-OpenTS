/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "artfingerprint.h"

#include "sha256.h"

#include <cstring>


namespace
{
	// The on-disk shape file header and record layout, matching ShapeSet in shapeset.h.
	#pragma pack(push, 1)
	struct ShapeFileHeader
	{
		std::int16_t Flags;
		std::int16_t Width;
		std::int16_t Height;
		std::int16_t Count;
	};

	struct ShapeFileRecord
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
	#pragma pack(pop)

	static_assert(sizeof(ShapeFileHeader) == 8, "the SHP header is 8 bytes");
	static_assert(sizeof(ShapeFileRecord) == 24, "a SHP frame record is 24 bytes");

	constexpr std::int16_t SFLAG_RLE = 0x02;
	constexpr char FINGERPRINT_DOMAIN[] = "OpenTS shroud and fog art";


	template<typename T>
	T Read_At(std::uint8_t const * data, std::size_t offset) noexcept
	{
		T value;
		std::memcpy(&value, data + offset, sizeof(value));
		return(value);
	}
}


/// <summary>
/// Checks that data is a shape file whose header and record table fit in the buffer and whose
/// pixel data lies within it. A null shape record must have an empty rectangle.
/// </summary>
bool ShroudArt::Validate_Shape_Data(std::span<std::uint8_t const> data) noexcept
{
	if (data.size() < sizeof(ShapeFileHeader)) {
		return(false);
	}

	ShapeFileHeader const header = Read_At<ShapeFileHeader>(data.data(), 0);
	if (header.Width < 0 || header.Height < 0 || header.Count < 0) {
		return(false);
	}

	std::size_t const records_size = sizeof(ShapeFileHeader)
		+ static_cast<std::size_t>(header.Count) * sizeof(ShapeFileRecord);
	if (records_size > data.size()) {
		return(false);
	}

	for (int index = 0; index < header.Count; index++) {
		std::size_t const offset = sizeof(ShapeFileHeader)
			+ static_cast<std::size_t>(index) * sizeof(ShapeFileRecord);
		ShapeFileRecord const record = Read_At<ShapeFileRecord>(data.data(), offset);
		if (record.Width < 0 || record.Height < 0 || record.Data < 0) {
			return(false);
		}

		if (record.Data == 0) {
			if (record.Width != 0 || record.Height != 0) {
				return(false);
			}
			continue;
		}

		std::size_t const start = static_cast<std::size_t>(record.Data);
		if (start < records_size || start > data.size()) {
			return(false);
		}

		std::size_t needed = 0;
		if ((record.Flags & SFLAG_RLE) != 0 && record.Size > 0) {
			needed = static_cast<std::size_t>(record.Size);
		} else {
			needed = static_cast<std::size_t>(record.Width) * static_cast<std::size_t>(record.Height);
		}
		if (needed > data.size() - start) {
			return(false);
		}
	}

	return(true);
}


/// <summary>
/// Returns the SHA-256 digest of a shape file's state, byte length and exact bytes.
/// The state separates a missing file from a present empty or malformed one, and the length
/// separates files whose bytes otherwise prefix one another.
/// </summary>
ShroudArt::Digest ShroudArt::Digest_File(FileState state, std::span<std::uint8_t const> data) noexcept
{
	SHA256Class hash;
	hash.Hash(FINGERPRINT_DOMAIN, sizeof(FINGERPRINT_DOMAIN) - 1);

	std::uint8_t const state_byte = static_cast<std::uint8_t>(state);
	hash.Hash(&state_byte, sizeof(state_byte));

	std::uint64_t length = static_cast<std::uint64_t>(data.size());
	std::uint8_t encoded_length[sizeof(length)];
	for (std::size_t index = 0; index < sizeof(encoded_length); index++) {
		encoded_length[index] = static_cast<std::uint8_t>(length >> (index * 8));
	}
	hash.Hash(encoded_length, sizeof(encoded_length));

	if (!data.empty()) {
		hash.Hash(data.data(), data.size());
	}
	return(hash.Result());
}


/// <summary>
/// Returns the current-version fingerprint for a shroud digest and a fog digest.
/// </summary>
ShroudArt::Fingerprint ShroudArt::Make_Fingerprint(Digest const & shroud, Digest const & fog) noexcept
{
	Fingerprint fingerprint;
	fingerprint.Version = CHECK_VERSION;
	fingerprint.Shroud = shroud;
	fingerprint.Fog = fog;
	return(fingerprint);
}
