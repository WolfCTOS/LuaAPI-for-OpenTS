/*******************************************************************************
 *                                O P E N T S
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
#include <map>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>


/*
 * Mission beacons: wire format, limits, ordering and the per-machine copy of every
 * owner's markers. The engine integration lives in beacon.h/.cpp; this part has no
 * engine dependencies so it can be tested without game data.
 */
namespace NetBeacon
{
	constexpr std::size_t MAX_OWNERS = 64;
	constexpr std::size_t LABEL_CAPACITY = 128;
	constexpr std::size_t MAX_LABEL_BYTES = 127;
	constexpr std::size_t HEADER_SIZE = 33;
	constexpr std::size_t MAX_WIRE_SIZE = HEADER_SIZE + MAX_LABEL_BYTES;
	constexpr std::uint8_t PROTOCOL_VERSION = 1;

	constexpr int DEFAULT_OWNER_LIMIT = 16;
	constexpr int DEFAULT_MATCH_LIMIT = 128;
	constexpr int DEFAULT_LABEL_MAX_BYTES = 127;
	constexpr int DEFAULT_CHANGES_PER_SECOND = 4;
	constexpr int DEFAULT_BURST = 8;

	constexpr int MIN_OWNER_LIMIT = 1;
	constexpr int MAX_OWNER_LIMIT = 64;
	constexpr int MIN_MATCH_LIMIT = 1;
	constexpr int MAX_MATCH_LIMIT = 512;
	constexpr int MIN_LABEL_MAX_BYTES = 1;
	constexpr int MAX_LABEL_LIMIT_BYTES = 127;
	constexpr int MIN_CHANGES_PER_SECOND = 1;
	constexpr int MAX_CHANGES_PER_SECOND = 60;
	constexpr int MIN_BURST = 1;
	constexpr int MAX_BURST = 256;

	// A marker's wire size allows one operation per packet; snapshots send one marker per chunk.
	constexpr int REPAIR_REQUEST_INTERVAL_MS = 1000;
	constexpr int STATUS_INTERVAL_MS = 5000;
	constexpr std::size_t MAX_SNAPSHOT_ASSEMBLIES = 4;


	enum class OpKind : std::uint8_t
	{
		PLACE = 1,
		UPDATE = 2,
		REMOVE = 3,
		SNAPSHOT = 4,
		STATUS = 5,
		REQUEST = 6,
	};


	enum class DecodeError
	{
		NONE,
		TOO_SHORT,
		TOO_LONG,
		BAD_VERSION,
		BAD_KIND,
		INVALID_OWNER,
		INVALID_LENGTH,
		INVALID_UTF8,
		LABEL_TOO_LONG,
		EMBEDDED_NUL,
		COUNT,
	};


	enum class Result
	{
		APPLIED,
		BUFFERED,
		DUPLICATE_OP,
		STALE,
		REFUSED_OWNER,
		REFUSED_MISSION,
		REFUSED_KIND,
		REFUSED_CELL,
		REFUSED_LABEL,
		REFUSED_LIMIT,
		COUNT,
	};


	enum class ViewerKind
	{
		PLAYER,
		OBSERVER,
		COACH,
	};


	struct Limits
	{
		int OwnerLimit = DEFAULT_OWNER_LIMIT;
		int MatchLimit = DEFAULT_MATCH_LIMIT;
		int LabelMaxBytes = DEFAULT_LABEL_MAX_BYTES;
		int ChangesPerSecond = DEFAULT_CHANGES_PER_SECOND;
		int Burst = DEFAULT_BURST;
	};


	struct Operation
	{
		OpKind Kind = OpKind::PLACE;
		std::uint8_t Owner = 0;
		std::uint8_t Target = 0;
		std::uint32_t Mission = 0;
		std::uint32_t OpSeq = 0;
		std::uint32_t MarkerID = 0;
		std::int32_t CellX = 0;
		std::int32_t CellY = 0;
		std::uint32_t SnapshotRevision = 0;
		std::uint8_t ChunkIndex = 0;
		std::uint8_t ChunkCount = 0;
		std::uint16_t SnapshotCount = 0;
		std::string Label;
	};


	struct Marker
	{
		std::uint8_t Owner = 0;
		std::uint32_t MarkerID = 0;
		std::uint32_t OpSeq = 0;
		int CellX = 0;
		int CellY = 0;
		std::string Label;

		bool operator==(Marker const &) const = default;
	};


	Limits Sanitize_Limits(Limits const & limits) noexcept;
	bool Is_Valid_UTF8(std::string_view text) noexcept;
	bool Is_Valid_Label(std::string_view label, int max_bytes) noexcept;

	// Returns whether viewer may receive or display owner's markers, and whether it may edit them.
	bool Can_See_Marker(ViewerKind viewer_kind, std::uint8_t viewer, std::uint8_t owner, bool owner_active, bool mutual_ally) noexcept;
	bool Can_Modify_Marker(ViewerKind viewer_kind, std::uint8_t viewer, std::uint8_t owner, bool viewer_active) noexcept;

	char const * Decode_Error_Name(DecodeError error) noexcept;
	char const * Result_Name(Result result) noexcept;


	// Encodes one operation into out and returns the number of bytes written, or 0 if it does
	// not fit or the operation cannot be represented.
	std::size_t Encode(Operation const & op, std::span<std::byte> out) noexcept;
	DecodeError Decode(std::span<std::byte const> wire, Limits const & limits, Operation & out) noexcept;


	class RateLimiter
	{
		public:
			void Configure(int changes_per_second, int burst) noexcept;
			void Reset(void) noexcept;
			bool Try_Consume(std::int64_t now_ms) noexcept;

		private:
			int ChangesPerSecond = DEFAULT_CHANGES_PER_SECOND;
			int Burst = DEFAULT_BURST;
			std::int64_t LastTime = 0;
			std::int64_t TokensMilli = 0;
			bool HasTime = false;
	};


	class State
	{
		public:
			explicit State(Limits const & limits = Limits{});

			void Set_Limits(Limits const & limits) noexcept;
			Limits const & Get_Limits(void) const noexcept {return(LimitsValue);}
			void Set_Map_Bounds(int width, int height) noexcept;

			// Clears every marker and starts a new mission generation. Remote owners must send a
			// newer mission token before they are heard again.
			void Advance_Mission(void);
			void Start_Mission(std::uint8_t owner);
			void Reset_Mission(std::uint8_t owner);
			void Reset_All(void);

			bool Is_Active(void) const noexcept {return(MissionActive);}
			std::uint8_t Local_Owner(void) const noexcept {return(LocalOwner);}
			std::uint32_t Local_Mission(void) const noexcept {return(MissionToken);}
			std::uint32_t Local_Next_Sequence(void) const noexcept {return(LocalOpSeq + 1);}
			std::uint32_t Local_Revision(void) const noexcept {return(LocalOpSeq);}

			bool Place(std::int64_t now_ms, int cell_x, int cell_y, std::string_view label, Operation & out);
			bool Update(std::int64_t now_ms, std::uint32_t marker_id, std::string_view label, Operation & out);
			bool Delete(std::int64_t now_ms, std::uint32_t marker_id, Operation & out);

			Operation Make_Status(void) const noexcept;
			std::vector<Operation> Make_Snapshot(void) const;
			bool Build_Repair_Request(std::int64_t now_ms, std::uint8_t owner, Operation & out) noexcept;
			bool Accept_Request(Operation const & op, std::uint8_t sender) const noexcept;

			Result Apply(Operation const & op, std::uint8_t sender);

			void Remove_Owner(std::uint8_t owner);
			void Mark_Needs_Repair(std::uint8_t owner) noexcept;
			bool Needs_Repair(std::uint8_t owner) const noexcept;
			bool Has_Owner_Mission(std::uint8_t owner) const noexcept;
			std::uint32_t Owner_Mission(std::uint8_t owner) const noexcept;

			std::vector<Marker> Markers(void) const;
			std::vector<Marker> Markers_Of(std::uint8_t owner) const;
			std::optional<Marker> Find_Marker(std::uint8_t owner, std::uint32_t marker_id) const;
			std::vector<Marker> Markers_At(std::uint8_t owner, int cell_x, int cell_y) const;
			int Active_Count(void) const;
			int Owner_Count(std::uint8_t owner) const;
			RateLimiter const & Get_Rate_Limiter(void) const noexcept {return(Rate);}

		private:
			struct Record
			{
				std::uint32_t OpSeq = 0;
				bool Deleted = false;
				int CellX = 0;
				int CellY = 0;
				std::string Label;
			};

			struct OwnerState
			{
				std::map<std::uint32_t, Record> Records;
			};

			struct SnapshotAssembly
			{
				std::uint8_t ChunkCount = 0;
				std::uint16_t SnapshotCount = 0;
				std::vector<Marker> Chunks;
				std::vector<bool> Received;
			};

			struct OwnerHistory
			{
				OwnerState Markers;
				std::map<std::uint32_t, SnapshotAssembly> Snapshots;
				std::uint32_t AppliedRevision = 0;
				std::uint32_t HighestSeenOpSeq = 0;
				std::uint32_t ReportedRevision = 0;
				bool NeedsRepair = false;
				std::int64_t LastRepairRequest = -REPAIR_REQUEST_INTERVAL_MS;
			};

			bool Validate_Operation(Operation const & op) const noexcept;
			bool Apply_Local(Operation const & op);
			void Apply_Live_Operation(std::uint8_t owner, Operation const & op);
			void Evict_Oldest(std::uint8_t owner);
			Result Apply_Snapshot_Chunk(Operation const & op);
			void Merge_Snapshot(std::uint8_t owner, std::uint32_t revision, std::vector<Marker> const & markers);
			Result Check_Mission(Operation const & op);
			void Clear_Owner_State(std::uint8_t owner);
			void NoteLiveSequence(std::uint8_t owner, std::uint32_t op_seq);

			Limits LimitsValue;
			int MapWidth = 0;
			int MapHeight = 0;
			bool MissionActive = false;
			std::uint8_t LocalOwner = 0;
			std::uint32_t MissionToken = 0;
			std::uint32_t LocalOpSeq = 0;
			RateLimiter Rate;

			std::array<OwnerHistory, MAX_OWNERS> Owners;
			std::array<std::uint32_t, MAX_OWNERS> OwnerMission;
			std::array<bool, MAX_OWNERS> HasOwnerMission;
			std::array<bool, MAX_OWNERS> RequireNewMission;
	};
}
