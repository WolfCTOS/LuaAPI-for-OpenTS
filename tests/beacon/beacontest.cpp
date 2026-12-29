/*******************************************************************************
 *                                O P E N T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Exercises the mission-beacon wire format, limits, audience rules and convergence without
// starting the engine or loading game data.

#include "netbeacon.h"

#include "doctest/doctest.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <tuple>
#include <vector>


namespace {

using namespace NetBeacon;


Limits Fast_Limits(void)
{
	Limits limits;
	limits.OwnerLimit = 3;
	limits.MatchLimit = 6;
	limits.LabelMaxBytes = 127;
	limits.ChangesPerSecond = 100;
	limits.Burst = 100;
	return(limits);
}


std::vector<Marker> Sorted_Markers(std::vector<Marker> markers)
{
	std::sort(markers.begin(), markers.end(), [](Marker const & left, Marker const & right) {
		return(std::tie(left.Owner, left.MarkerID, left.CellX, left.CellY, left.Label)
			< std::tie(right.Owner, right.MarkerID, right.CellX, right.CellY, right.Label));
	});
	return(markers);
}


void Check_Same_Markers(State const & state, std::vector<Marker> const & expected)
{
	CHECK(Sorted_Markers(state.Markers()) == Sorted_Markers(expected));
}


Operation Remote_Place(std::uint8_t owner, std::uint32_t mission, std::uint32_t seq, int x, int y, std::string label = "marker")
{
	Operation op;
	op.Kind = OpKind::PLACE;
	op.Owner = owner;
	op.Mission = mission;
	op.OpSeq = seq;
	op.MarkerID = seq;
	op.CellX = x;
	op.CellY = y;
	op.Label = std::move(label);
	return(op);
}


}


TEST_CASE("beacon limits have the documented defaults and clamp to finite ranges")
{
	Limits const defaults;
	CHECK(defaults.OwnerLimit == 16);
	CHECK(defaults.MatchLimit == 128);
	CHECK(defaults.LabelMaxBytes == 127);
	CHECK(defaults.ChangesPerSecond == 4);
	CHECK(defaults.Burst == 8);

	Limits low;
	low.OwnerLimit = -5;
	low.MatchLimit = 0;
	low.LabelMaxBytes = 0;
	low.ChangesPerSecond = 0;
	low.Burst = 0;
	Limits const clamped_low = Sanitize_Limits(low);
	CHECK(clamped_low.OwnerLimit == MIN_OWNER_LIMIT);
	CHECK(clamped_low.MatchLimit == MIN_MATCH_LIMIT);
	CHECK(clamped_low.LabelMaxBytes == MIN_LABEL_MAX_BYTES);
	CHECK(clamped_low.ChangesPerSecond == MIN_CHANGES_PER_SECOND);
	CHECK(clamped_low.Burst == MIN_BURST);

	Limits high;
	high.OwnerLimit = 100000;
	high.MatchLimit = 100000;
	high.LabelMaxBytes = 100000;
	high.ChangesPerSecond = 100000;
	high.Burst = 100000;
	Limits const clamped_high = Sanitize_Limits(high);
	CHECK(clamped_high.OwnerLimit == MAX_OWNER_LIMIT);
	CHECK(clamped_high.MatchLimit == MAX_MATCH_LIMIT);
	CHECK(clamped_high.LabelMaxBytes == MAX_LABEL_LIMIT_BYTES);
	CHECK(clamped_high.ChangesPerSecond == MAX_CHANGES_PER_SECOND);
	CHECK(clamped_high.Burst == MAX_BURST);
}


TEST_CASE("beacon labels require valid UTF-8 and at most the configured byte count")
{
	CHECK(Is_Valid_UTF8("plain text"));
	CHECK(Is_Valid_UTF8("pr\xC3\xBC""fer"));
	CHECK(Is_Valid_UTF8("\xE2\x9C\x93"));
	CHECK(Is_Valid_UTF8("\xF0\x9F\x9A\xA9"));

	CHECK_FALSE(Is_Valid_UTF8("\xFF"));
	CHECK_FALSE(Is_Valid_UTF8("\xC0\xAF"));
	CHECK_FALSE(Is_Valid_UTF8("\xED\xA0\x80"));
	CHECK_FALSE(Is_Valid_UTF8("cut\xE2\x9C"));

	CHECK(Is_Valid_Label("ok", 2));
	CHECK_FALSE(Is_Valid_Label("ok!", 2));
	CHECK_FALSE(Is_Valid_Label(std::string_view("a\0b", 3), 127));
	CHECK(Is_Valid_Label(std::string(127, 'a'), 127));
	CHECK_FALSE(Is_Valid_Label(std::string(128, 'a'), 127));
}


TEST_CASE("beacon operations round-trip on the wire and malformed bytes are refused")
{
	Operation op;
	op.Kind = OpKind::PLACE;
	op.Owner = 2;
	op.Target = 0;
	op.Mission = 42;
	op.OpSeq = 5;
	op.MarkerID = 5;
	op.CellX = 10;
	op.CellY = 20;
	op.Label = "go here";
	op.SnapshotRevision = 0;
	op.ChunkIndex = 0;
	op.ChunkCount = 0;
	op.SnapshotCount = 0;

	std::vector<std::byte> buffer(MAX_WIRE_SIZE);
	std::size_t const size = Encode(op, buffer);
	REQUIRE(size == HEADER_SIZE + op.Label.size());
	buffer.resize(size);

	Operation decoded;
	REQUIRE(Decode(buffer, Limits{}, decoded) == DecodeError::NONE);
	CHECK(decoded.Kind == OpKind::PLACE);
	CHECK(decoded.Owner == 2);
	CHECK(decoded.Mission == 42);
	CHECK(decoded.OpSeq == 5);
	CHECK(decoded.MarkerID == 5);
	CHECK(decoded.CellX == 10);
	CHECK(decoded.CellY == 20);
	CHECK(decoded.Label == "go here");

	std::vector<std::byte> bad_version = buffer;
	bad_version[0] = std::byte{2};
	CHECK(Decode(bad_version, Limits{}, decoded) == DecodeError::BAD_VERSION);

	std::vector<std::byte> bad_kind = buffer;
	bad_kind[1] = std::byte{99};
	CHECK(Decode(bad_kind, Limits{}, decoded) == DecodeError::BAD_KIND);

	std::vector<std::byte> bad_owner = buffer;
	bad_owner[2] = std::byte{200};
	CHECK(Decode(bad_owner, Limits{}, decoded) == DecodeError::INVALID_OWNER);

	std::vector<std::byte> truncated(buffer.begin(), buffer.begin() + 12);
	CHECK(Decode(truncated, Limits{}, decoded) == DecodeError::TOO_SHORT);

	std::vector<std::byte> short_payload(buffer.begin(), buffer.end() - 1);
	CHECK(Decode(short_payload, Limits{}, decoded) == DecodeError::INVALID_LENGTH);

	Limits small;
	small.LabelMaxBytes = 3;
	CHECK(Decode(buffer, small, decoded) == DecodeError::LABEL_TOO_LONG);

	Operation invalid_label = op;
	invalid_label.Label = std::string("\xFF", 1);
	REQUIRE(Encode(invalid_label, buffer) == HEADER_SIZE + 1);
	buffer.resize(HEADER_SIZE + 1);
	CHECK(Decode(buffer, Limits{}, decoded) == DecodeError::INVALID_UTF8);

	Operation embedded_nul = op;
	embedded_nul.Label = std::string("a\0b", 3);
	CHECK(Encode(embedded_nul, buffer) == 0);

	Operation too_long = op;
	too_long.Label = std::string(128, 'a');
	CHECK(Encode(too_long, buffer) == 0);
}


TEST_CASE("beacon audiences allow owners, mutual allies, full-map observers and allied coaches")
{
	CHECK(Can_See_Marker(ViewerKind::PLAYER, 1, 1, true, false));
	CHECK(Can_See_Marker(ViewerKind::PLAYER, 1, 2, true, true));
	CHECK_FALSE(Can_See_Marker(ViewerKind::PLAYER, 1, 2, true, false));
	CHECK_FALSE(Can_See_Marker(ViewerKind::PLAYER, 1, 2, false, true));

	CHECK(Can_See_Marker(ViewerKind::OBSERVER, 7, 2, true, false));
	CHECK_FALSE(Can_See_Marker(ViewerKind::OBSERVER, 7, 2, false, false));

	CHECK(Can_See_Marker(ViewerKind::COACH, 1, 2, true, true));
	CHECK_FALSE(Can_See_Marker(ViewerKind::COACH, 1, 2, true, false));
	CHECK_FALSE(Can_See_Marker(ViewerKind::COACH, 1, 2, false, true));

	CHECK(Can_Modify_Marker(ViewerKind::PLAYER, 1, 1, true));
	CHECK_FALSE(Can_Modify_Marker(ViewerKind::PLAYER, 1, 2, true));
	CHECK_FALSE(Can_Modify_Marker(ViewerKind::PLAYER, 1, 1, false));
	CHECK_FALSE(Can_Modify_Marker(ViewerKind::OBSERVER, 1, 1, true));
	CHECK_FALSE(Can_Modify_Marker(ViewerKind::COACH, 1, 1, true));
}


TEST_CASE("owner limit replaces the oldest marker and match limit refuses a new owner's placement")
{
	Limits limits = Fast_Limits();
	State state(limits);
	state.Set_Map_Bounds(64, 64);
	state.Reset_Mission(0);

	Operation op;
	CHECK(state.Place(0, 1, 1, "a", op));
	CHECK(state.Place(0, 2, 2, "b", op));
	CHECK(state.Place(0, 3, 3, "c", op));
	CHECK(state.Owner_Count(0) == 3);

	CHECK(state.Place(0, 4, 4, "d", op));
	CHECK(state.Owner_Count(0) == 3);
	CHECK_FALSE(state.Find_Marker(0, 1));
	CHECK(state.Find_Marker(0, 2));
	CHECK(state.Find_Marker(0, 3));
	CHECK(state.Find_Marker(0, 4));

	// A second owner takes the total to six, the match limit.
	CHECK(state.Apply(Remote_Place(1, state.Local_Mission(), 1, 5, 5), 1) == Result::APPLIED);
	CHECK(state.Apply(Remote_Place(2, state.Local_Mission(), 1, 6, 6), 2) == Result::APPLIED);
	CHECK(state.Apply(Remote_Place(3, state.Local_Mission(), 1, 7, 7), 3) == Result::APPLIED);
	CHECK(state.Active_Count() == 6);

	// Owner 0 is at its own limit, so replacing its oldest keeps the total at six.
	CHECK(state.Place(0, 8, 8, "e", op));
	CHECK(state.Active_Count() == 6);
	CHECK(state.Find_Marker(1, 1));
	CHECK(state.Find_Marker(2, 1));
	CHECK(state.Find_Marker(3, 1));

	// Owner 1 is below its own limit and would add a seventh marker, so the match limit refuses it.
	CHECK(state.Apply(Remote_Place(1, state.Local_Mission(), 2, 9, 9), 1) == Result::REFUSED_LIMIT);
	CHECK(state.Active_Count() == 6);
	CHECK(state.Owner_Count(1) == 1);
	CHECK_FALSE(state.Find_Marker(0, 2));
	CHECK(state.Find_Marker(0, 3));
	CHECK(state.Find_Marker(0, 4));
	CHECK(state.Find_Marker(0, 5));
}


TEST_CASE("forged owners, invalid cells, invalid UTF-8 and oversized labels are refused")
{
	Limits limits = Fast_Limits();
	limits.LabelMaxBytes = 4;
	State state(limits);
	state.Set_Map_Bounds(32, 32);
	state.Reset_Mission(0);

	Operation forged = Remote_Place(1, state.Local_Mission(), 1, 1, 1);
	forged.Owner = 2;
	CHECK(state.Apply(forged, 1) == Result::REFUSED_OWNER);

	Operation bad_cell = Remote_Place(1, state.Local_Mission(), 1, -1, 1, "ok");
	CHECK(state.Apply(bad_cell, 1) == Result::REFUSED_CELL);
	Operation bad_cell2 = Remote_Place(1, state.Local_Mission(), 1, 32, 1, "ok");
	CHECK(state.Apply(bad_cell2, 1) == Result::REFUSED_CELL);

	Operation bad_utf8 = Remote_Place(1, state.Local_Mission(), 1, 1, 1, std::string("\xC0\xAF", 2));
	CHECK(state.Apply(bad_utf8, 1) == Result::REFUSED_LABEL);

	Operation too_long = Remote_Place(1, state.Local_Mission(), 1, 1, 1, "12345");
	CHECK(state.Apply(too_long, 1) == Result::REFUSED_LABEL);

	Operation old_mission = Remote_Place(1, 0, 1, 1, 1, "ok");
	CHECK(state.Apply(old_mission, 1) == Result::REFUSED_MISSION);

	CHECK(state.Active_Count() == 0);
}


TEST_CASE("beacon changes honor the default burst of eight and four changes per second")
{
	State state;
	state.Set_Map_Bounds(64, 64);
	state.Reset_Mission(0);

	Operation op;
	for (int index = 0; index < 8; index++) {
		CHECK(state.Place(0, index, 0, "x", op));
	}
	CHECK_FALSE(state.Place(0, 9, 0, "x", op));
	CHECK(state.Owner_Count(0) == 8);

	// 250 ms at four per second refills one token.
	CHECK(state.Place(250, 9, 0, "x", op));
	CHECK_FALSE(state.Place(250, 10, 0, "x", op));
	CHECK(state.Place(500, 10, 0, "x", op));
	CHECK(state.Owner_Count(0) == 10);

	// A longer idle returns the burst, never more than it.
	CHECK(state.Place(10000, 11, 0, "x", op));
	for (int index = 12; index < 19; index++) {
		CHECK(state.Place(10000, index, 0, "x", op));
	}
	CHECK_FALSE(state.Place(10000, 20, 0, "x", op));
}


TEST_CASE("reordered, duplicated and lost beacon operations converge with snapshot repair")
{
	Limits limits = Fast_Limits();
	State author(limits);
	author.Set_Map_Bounds(64, 64);
	author.Reset_Mission(1);

	std::vector<Operation> ops;
	Operation op;
	REQUIRE(author.Place(0, 1, 1, "one", op));
	ops.push_back(op);
	REQUIRE(author.Place(0, 2, 2, "two", op));
	ops.push_back(op);
	REQUIRE(author.Update(0, 1, "ONE", op));
	ops.push_back(op);
	REQUIRE(author.Delete(0, 2, op));
	ops.push_back(op);
	REQUIRE(author.Place(0, 3, 3, "three", op));
	ops.push_back(op);
	std::vector<Marker> const expected = author.Markers();

	// Deletion before its placement, out of order and duplicated.
	{
		State viewer(limits);
		viewer.Set_Map_Bounds(64, 64);
		viewer.Reset_Mission(0);
		CHECK(viewer.Apply(ops[4], 1) == Result::APPLIED);
		CHECK(viewer.Apply(ops[3], 1) == Result::APPLIED);
		CHECK(viewer.Apply(ops[3], 1) == Result::STALE);
		CHECK(viewer.Apply(ops[1], 1) == Result::STALE);
		CHECK(viewer.Apply(ops[0], 1) == Result::APPLIED);
		CHECK(viewer.Apply(ops[2], 1) == Result::APPLIED);
		CHECK(viewer.Apply(ops[2], 1) == Result::DUPLICATE_OP);
		Check_Same_Markers(viewer, expected);
	}

	// Lost placement and deletion, repaired by a snapshot.
	{
		State viewer(limits);
		viewer.Set_Map_Bounds(64, 64);
		viewer.Reset_Mission(0);
		CHECK(viewer.Apply(ops[0], 1) == Result::APPLIED);
		CHECK(viewer.Apply(ops[2], 1) == Result::APPLIED);
		CHECK(viewer.Apply(ops[4], 1) == Result::APPLIED);
		CHECK(viewer.Needs_Repair(1));

		Operation status = author.Make_Status();
		CHECK(viewer.Apply(status, 1) == Result::APPLIED);
		Operation request;
		CHECK(viewer.Build_Repair_Request(1000, 1, request));
		CHECK(request.Kind == OpKind::REQUEST);
		CHECK(request.Target == 1);
		CHECK_FALSE(viewer.Build_Repair_Request(1100, 1, request));

		std::vector<Operation> const chunks = author.Make_Snapshot();
		REQUIRE(chunks.size() == 2);
		std::vector<Operation> reversed(chunks.rbegin(), chunks.rend());
		CHECK(viewer.Apply(reversed[0], 1) == Result::BUFFERED);
		CHECK(viewer.Apply(reversed[0], 1) == Result::DUPLICATE_OP);
		CHECK(viewer.Apply(reversed[1], 1) == Result::APPLIED);
		Check_Same_Markers(viewer, expected);
		CHECK_FALSE(viewer.Needs_Repair(1));
	}

	// Lost final deletion: the periodic status announces a newer revision than the viewer has.
	{
		State viewer(limits);
		viewer.Set_Map_Bounds(64, 64);
		viewer.Reset_Mission(0);
		for (Operation const & item : ops) {
			CHECK(viewer.Apply(item, 1) == Result::APPLIED);
		}
		REQUIRE(author.Delete(0, 5, op));
		Operation status = author.Make_Status();
		CHECK(viewer.Apply(status, 1) == Result::APPLIED);
		CHECK(viewer.Needs_Repair(1));
		std::vector<Operation> const chunks = author.Make_Snapshot();
		for (Operation const & chunk : chunks) {
			CHECK(viewer.Apply(chunk, 1) == Result::APPLIED);
		}
		Check_Same_Markers(viewer, author.Markers());
	}
}


TEST_CASE("a new mission is empty and refuses operations from the previous mission")
{
	Limits limits = Fast_Limits();
	State author(limits);
	author.Set_Map_Bounds(64, 64);
	author.Reset_Mission(1);
	Operation op;
	REQUIRE(author.Place(0, 1, 1, "old", op));
	Operation const old_op = op;

	State viewer(limits);
	viewer.Set_Map_Bounds(64, 64);
	viewer.Reset_Mission(0);
	REQUIRE(viewer.Apply(old_op, 1) == Result::APPLIED);
	CHECK(viewer.Active_Count() == 1);

	viewer.Reset_Mission(0);
	CHECK(viewer.Active_Count() == 0);
	CHECK(viewer.Apply(old_op, 1) == Result::REFUSED_MISSION);
	CHECK(viewer.Active_Count() == 0);

	author.Reset_Mission(1);
	CHECK(author.Active_Count() == 0);
	REQUIRE(author.Place(0, 2, 2, "new", op));
	CHECK(op.Mission > old_op.Mission);
	CHECK(viewer.Apply(op, 1) == Result::APPLIED);
	CHECK(viewer.Active_Count() == 1);
	CHECK(viewer.Owner_Count(1) == 1);
}
