/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "shroudart.h"

#include "ccfile.h"
#include "shapeset.h"

#include <vector>


namespace
{
	using ShroudArt::Digest;
	using ShroudArt::Digest_File;
	using ShroudArt::FileState;
	using ShroudArt::Fingerprint;
	using ShroudArt::Make_Fingerprint;
	using ShroudArt::Validate_Shape_Data;

	struct CachedArt
	{
		bool Loaded = false;
		ShapeSet const * Shapes = nullptr;
		FileState State = FileState::MISSING;
		std::vector<std::uint8_t> Bytes;
		Digest Digest = {};
	};

	CachedArt ShroudCache;
	CachedArt FogCache;
	Fingerprint LocalArtFingerprint;
	bool LocalFingerprintLoaded = false;


	void Load_Art(char const * name, CachedArt & cache)
	{
		if (cache.Loaded) {
			return;
		}
		cache.Loaded = true;

		CCFileClass file(name);
		if (!file.Is_Available()) {
			cache.State = FileState::MISSING;
			cache.Digest = Digest_File(FileState::MISSING, {});
			return;
		}

		int const size = file.Size();
		bool read = false;
		if (size > 0 && file.Open(FileClass::READ)) {
			cache.Bytes.resize(static_cast<std::size_t>(size));
			read = file.Read(cache.Bytes.data(), size) == size;
			file.Close();
		}
		if (!read) {
			cache.Bytes.clear();
			cache.State = FileState::MALFORMED;
			cache.Digest = Digest_File(FileState::MALFORMED, {});
			return;
		}

		std::span<std::uint8_t const> const bytes(cache.Bytes.data(), cache.Bytes.size());
		bool const valid = Validate_Shape_Data(bytes);
		cache.State = valid ? FileState::PRESENT : FileState::MALFORMED;
		cache.Digest = Digest_File(cache.State, bytes);
		if (!valid) {
			cache.Bytes.clear();
			return;
		}

		cache.Shapes = reinterpret_cast<ShapeSet const *>(cache.Bytes.data());
	}
}


/// <summary>
/// Returns the effective SHROUD.SHP shape set, loading it on first use.
/// The same loaded shape set is used by the network check and by drawing, so a later
/// change to the file on disk does not affect either.
/// </summary>
ShapeSet const * ShroudArt::Shroud_Shapes(void)
{
	Load_Art("SHROUD.SHP", ShroudCache);
	return(ShroudCache.Shapes);
}


/// <summary>
/// Returns the effective FOG.SHP shape set, loading it on first use.
/// The same loaded shape set is used by the network check and by drawing, so a later
/// change to the file on disk does not affect either.
/// </summary>
ShapeSet const * ShroudArt::Fog_Shapes(void)
{
	Load_Art("FOG.SHP", FogCache);
	return(FogCache.Shapes);
}


/// <summary>
/// Returns the fingerprint of the effective shroud and fog shape sets, loading them on first
/// use and keeping them for the rest of the process.
/// </summary>
ShroudArt::Fingerprint const & ShroudArt::Local_Fingerprint(void)
{
	if (!LocalFingerprintLoaded) {
		Load_Art("SHROUD.SHP", ShroudCache);
		Load_Art("FOG.SHP", FogCache);
		LocalArtFingerprint = Make_Fingerprint(ShroudCache.Digest, FogCache.Digest);
		LocalFingerprintLoaded = true;
	}
	return(LocalArtFingerprint);
}
