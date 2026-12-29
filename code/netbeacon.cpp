/*******************************************************************************
 *                                O P E N T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "netbeacon.h"

#include <algorithm>
#include <cstring>
#include <limits>
#include <utility>


namespace NetBeacon
{
	namespace
	{
		constexpr std::size_t TOMBSTONE_LIMIT = 512;


		std::uint8_t Read_U8(std::span<std::byte const> wire, std::size_t offset) noexcept
		{
			return(std::to_integer<std::uint8_t>(wire[offset]));
		}


		std::uint32_t Read_U32(std::span<std::byte const> wire, std::size_t offset) noexcept
		{
			return(std::uint32_t(Read_U8(wire, offset))
				| (std::uint32_t(Read_U8(wire, offset + 1)) << 8)
				| (std::uint32_t(Read_U8(wire, offset + 2)) << 16)
				| (std::uint32_t(Read_U8(wire, offset + 3)) << 24));
		}


		std::int32_t Read_I32(std::span<std::byte const> wire, std::size_t offset) noexcept
		{
			return(static_cast<std::int32_t>(Read_U32(wire, offset)));
		}


		void Write_U8(std::span<std::byte> out, std::size_t offset, std::uint8_t value) noexcept
		{
			out[offset] = static_cast<std::byte>(value);
		}


		void Write_U32(std::span<std::byte> out, std::size_t offset, std::uint32_t value) noexcept
		{
			out[offset] = static_cast<std::byte>(value & 0xFFu);
			out[offset + 1] = static_cast<std::byte>((value >> 8) & 0xFFu);
			out[offset + 2] = static_cast<std::byte>((value >> 16) & 0xFFu);
			out[offset + 3] = static_cast<std::byte>((value >> 24) & 0xFFu);
		}


		int Clamp_Int(int value, int low, int high) noexcept
		{
			return(value < low ? low : (value > high ? high : value));
		}


		bool Is_Known_Kind(OpKind kind) noexcept
		{
			switch (kind) {
				case OpKind::PLACE:
				case OpKind::UPDATE:
				case OpKind::REMOVE:
				case OpKind::SNAPSHOT:
				case OpKind::STATUS:
				case OpKind::REQUEST:
					return(true);
			}
			return(false);
		}
	}


	/// <summary>Clamps the configured beacon limits to their finite ranges.</summary>
	Limits Sanitize_Limits(Limits const & limits) noexcept
	{
		Limits result;
		result.OwnerLimit = Clamp_Int(limits.OwnerLimit, MIN_OWNER_LIMIT, MAX_OWNER_LIMIT);
		result.MatchLimit = Clamp_Int(limits.MatchLimit, MIN_MATCH_LIMIT, MAX_MATCH_LIMIT);
		result.LabelMaxBytes = Clamp_Int(limits.LabelMaxBytes, MIN_LABEL_MAX_BYTES, MAX_LABEL_LIMIT_BYTES);
		result.ChangesPerSecond = Clamp_Int(limits.ChangesPerSecond, MIN_CHANGES_PER_SECOND, MAX_CHANGES_PER_SECOND);
		result.Burst = Clamp_Int(limits.Burst, MIN_BURST, MAX_BURST);
		return(result);
	}


	/// <summary>Checks for a complete, non-overlong UTF-8 string without surrogates.</summary>
	bool Is_Valid_UTF8(std::string_view text) noexcept
	{
		std::size_t index = 0;
		while (index < text.size()) {
			unsigned char const lead = static_cast<unsigned char>(text[index]);
			if (lead < 0x80) {
				index++;
				continue;
			}

			int length = 0;
			std::uint32_t code = 0;
			std::uint32_t minimum = 0;
			if ((lead & 0xE0) == 0xC0) {
				length = 2;
				code = lead & 0x1Fu;
				minimum = 0x80u;
			} else if ((lead & 0xF0) == 0xE0) {
				length = 3;
				code = lead & 0x0Fu;
				minimum = 0x800u;
			} else if ((lead & 0xF8) == 0xF0) {
				length = 4;
				code = lead & 0x07u;
				minimum = 0x10000u;
			} else {
				return(false);
			}

			if (index + static_cast<std::size_t>(length) > text.size()) {
				return(false);
			}
			for (int offset = 1; offset < length; offset++) {
				unsigned char const byte = static_cast<unsigned char>(text[index + offset]);
				if ((byte & 0xC0) != 0x80) {
					return(false);
				}
				code = (code << 6) | (byte & 0x3Fu);
			}
			if (code < minimum || code > 0x10FFFFu || (code >= 0xD800u && code <= 0xDFFFu)) {
				return(false);
			}
			index += static_cast<std::size_t>(length);
		}
		return(true);
	}


	/// <summary>Checks a label's byte length, terminator and UTF-8 encoding.</summary>
	bool Is_Valid_Label(std::string_view label, int max_bytes) noexcept
	{
		if (max_bytes < 0 || label.size() > static_cast<std::size_t>(max_bytes)) {
			return(false);
		}
		if (label.find('\0') != std::string_view::npos) {
			return(false);
		}
		return(Is_Valid_UTF8(label));
	}


	/// <summary>
	/// Decides whether a viewer may receive or display an owner's markers. Live owners see
	/// their own and their mutual allies' markers; full-map observers see every active owner;
	/// coaches see mutual allies only.
	/// </summary>
	bool Can_See_Marker(ViewerKind viewer_kind, std::uint8_t viewer, std::uint8_t owner, bool owner_active, bool mutual_ally) noexcept
	{
		if (!owner_active) {
			return(false);
		}
		if (viewer == owner) {
			return(true);
		}
		switch (viewer_kind) {
			case ViewerKind::OBSERVER:
				return(true);

			case ViewerKind::COACH:
			case ViewerKind::PLAYER:
				return(mutual_ally);
		}
		return(false);
	}


	/// <summary>Only a live player may change its own markers.</summary>
	bool Can_Modify_Marker(ViewerKind viewer_kind, std::uint8_t viewer, std::uint8_t owner, bool viewer_active) noexcept
	{
		return(viewer_active && viewer_kind == ViewerKind::PLAYER && viewer == owner);
	}


	/// <summary>Returns a stable wire-decode error name.</summary>
	char const * Decode_Error_Name(DecodeError error) noexcept
	{
		switch (error) {
			case DecodeError::NONE: return("none");
			case DecodeError::TOO_SHORT: return("beacon packet too short");
			case DecodeError::TOO_LONG: return("beacon packet too long");
			case DecodeError::BAD_VERSION: return("unknown beacon protocol version");
			case DecodeError::BAD_KIND: return("unknown beacon operation kind");
			case DecodeError::INVALID_OWNER: return("invalid beacon owner");
			case DecodeError::INVALID_LENGTH: return("invalid beacon packet length");
			case DecodeError::INVALID_UTF8: return("invalid beacon label UTF-8");
			case DecodeError::LABEL_TOO_LONG: return("beacon label too long");
			case DecodeError::EMBEDDED_NUL: return("embedded NUL in beacon label");
			case DecodeError::COUNT: break;
		}
		return("unknown beacon decode error");
	}


	/// <summary>Returns a stable beacon operation result name.</summary>
	char const * Result_Name(Result result) noexcept
	{
		switch (result) {
			case Result::APPLIED: return("applied");
			case Result::BUFFERED: return("buffered");
			case Result::DUPLICATE_OP: return("duplicate");
			case Result::STALE: return("stale");
			case Result::REFUSED_OWNER: return("refused forged owner");
			case Result::REFUSED_MISSION: return("refused old mission");
			case Result::REFUSED_KIND: return("refused invalid operation");
			case Result::REFUSED_CELL: return("refused invalid cell");
			case Result::REFUSED_LABEL: return("refused invalid label");
			case Result::REFUSED_LIMIT: return("refused limit");
			case Result::COUNT: break;
		}
		return("unknown beacon result");
	}


	/// <summary>Encodes one operation into a fixed-size compressed header followed by its label.</summary>
	std::size_t Encode(Operation const & op, std::span<std::byte> out) noexcept
	{
		if (!Is_Known_Kind(op.Kind) || op.Owner >= MAX_OWNERS) {
			return(0);
		}
		if (op.Label.size() > MAX_LABEL_BYTES || op.Label.find('\0') != std::string::npos) {
			return(0);
		}
		std::size_t const size = HEADER_SIZE + op.Label.size();
		if (out.size() < size) {
			return(0);
		}

		Write_U8(out, 0, PROTOCOL_VERSION);
		Write_U8(out, 1, static_cast<std::uint8_t>(op.Kind));
		Write_U8(out, 2, op.Owner);
		Write_U8(out, 3, op.Target);
		Write_U32(out, 4, op.Mission);
		Write_U32(out, 8, op.OpSeq);
		Write_U32(out, 12, op.MarkerID);
		Write_U32(out, 16, static_cast<std::uint32_t>(op.CellX));
		Write_U32(out, 20, static_cast<std::uint32_t>(op.CellY));
		Write_U32(out, 24, op.SnapshotRevision);
		Write_U8(out, 28, op.ChunkIndex);
		Write_U8(out, 29, op.ChunkCount);
		Write_U8(out, 30, static_cast<std::uint8_t>(op.SnapshotCount & 0xFFu));
		Write_U8(out, 31, static_cast<std::uint8_t>((op.SnapshotCount >> 8) & 0xFFu));
		Write_U8(out, 32, static_cast<std::uint8_t>(op.Label.size()));
		if (!op.Label.empty()) {
			std::memcpy(out.data() + HEADER_SIZE, op.Label.data(), op.Label.size());
		}
		return(size);
	}


	/// <summary>Decodes and validates the wire form of one beacon operation.</summary>
	DecodeError Decode(std::span<std::byte const> wire, Limits const & limits, Operation & out) noexcept
	{
		if (wire.size() < HEADER_SIZE) {
			return(DecodeError::TOO_SHORT);
		}
		if (wire.size() > MAX_WIRE_SIZE) {
			return(DecodeError::TOO_LONG);
		}
		if (Read_U8(wire, 0) != PROTOCOL_VERSION) {
			return(DecodeError::BAD_VERSION);
		}

		std::uint8_t const kind = Read_U8(wire, 1);
		if (kind < static_cast<std::uint8_t>(OpKind::PLACE) || kind > static_cast<std::uint8_t>(OpKind::REQUEST)) {
			return(DecodeError::BAD_KIND);
		}
		if (Read_U8(wire, 2) >= MAX_OWNERS) {
			return(DecodeError::INVALID_OWNER);
		}

		std::size_t const label_length = Read_U8(wire, 32);
		if (wire.size() != HEADER_SIZE + label_length) {
			return(DecodeError::INVALID_LENGTH);
		}

		Limits const safe = Sanitize_Limits(limits);
		if (label_length > static_cast<std::size_t>(safe.LabelMaxBytes)) {
			return(DecodeError::LABEL_TOO_LONG);
		}

		std::string label;
		if (label_length != 0) {
			char const * text = reinterpret_cast<char const *>(wire.data() + HEADER_SIZE);
			if (std::memchr(text, '\0', label_length) != NULL) {
				return(DecodeError::EMBEDDED_NUL);
			}
			label.assign(text, label_length);
			if (!Is_Valid_UTF8(label)) {
				return(DecodeError::INVALID_UTF8);
			}
		}

		Operation result;
		result.Kind = static_cast<OpKind>(kind);
		result.Owner = Read_U8(wire, 2);
		result.Target = Read_U8(wire, 3);
		result.Mission = Read_U32(wire, 4);
		result.OpSeq = Read_U32(wire, 8);
		result.MarkerID = Read_U32(wire, 12);
		result.CellX = Read_I32(wire, 16);
		result.CellY = Read_I32(wire, 20);
		result.SnapshotRevision = Read_U32(wire, 24);
		result.ChunkIndex = Read_U8(wire, 28);
		result.ChunkCount = Read_U8(wire, 29);
		result.SnapshotCount = static_cast<std::uint16_t>(Read_U8(wire, 30) | (static_cast<std::uint16_t>(Read_U8(wire, 31)) << 8));
		result.Label = std::move(label);
		out = std::move(result);
		return(DecodeError::NONE);
	}


	/// <summary>Sets the token bucket rate and burst, clamping them to their finite range.</summary>
	void RateLimiter::Configure(int changes_per_second, int burst) noexcept
	{
		ChangesPerSecond = Clamp_Int(changes_per_second, MIN_CHANGES_PER_SECOND, MAX_CHANGES_PER_SECOND);
		Burst = Clamp_Int(burst, MIN_BURST, MAX_BURST);
		std::int64_t const capacity = static_cast<std::int64_t>(Burst) * 1000;
		if (TokensMilli > capacity || !HasTime) {
			TokensMilli = capacity;
		}
	}


	void RateLimiter::Reset(void) noexcept
	{
		HasTime = false;
		LastTime = 0;
		TokensMilli = static_cast<std::int64_t>(Burst) * 1000;
	}


	/// <summary>Consumes one change token, refilling at the configured rate up to the burst.</summary>
	bool RateLimiter::Try_Consume(std::int64_t now_ms) noexcept
	{
		if (!HasTime) {
			HasTime = true;
			LastTime = now_ms;
			TokensMilli = static_cast<std::int64_t>(Burst) * 1000;
		}

		if (now_ms > LastTime) {
			std::int64_t const elapsed = now_ms - LastTime;
			std::int64_t const capacity = static_cast<std::int64_t>(Burst) * 1000;
			std::int64_t const added = (elapsed > capacity) ? capacity : (elapsed * ChangesPerSecond);
			TokensMilli = std::min(capacity, TokensMilli + added);
			LastTime = now_ms;
		}

		if (TokensMilli < 1000) {
			return(false);
		}
		TokensMilli -= 1000;
		return(true);
	}


	State::State(Limits const & limits)
		: LimitsValue(Sanitize_Limits(limits))
	{
		OwnerMission.fill(0);
		HasOwnerMission.fill(false);
		RequireNewMission.fill(false);
		Rate.Configure(LimitsValue.ChangesPerSecond, LimitsValue.Burst);
		Rate.Reset();
	}


	void State::Set_Limits(Limits const & limits) noexcept
	{
		LimitsValue = Sanitize_Limits(limits);
		Rate.Configure(LimitsValue.ChangesPerSecond, LimitsValue.Burst);
	}


	void State::Set_Map_Bounds(int width, int height) noexcept
	{
		MapWidth = width;
		MapHeight = height;
	}


	void State::Clear_Owner_State(std::uint8_t owner)
	{
		if (owner >= MAX_OWNERS) {
			return;
		}
		Owners[owner] = OwnerHistory{};
	}


	/// <summary>Clears all markers and advances the mission generation before the local owner is known.</summary>
	void State::Advance_Mission(void)
	{
		MissionToken++;
		if (MissionToken == 0) {
			MissionToken = 1;
		}

		for (std::size_t index = 0; index < MAX_OWNERS; index++) {
			Owners[index] = OwnerHistory{};
			if (HasOwnerMission[index]) {
				RequireNewMission[index] = true;
			}
		}

		LocalOpSeq = 0;
		MissionActive = false;
		Rate.Configure(LimitsValue.ChangesPerSecond, LimitsValue.Burst);
		Rate.Reset();
	}


	/// <summary>Activates the current mission for the local owner after the scenario has chosen it.</summary>
	void State::Start_Mission(std::uint8_t owner)
	{
		if (owner >= MAX_OWNERS) {
			MissionActive = false;
			return;
		}
		LocalOwner = owner;
		LocalOpSeq = 0;
		MissionActive = true;
		Owners[owner] = OwnerHistory{};
		OwnerMission[owner] = MissionToken;
		HasOwnerMission[owner] = true;
		RequireNewMission[owner] = false;
		Rate.Configure(LimitsValue.ChangesPerSecond, LimitsValue.Burst);
		Rate.Reset();
	}


	/// <summary>Starts a new mission generation for the given local owner.</summary>
	void State::Reset_Mission(std::uint8_t owner)
	{
		Advance_Mission();
		Start_Mission(owner);
	}


	/// <summary>Clears every marker and every owner's mission history, as at match end.</summary>
	void State::Reset_All(void)
	{
		MissionToken++;
		if (MissionToken == 0) {
			MissionToken = 1;
		}
		MissionActive = false;
		LocalOpSeq = 0;
		Rate.Reset();
		for (std::size_t index = 0; index < MAX_OWNERS; index++) {
			Owners[index] = OwnerHistory{};
		}
		OwnerMission.fill(0);
		HasOwnerMission.fill(false);
		RequireNewMission.fill(false);
	}


	/// <summary>Removes every marker and pending state for one owner, keeping its mission history.</summary>
	void State::Remove_Owner(std::uint8_t owner)
	{
		if (owner >= MAX_OWNERS) {
			return;
		}
		Clear_Owner_State(owner);
	}


	/// <summary>Marks a remote owner's state as needing a snapshot repair.</summary>
	void State::Mark_Needs_Repair(std::uint8_t owner) noexcept
	{
		if (owner < MAX_OWNERS && owner != LocalOwner) {
			Owners[owner].NeedsRepair = true;
		}
	}


	namespace
	{
		bool Cell_Is_Within_Bounds(int cell_x, int cell_y, int width, int height) noexcept
		{
			return(width > 0 && height > 0 && cell_x >= 0 && cell_y >= 0 && cell_x < width && cell_y < height);
		}
	}


	bool State::Validate_Operation(Operation const & op) const noexcept
	{
		if (op.Owner >= MAX_OWNERS || !Is_Known_Kind(op.Kind)) {
			return(false);
		}
		if (op.Mission == 0) {
			return(false);
		}

		switch (op.Kind) {
			case OpKind::PLACE:
			case OpKind::UPDATE:
				if (op.OpSeq == 0 || op.SnapshotRevision != 0) {
					return(false);
				}
				if (op.Kind == OpKind::PLACE && op.MarkerID != op.OpSeq) {
					return(false);
				}
				if (op.Kind == OpKind::UPDATE && (op.MarkerID == 0 || op.OpSeq <= op.MarkerID)) {
					return(false);
				}
				if (!Cell_Is_Within_Bounds(op.CellX, op.CellY, MapWidth, MapHeight)) {
					return(false);
				}
				return(Is_Valid_Label(op.Label, LimitsValue.LabelMaxBytes));

			case OpKind::REMOVE:
				return(op.OpSeq != 0 && op.MarkerID != 0 && op.OpSeq > op.MarkerID && op.SnapshotRevision == 0 && op.Label.empty());

			case OpKind::SNAPSHOT:
				return(op.ChunkCount >= 1 && op.ChunkIndex < op.ChunkCount && op.SnapshotCount <= LimitsValue.OwnerLimit
					&& op.ChunkCount <= LimitsValue.OwnerLimit);

			case OpKind::STATUS:
				return(op.Label.empty() && op.ChunkCount == 0 && op.SnapshotCount == 0);

			case OpKind::REQUEST:
				return(op.Target < MAX_OWNERS && op.Label.empty() && op.ChunkCount == 0 && op.SnapshotCount == 0);
		}
		return(false);
	}


	/// <summary>Validates mission identity and moves the owner to a newer mission when one arrives.</summary>
	Result State::Check_Mission(Operation const & op)
	{
		if (op.Mission == 0) {
			return(Result::REFUSED_MISSION);
		}

		if (!HasOwnerMission[op.Owner]) {
			OwnerMission[op.Owner] = op.Mission;
			HasOwnerMission[op.Owner] = true;
			RequireNewMission[op.Owner] = false;
			return(Result::APPLIED);
		}

		if (op.Mission < OwnerMission[op.Owner]) {
			return(Result::REFUSED_MISSION);
		}
		if (op.Mission == OwnerMission[op.Owner]) {
			if (RequireNewMission[op.Owner]) {
				return(Result::REFUSED_MISSION);
			}
			return(Result::APPLIED);
		}

		// A newer mission generation replaces everything heard from that owner before it.
		OwnerMission[op.Owner] = op.Mission;
		RequireNewMission[op.Owner] = false;
		Owners[op.Owner] = OwnerHistory{};
		return(Result::APPLIED);
	}


	void State::NoteLiveSequence(std::uint8_t owner, std::uint32_t op_seq)
	{
		OwnerHistory & history = Owners[owner];
		if (op_seq > history.HighestSeenOpSeq) {
			if (op_seq > history.HighestSeenOpSeq + 1) {
				history.NeedsRepair = true;
			}
			history.HighestSeenOpSeq = op_seq;
		}
	}


	/// <summary>Drops an owner's oldest active marker once the owner has more than its limit.</summary>
	void State::Evict_Oldest(std::uint8_t owner)
	{
		OwnerState & blocks = Owners[owner].Markers;
		while (true) {
			int active = 0;
			std::uint32_t oldest_id = 0;
			bool found = false;
			for (auto const & [marker_id, record] : blocks.Records) {
				if (!record.Deleted) {
					active++;
					if (!found || marker_id < oldest_id) {
						found = true;
						oldest_id = marker_id;
					}
				}
			}
			if (active <= LimitsValue.OwnerLimit || !found) {
				break;
			}
			Record & record = blocks.Records[oldest_id];
			record.Deleted = true;
			record.Label.clear();
		}

		std::size_t deleted = 0;
		for (auto const & [marker_id, record] : blocks.Records) {
			if (record.Deleted) {
				deleted++;
			}
		}
		while (deleted > TOMBSTONE_LIMIT) {
			for (auto it = blocks.Records.begin(); it != blocks.Records.end(); ++it) {
				if (it->second.Deleted) {
					blocks.Records.erase(it);
					deleted--;
					break;
				}
			}
		}
	}


	/// <summary>Merges an operation into an owner's records after its checks have passed.</summary>
	void State::Apply_Live_Operation(std::uint8_t owner, Operation const & op)
	{
		OwnerState & owner_state = Owners[owner].Markers;
		auto it = owner_state.Records.find(op.MarkerID);

		if (op.Kind == OpKind::REMOVE) {
			if (it != owner_state.Records.end()) {
				it->second.Deleted = true;
				it->second.OpSeq = std::max(it->second.OpSeq, op.OpSeq);
				it->second.Label.clear();
			} else {
				Record record;
				record.OpSeq = op.OpSeq;
				record.Deleted = true;
				owner_state.Records[op.MarkerID] = std::move(record);
			}
		} else {
			Record & record = owner_state.Records[op.MarkerID];
			record.OpSeq = op.OpSeq;
			record.Deleted = false;
			record.CellX = op.CellX;
			record.CellY = op.CellY;
			record.Label = op.Label;
			Evict_Oldest(owner);
		}
	}


	/// <summary>Applies a live placement, update or deletion from any owner.</summary>
	Result State::Apply(Operation const & op, std::uint8_t sender)
	{
		if (op.Owner >= MAX_OWNERS || sender >= MAX_OWNERS || op.Owner != sender) {
			return(Result::REFUSED_OWNER);
		}
		if (op.Kind == OpKind::REQUEST) {
			return(Result::REFUSED_KIND);
		}
		if (op.Mission == 0) {
			return(Result::REFUSED_MISSION);
		}

		if (!Validate_Operation(op)) {
			switch (op.Kind) {
				case OpKind::PLACE:
				case OpKind::UPDATE:
				case OpKind::REMOVE:
					if (op.Label.size() > static_cast<std::size_t>(LimitsValue.LabelMaxBytes)
						|| op.Label.find('\0') != std::string::npos
						|| !Is_Valid_UTF8(op.Label)) {
						return(Result::REFUSED_LABEL);
					}
					if (!Cell_Is_Within_Bounds(op.CellX, op.CellY, MapWidth, MapHeight)) {
						return(Result::REFUSED_CELL);
					}
					return(Result::REFUSED_KIND);

				default:
					return(Result::REFUSED_KIND);
			}
		}

		Result const mission = Check_Mission(op);
		if (mission != Result::APPLIED) {
			return(mission);
		}

		switch (op.Kind) {
			case OpKind::STATUS:
				if (op.OpSeq > Owners[op.Owner].ReportedRevision) {
					Owners[op.Owner].ReportedRevision = op.OpSeq;
				}
				if (op.OpSeq > std::max(Owners[op.Owner].HighestSeenOpSeq, Owners[op.Owner].AppliedRevision)) {
					Owners[op.Owner].NeedsRepair = true;
				}
				return(Result::APPLIED);

			case OpKind::SNAPSHOT:
				return(Apply_Snapshot_Chunk(op));

			case OpKind::REMOVE:
			case OpKind::PLACE:
			case OpKind::UPDATE:
				break;

			default:
				return(Result::REFUSED_KIND);
		}

		OwnerHistory & history = Owners[op.Owner];
		if (op.OpSeq <= history.AppliedRevision) {
			return(Result::STALE);
		}

		auto it = history.Markers.Records.find(op.MarkerID);
		if (it != history.Markers.Records.end()) {
			if (it->second.Deleted) {
				return(Result::STALE);
			}
			if (it->second.OpSeq >= op.OpSeq) {
				return(Result::DUPLICATE_OP);
			}
		}

		if (op.Kind == OpKind::REMOVE) {
			NoteLiveSequence(op.Owner, op.OpSeq);
			Apply_Live_Operation(op.Owner, op);
			return(Result::APPLIED);
		}

		bool const would_add = (it == history.Markers.Records.end());
		bool const replacing = would_add && Owner_Count(op.Owner) >= LimitsValue.OwnerLimit;
		if (would_add && !replacing && Active_Count() >= LimitsValue.MatchLimit) {
			return(Result::REFUSED_LIMIT);
		}

		NoteLiveSequence(op.Owner, op.OpSeq);
		Apply_Live_Operation(op.Owner, op);
		return(Result::APPLIED);
	}


	/// <summary>Buffers one snapshot chunk and merges the owner's state once every chunk is present.</summary>
	Result State::Apply_Snapshot_Chunk(Operation const & op)
	{
		OwnerHistory & history = Owners[op.Owner];

		if (op.SnapshotRevision < history.AppliedRevision) {
			return(Result::STALE);
		}
		if (op.SnapshotRevision == history.AppliedRevision) {
			return(Result::DUPLICATE_OP);
		}

		bool const empty = (op.SnapshotCount == 0);
		if (empty) {
			if (op.ChunkCount != 1 || op.ChunkIndex != 0 || op.MarkerID != 0 || !op.Label.empty()) {
				return(Result::REFUSED_KIND);
			}
		} else {
			if (op.ChunkCount != op.SnapshotCount) {
				return(Result::REFUSED_KIND);
			}
			if (op.MarkerID == 0 || op.OpSeq < op.MarkerID || op.OpSeq > op.SnapshotRevision) {
				return(Result::REFUSED_KIND);
			}
			if (!Cell_Is_Within_Bounds(op.CellX, op.CellY, MapWidth, MapHeight)) {
				return(Result::REFUSED_CELL);
			}
			if (!Is_Valid_Label(op.Label, LimitsValue.LabelMaxBytes)) {
				return(Result::REFUSED_LABEL);
			}
		}

		auto it = history.Snapshots.find(op.SnapshotRevision);
		if (it == history.Snapshots.end()) {
			if (history.Snapshots.size() >= MAX_SNAPSHOT_ASSEMBLIES) {
				history.Snapshots.erase(history.Snapshots.begin());
			}
			SnapshotAssembly assembly;
			assembly.ChunkCount = op.ChunkCount;
			assembly.SnapshotCount = op.SnapshotCount;
			assembly.Chunks.resize(op.ChunkCount);
			assembly.Received.assign(op.ChunkCount, false);
			it = history.Snapshots.emplace(op.SnapshotRevision, std::move(assembly)).first;
		} else if (it->second.ChunkCount != op.ChunkCount || it->second.SnapshotCount != op.SnapshotCount) {
			return(Result::REFUSED_KIND);
		}

		SnapshotAssembly & assembly = it->second;
		if (assembly.Received[op.ChunkIndex]) {
			return(Result::DUPLICATE_OP);
		}

		if (!empty) {
			for (std::size_t index = 0; index < assembly.Chunks.size(); index++) {
				if (assembly.Received[index] && assembly.Chunks[index].MarkerID == op.MarkerID) {
					return(Result::REFUSED_KIND);
				}
			}
			Marker marker;
			marker.Owner = op.Owner;
			marker.MarkerID = op.MarkerID;
			marker.OpSeq = op.OpSeq;
			marker.CellX = op.CellX;
			marker.CellY = op.CellY;
			marker.Label = op.Label;
			assembly.Chunks[op.ChunkIndex] = std::move(marker);
		}
		assembly.Received[op.ChunkIndex] = true;

		for (bool received : assembly.Received) {
			if (!received) {
				return(Result::BUFFERED);
			}
		}

		std::vector<Marker> markers;
		markers.reserve(assembly.SnapshotCount);
		for (Marker const & marker : assembly.Chunks) {
			markers.push_back(marker);
		}
		history.Snapshots.erase(op.SnapshotRevision);
		Merge_Snapshot(op.Owner, op.SnapshotRevision, markers);
		return(Result::APPLIED);
	}


	/// <summary>Replaces an owner's state with a complete snapshot while keeping newer live changes.</summary>
	void State::Merge_Snapshot(std::uint8_t owner, std::uint32_t revision, std::vector<Marker> const & markers)
	{
		OwnerHistory & history = Owners[owner];
		std::map<std::uint32_t, Record> merged;

		for (auto const & [marker_id, record] : history.Markers.Records) {
			if (record.OpSeq > revision) {
				merged[marker_id] = record;
			}
		}

		for (Marker const & marker : markers) {
			auto existing = merged.find(marker.MarkerID);
			if (existing != merged.end()) {
				if (existing->second.OpSeq > marker.OpSeq) {
					continue;
				}
				if (existing->second.Deleted && existing->second.OpSeq > revision) {
					continue;
				}
			}
			Record record;
			record.OpSeq = marker.OpSeq;
			record.Deleted = false;
			record.CellX = marker.CellX;
			record.CellY = marker.CellY;
			record.Label = marker.Label;
			merged[marker.MarkerID] = std::move(record);
		}

		history.Markers.Records = std::move(merged);
		history.AppliedRevision = std::max(history.AppliedRevision, revision);
		history.HighestSeenOpSeq = std::max(history.HighestSeenOpSeq, revision);
		if (std::max(history.HighestSeenOpSeq, history.ReportedRevision) <= history.AppliedRevision) {
			history.NeedsRepair = false;
		}
		Evict_Oldest(owner);
	}


	bool State::Accept_Request(Operation const & op, std::uint8_t sender) const noexcept
	{
		if (!MissionActive || op.Kind != OpKind::REQUEST || sender >= MAX_OWNERS || op.Owner != sender) {
			return(false);
		}
		if (op.Target != LocalOwner || op.Mission == 0) {
			return(false);
		}
		if (HasOwnerMission[sender]) {
			if (op.Mission < OwnerMission[sender]) {
				return(false);
			}
			if (op.Mission == OwnerMission[sender] && RequireNewMission[sender]) {
				return(false);
			}
		}
		return(true);
	}


	bool State::Needs_Repair(std::uint8_t owner) const noexcept
	{
		if (owner >= MAX_OWNERS || owner == LocalOwner) {
			return(false);
		}
		return(Owners[owner].NeedsRepair);
	}


	bool State::Has_Owner_Mission(std::uint8_t owner) const noexcept
	{
		return(owner < MAX_OWNERS && HasOwnerMission[owner]);
	}


	std::uint32_t State::Owner_Mission(std::uint8_t owner) const noexcept
	{
		return(owner < MAX_OWNERS ? OwnerMission[owner] : 0);
	}


	/// <summary>Builds a status announcement carrying the owner's current revision and mission.</summary>
	Operation State::Make_Status(void) const noexcept
	{
		Operation op;
		op.Kind = OpKind::STATUS;
		op.Owner = LocalOwner;
		op.Mission = MissionToken;
		op.OpSeq = LocalOpSeq;
		return(op);
	}


	/// <summary>Builds one chunk per active local marker, or one empty chunk when there are none.</summary>
	std::vector<Operation> State::Make_Snapshot(void) const
	{
		std::vector<Operation> chunks;
		std::vector<Marker> markers = Markers_Of(LocalOwner);
		std::size_t const count = markers.size();
		std::size_t const chunk_count = count == 0 ? 1 : count;
		if (chunk_count > static_cast<std::size_t>(LimitsValue.OwnerLimit)) {
			return(chunks);
		}

		chunks.reserve(chunk_count);
		for (std::size_t index = 0; index < chunk_count; index++) {
			Operation op;
			op.Kind = OpKind::SNAPSHOT;
			op.Owner = LocalOwner;
			op.Mission = MissionToken;
			op.SnapshotRevision = LocalOpSeq;
			op.ChunkIndex = static_cast<std::uint8_t>(index);
			op.ChunkCount = static_cast<std::uint8_t>(chunk_count);
			op.SnapshotCount = static_cast<std::uint16_t>(count);
			if (count != 0) {
				Marker const & marker = markers[index];
				op.OpSeq = marker.OpSeq;
				op.MarkerID = marker.MarkerID;
				op.CellX = marker.CellX;
				op.CellY = marker.CellY;
				op.Label = marker.Label;
			}
			chunks.push_back(std::move(op));
		}
		return(chunks);
	}


	/// <summary>Builds a snapshot request when repair is needed and the request interval has passed.</summary>
	bool State::Build_Repair_Request(std::int64_t now_ms, std::uint8_t owner, Operation & out) noexcept
	{
		if (!MissionActive || owner >= MAX_OWNERS || owner == LocalOwner || !Owners[owner].NeedsRepair) {
			return(false);
		}
		OwnerHistory & history = Owners[owner];
		if (now_ms - history.LastRepairRequest < REPAIR_REQUEST_INTERVAL_MS) {
			return(false);
		}
		history.LastRepairRequest = now_ms;
		out = Operation{};
		out.Kind = OpKind::REQUEST;
		out.Owner = LocalOwner;
		out.Target = owner;
		out.Mission = MissionToken;
		return(true);
	}


	/// <summary>Places a marker for the local owner, or refuses it for the cell, label, match limit or rate.</summary>
	bool State::Place(std::int64_t now_ms, int cell_x, int cell_y, std::string_view label, Operation & out)
	{
		if (!MissionActive) {
			return(false);
		}
		if (!Cell_Is_Within_Bounds(cell_x, cell_y, MapWidth, MapHeight)) {
			return(false);
		}
		if (!Is_Valid_Label(label, LimitsValue.LabelMaxBytes)) {
			return(false);
		}

		bool const replacing = Owner_Count(LocalOwner) >= LimitsValue.OwnerLimit;
		if (!replacing && Active_Count() >= LimitsValue.MatchLimit) {
			return(false);
		}
		if (!Rate.Try_Consume(now_ms)) {
			return(false);
		}

		Operation op;
		op.Kind = OpKind::PLACE;
		op.Owner = LocalOwner;
		op.Mission = MissionToken;
		op.OpSeq = LocalOpSeq + 1;
		op.MarkerID = op.OpSeq;
		op.CellX = cell_x;
		op.CellY = cell_y;
		op.Label.assign(label);

		LocalOpSeq = op.OpSeq;
		NoteLiveSequence(LocalOwner, op.OpSeq);
		Apply_Live_Operation(LocalOwner, op);
		out = std::move(op);
		return(true);
	}


	/// <summary>Changes the label of one of the local owner's active markers.</summary>
	bool State::Update(std::int64_t now_ms, std::uint32_t marker_id, std::string_view label, Operation & out)
	{
		if (!MissionActive) {
			return(false);
		}
		if (!Is_Valid_Label(label, LimitsValue.LabelMaxBytes)) {
			return(false);
		}

		auto const it = Owners[LocalOwner].Markers.Records.find(marker_id);
		if (it == Owners[LocalOwner].Markers.Records.end() || it->second.Deleted) {
			return(false);
		}
		if (!Rate.Try_Consume(now_ms)) {
			return(false);
		}

		Operation op;
		op.Kind = OpKind::UPDATE;
		op.Owner = LocalOwner;
		op.Mission = MissionToken;
		op.OpSeq = LocalOpSeq + 1;
		op.MarkerID = marker_id;
		op.CellX = it->second.CellX;
		op.CellY = it->second.CellY;
		op.Label.assign(label);

		LocalOpSeq = op.OpSeq;
		NoteLiveSequence(LocalOwner, op.OpSeq);
		Apply_Live_Operation(LocalOwner, op);
		out = std::move(op);
		return(true);
	}


	/// <summary>Deletes one of the local owner's active markers.</summary>
	bool State::Delete(std::int64_t now_ms, std::uint32_t marker_id, Operation & out)
	{
		if (!MissionActive) {
			return(false);
		}

		auto const it = Owners[LocalOwner].Markers.Records.find(marker_id);
		if (it == Owners[LocalOwner].Markers.Records.end() || it->second.Deleted) {
			return(false);
		}
		if (!Rate.Try_Consume(now_ms)) {
			return(false);
		}

		Operation op;
		op.Kind = OpKind::REMOVE;
		op.Owner = LocalOwner;
		op.Mission = MissionToken;
		op.OpSeq = LocalOpSeq + 1;
		op.MarkerID = marker_id;
		op.CellX = it->second.CellX;
		op.CellY = it->second.CellY;

		LocalOpSeq = op.OpSeq;
		NoteLiveSequence(LocalOwner, op.OpSeq);
		Apply_Live_Operation(LocalOwner, op);
		out = std::move(op);
		return(true);
	}


	/// <summary>Returns every active marker, ordered by owner and then creation sequence.</summary>
	std::vector<Marker> State::Markers(void) const
	{
		std::vector<Marker> result;
		for (std::size_t owner = 0; owner < MAX_OWNERS; owner++) {
			for (auto const & [marker_id, record] : Owners[owner].Markers.Records) {
				if (!record.Deleted) {
					Marker marker;
					marker.Owner = static_cast<std::uint8_t>(owner);
					marker.MarkerID = marker_id;
					marker.OpSeq = record.OpSeq;
					marker.CellX = record.CellX;
					marker.CellY = record.CellY;
					marker.Label = record.Label;
					result.push_back(std::move(marker));
				}
			}
		}
		return(result);
	}


	std::vector<Marker> State::Markers_Of(std::uint8_t owner) const
	{
		std::vector<Marker> result;
		if (owner >= MAX_OWNERS) {
			return(result);
		}
		for (auto const & [marker_id, record] : Owners[owner].Markers.Records) {
			if (!record.Deleted) {
				Marker marker;
				marker.Owner = owner;
				marker.MarkerID = marker_id;
				marker.OpSeq = record.OpSeq;
				marker.CellX = record.CellX;
				marker.CellY = record.CellY;
				marker.Label = record.Label;
				result.push_back(std::move(marker));
			}
		}
		return(result);
	}


	std::optional<Marker> State::Find_Marker(std::uint8_t owner, std::uint32_t marker_id) const
	{
		if (owner >= MAX_OWNERS) {
			return(std::nullopt);
		}
		auto const it = Owners[owner].Markers.Records.find(marker_id);
		if (it == Owners[owner].Markers.Records.end() || it->second.Deleted) {
			return(std::nullopt);
		}
		Marker marker;
		marker.Owner = owner;
		marker.MarkerID = marker_id;
		marker.OpSeq = it->second.OpSeq;
		marker.CellX = it->second.CellX;
		marker.CellY = it->second.CellY;
		marker.Label = it->second.Label;
		return(marker);
	}


	/// <summary>Returns the owner's active markers on a cell, newest first.</summary>
	std::vector<Marker> State::Markers_At(std::uint8_t owner, int cell_x, int cell_y) const
	{
		std::vector<Marker> result;
		if (owner >= MAX_OWNERS) {
			return(result);
		}
		for (auto it = Owners[owner].Markers.Records.rbegin(); it != Owners[owner].Markers.Records.rend(); ++it) {
			if (!it->second.Deleted && it->second.CellX == cell_x && it->second.CellY == cell_y) {
				Marker marker;
				marker.Owner = owner;
				marker.MarkerID = it->first;
				marker.OpSeq = it->second.OpSeq;
				marker.CellX = it->second.CellX;
				marker.CellY = it->second.CellY;
				marker.Label = it->second.Label;
				result.push_back(std::move(marker));
			}
		}
		return(result);
	}


	int State::Active_Count(void) const
	{
		int count = 0;
		for (std::size_t owner = 0; owner < MAX_OWNERS; owner++) {
			count += Owner_Count(static_cast<std::uint8_t>(owner));
		}
		return(count);
	}


	int State::Owner_Count(std::uint8_t owner) const
	{
		if (owner >= MAX_OWNERS) {
			return(0);
		}
		int count = 0;
		for (auto const & [marker_id, record] : Owners[owner].Markers.Records) {
			if (!record.Deleted) {
				count++;
			}
		}
		return(count);
	}
}
