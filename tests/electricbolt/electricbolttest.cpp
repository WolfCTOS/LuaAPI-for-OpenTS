/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Checks the electric bolt's configurable limits, polyline geometry, presentation random source
// and lifetime rule.
//
// Needs no game data.

#include "electricbolt.h"

#include "_rand.h"
#include "random.h"
#include "syncrechook.h"

#include "doctest/doctest.h"

#include <algorithm>
#include <cmath>
#include <limits>

SyncRecorderClass SyncRecorder;

void Sync_Record_Random_Impl(Random2Class const &, int, int, int, bool, unsigned)
{
}


TEST_CASE("Electric bolt values are limited to their supported ranges")
{
	CHECK(Clamp_Electric_Bolt_Segment_Count(-20) == 0);
	CHECK(Clamp_Electric_Bolt_Segment_Count(0) == 0);
	CHECK(Clamp_Electric_Bolt_Segment_Count(8) == 8);
	CHECK(Clamp_Electric_Bolt_Segment_Count(1000) == ELECTRIC_BOLT_MAX_SEGMENTS);

	CHECK(Clamp_Electric_Bolt_Lifetime(-20) == 0);
	CHECK(Clamp_Electric_Bolt_Lifetime(0) == 0);
	CHECK(Clamp_Electric_Bolt_Lifetime(17) == 17);
	CHECK(Clamp_Electric_Bolt_Lifetime(61) == ELECTRIC_BOLT_MAX_LIFETIME);

	CHECK(Clamp_Electric_Bolt_Iterations(-20) == 1);
	CHECK(Clamp_Electric_Bolt_Iterations(0) == 1);
	CHECK(Clamp_Electric_Bolt_Iterations(1) == 1);
	CHECK(Clamp_Electric_Bolt_Iterations(100) == ELECTRIC_BOLT_MAX_ITERATIONS);

	CHECK(Clamp_Electric_Bolt_Deviation(-1.0f) == 0.0f);
	CHECK(Clamp_Electric_Bolt_Deviation(1.0f) == 1.0f);
	CHECK(Clamp_Electric_Bolt_Deviation(100.0f) == ELECTRIC_BOLT_MAX_DEVIATION);
	CHECK(Clamp_Electric_Bolt_Deviation(std::numeric_limits<float>::quiet_NaN()) == ELECTRIC_BOLT_DEFAULT_DEVIATION);
	CHECK(Clamp_Electric_Bolt_Deviation(std::numeric_limits<float>::infinity()) == ELECTRIC_BOLT_DEFAULT_DEVIATION);
}


TEST_CASE("An electric bolt reaches both ends and draws straight at zero deviation")
{
	Coord const start(100, 200, 300);
	Coord const end(100 + 8 * 256, 200 + 4 * 256, 300 + 2 * 256);
	Coord points[ELECTRIC_BOLT_MAX_SEGMENTS + 1];

	int const count = Build_Electric_Bolt_Points(start, end, 8, 0.0f, points, ELECTRIC_BOLT_MAX_SEGMENTS + 1);
	REQUIRE(count == 9);
	CHECK(points[0] == start);
	CHECK(points[count - 1] == end);

	for (int i = 1; i < count - 1; i++) {
		CHECK(points[i].X == start.X + (end.X - start.X) * i / 8);
		CHECK(points[i].Y == start.Y + (end.Y - start.Y) * i / 8);
		CHECK(points[i].Z == start.Z + (end.Z - start.Z) * i / 8);
	}
}


TEST_CASE("An electric bolt with zero or one segment is a single straight segment")
{
	Coord const start(10, 20, 30);
	Coord const end(500, 400, 150);
	Coord points[ELECTRIC_BOLT_MAX_SEGMENTS + 1];

	for (int segments : { -5, 0, 1 }) {
		int const count = Build_Electric_Bolt_Points(start, end, segments, 1.0f, points, ELECTRIC_BOLT_MAX_SEGMENTS + 1);
		REQUIRE(count == 2);
		CHECK(points[0] == start);
		CHECK(points[1] == end);
	}
}


TEST_CASE("An electric bolt stays within its deviation and keeps its ends")
{
	NonCriticalRandomNumber = 0x1234;
	Coord const start(0, 0, 0);
	Coord const end(16 * CELL_LEPTON_W, 0, 0);
	int const distance = start.Distance_To(end);
	int const max_deviation = static_cast<int>(ELECTRIC_BOLT_DEFAULT_DEVIATION * distance * 23.0 / CELL_LEPTON_W);
	REQUIRE(max_deviation > 0);

	Random2Class expected(0x1234);
	Coord points[ELECTRIC_BOLT_MAX_SEGMENTS + 1];
	int const count = Build_Electric_Bolt_Points(start, end, 8, ELECTRIC_BOLT_DEFAULT_DEVIATION, points, ELECTRIC_BOLT_MAX_SEGMENTS + 1);
	REQUIRE(count == 9);
	CHECK(points[0] == start);
	CHECK(points[count - 1] == end);

	bool jagged = false;
	for (int i = 1; i < count - 1; i++) {
		int const offset_x = expected(-max_deviation, max_deviation);
		int const offset_y = expected(-max_deviation, max_deviation);
		int const offset_z = expected(-max_deviation, max_deviation);

		CHECK(points[i].X == start.X + (end.X - start.X) * i / 8 + offset_x);
		CHECK(points[i].Y == start.Y + (end.Y - start.Y) * i / 8 + offset_y);
		CHECK(points[i].Z == start.Z + (end.Z - start.Z) * i / 8 + offset_z);
		CHECK(std::abs(points[i].X - (start.X + (end.X - start.X) * i / 8)) <= max_deviation);
		CHECK(std::abs(points[i].Y - (start.Y + (end.Y - start.Y) * i / 8)) <= max_deviation);
		CHECK(std::abs(points[i].Z - (start.Z + (end.Z - start.Z) * i / 8)) <= max_deviation);

		if (offset_x != 0 || offset_y != 0 || offset_z != 0) {
			jagged = true;
		}
	}
	CHECK(jagged);
}


TEST_CASE("Straight electric bolt geometry consumes no presentation randomness")
{
	NonCriticalRandomNumber = 123;
	Random2Class expected(123);
	Coord points[ELECTRIC_BOLT_MAX_SEGMENTS + 1];

	Build_Electric_Bolt_Points(Coord(0, 0, 0), Coord(1024, 0, 0), 8, 0.0f, points, ELECTRIC_BOLT_MAX_SEGMENTS + 1);

	CHECK(NonCriticalRandomNumber(0, 1000000) == expected(0, 1000000));
}


TEST_CASE("Electric bolt geometry respects its output capacity")
{
	Coord const start(0, 0, 0);
	Coord const end(1024, 0, 0);
	Coord points[ELECTRIC_BOLT_MAX_SEGMENTS + 1];

	CHECK(Build_Electric_Bolt_Points(start, end, 8, 0.0f, nullptr, ELECTRIC_BOLT_MAX_SEGMENTS + 1) == 0);
	CHECK(Build_Electric_Bolt_Points(start, end, 8, 0.0f, points, 1) == 0);

	REQUIRE(Build_Electric_Bolt_Points(start, end, 8, 0.0f, points, 2) == 2);
	CHECK(points[0] == start);
	CHECK(points[1] == end);

	REQUIRE(Build_Electric_Bolt_Points(start, end, 1000, 0.0f, points, 5) == 5);
	CHECK(points[0] == start);
	CHECK(points[4] == end);
}


TEST_CASE("An electric bolt expires after its lifetime and draws nothing at zero")
{
	CHECK(Is_Electric_Bolt_Expired(0, 0));
	CHECK(Is_Electric_Bolt_Expired(10, 0));
	CHECK(Is_Electric_Bolt_Expired(0, -5));
	CHECK(!Is_Electric_Bolt_Expired(0, 1));
	CHECK(!Is_Electric_Bolt_Expired(16, 17));
	CHECK(Is_Electric_Bolt_Expired(17, 17));
	CHECK(Is_Electric_Bolt_Expired(18, 17));
}
