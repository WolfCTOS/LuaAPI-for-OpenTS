/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>


namespace ShroudArt
{
	using Digest = std::array<std::uint8_t, 32>;

	constexpr std::size_t DIGEST_SIZE = 32;
	constexpr std::uint32_t CHECK_VERSION = 1;


	enum class FileState : std::uint8_t
	{
		MISSING,
		MALFORMED,
		PRESENT,
	};


	struct Fingerprint
	{
		std::uint32_t Version;
		Digest Shroud;
		Digest Fog;

		bool Is_Supported(void) const noexcept {return(Version == CHECK_VERSION);}

		bool Matches(Fingerprint const & other) const noexcept
		{
			return(Is_Supported() && other.Is_Supported() && Shroud == other.Shroud && Fog == other.Fog);
		}

		bool operator==(Fingerprint const & other) const noexcept
		{
			return(Version == other.Version && Shroud == other.Shroud && Fog == other.Fog);
		}

		bool operator!=(Fingerprint const & other) const noexcept
		{
			return(!(*this == other));
		}
	};
	static_assert(sizeof(Fingerprint) == sizeof(std::uint32_t) + 2 * DIGEST_SIZE, "a fingerprint carries two SHA-256 digests");


	// Checks that a shape file's header and record table fit and that every shape's pixels lie in it.
	bool Validate_Shape_Data(std::span<std::uint8_t const> data) noexcept;

	// Hashes a shape file's state, length and exact bytes. The framing is fixed and endian-independent.
	Digest Digest_File(FileState state, std::span<std::uint8_t const> data) noexcept;

	// Pairs the shroud and fog digests under the current check version.
	Fingerprint Make_Fingerprint(Digest const & shroud, Digest const & fog) noexcept;
}
