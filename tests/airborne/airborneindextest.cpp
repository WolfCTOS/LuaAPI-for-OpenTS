/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Tests the airborne object index: objects are found in their tracked cell,
// moving an object between cells leaves no stale entry, removal clears every
// query, and rebuilding an index from object state returns each object once.

#include "airborneindex.h"

#include "doctest/doctest.h"

#include <vector>


namespace {

struct DummyObject
{
	int X;
	int Y;
};

bool Contains(std::vector<DummyObject *> const & results, DummyObject * object)
{
	for (DummyObject * entry : results) {
		if (entry == object) {
			return(true);
		}
	}
	return(false);
}

int Count_Of(std::vector<DummyObject *> const & results, DummyObject * object)
{
	int count = 0;
	for (DummyObject * entry : results) {
		if (entry == object) {
			count++;
		}
	}
	return(count);
}

}


TEST_CASE("an object is found in its tracked cell once")
{
	DummyObject object{3, 4};
	AirborneIndex<DummyObject> index;

	CHECK(index.Track(&object, object.X, object.Y));
	CHECK(index.Is_Tracked(&object));
	CHECK(index.Count() == 1);

	std::vector<DummyObject *> results;
	index.Query_Cell(object.X, object.Y, results);
	REQUIRE(results.size() == 1);
	CHECK(results[0] == &object);

	index.Query_Bounds(2, 3, 4, 5, results);
	CHECK(Count_Of(results, &object) == 1);
}


TEST_CASE("moving between cells leaves no stale entry or duplicate")
{
	DummyObject object{3, 4};
	AirborneIndex<DummyObject> index;

	REQUIRE(index.Track(&object, object.X, object.Y));
	object.X = 8;
	object.Y = 4;
	REQUIRE(index.Update_Position(&object, object.X, object.Y));
	CHECK(index.Count() == 1);

	std::vector<DummyObject *> results;
	index.Query_Cell(3, 4, results);
	CHECK(results.empty());

	index.Query_Cell(object.X, object.Y, results);
	REQUIRE(results.size() == 1);
	CHECK(results[0] == &object);

	index.Query_Bounds(2, 3, 9, 5, results);
	CHECK(Count_Of(results, &object) == 1);

	CHECK_FALSE(index.Track(&object, object.X, object.Y));
	index.Query_Cell(object.X, object.Y, results);
	CHECK(Count_Of(results, &object) == 1);
}


TEST_CASE("tracking an object at a new cell updates its cell")
{
	DummyObject object{1, 1};
	AirborneIndex<DummyObject> index;

	REQUIRE(index.Track(&object, 1, 1));
	CHECK(index.Track(&object, 2, 1));
	CHECK(index.Count() == 1);

	std::vector<DummyObject *> results;
	index.Query_Cell(1, 1, results);
	CHECK(results.empty());

	index.Query_Cell(2, 1, results);
	REQUIRE(results.size() == 1);
	CHECK(results[0] == &object);
}


TEST_CASE("untracking removes the object from every query")
{
	DummyObject object{5, 6};
	AirborneIndex<DummyObject> index;

	REQUIRE(index.Track(&object, object.X, object.Y));
	std::vector<DummyObject *> results;
	index.Query_Cell(object.X, object.Y, results);
	REQUIRE(results.size() == 1);

	CHECK(index.Untrack(&object));
	CHECK_FALSE(index.Is_Tracked(&object));
	CHECK(index.Count() == 0);
	CHECK_FALSE(index.Untrack(&object));

	index.Query_Cell(object.X, object.Y, results);
	CHECK(results.empty());
	index.Query_Bounds(0, 0, 10, 10, results);
	CHECK(results.empty());
}


TEST_CASE("a query clears any earlier results")
{
	DummyObject object{2, 2};
	AirborneIndex<DummyObject> index;
	REQUIRE(index.Track(&object, object.X, object.Y));

	std::vector<DummyObject *> results;
	index.Query_Cell(2, 2, results);
	REQUIRE(results.size() == 1);

	index.Query_Cell(9, 9, results);
	CHECK(results.empty());
}


TEST_CASE("rebuilding an index from object state returns the same objects once")
{
	DummyObject objects[3]{
		{1, 1},
		{4, 2},
		{4, 2},
	};

	AirborneIndex<DummyObject> before;
	for (DummyObject & object : objects) {
		REQUIRE(before.Track(&object, object.X, object.Y));
	}

	for (DummyObject & object : objects) {
		object.X += 2;
	}

	AirborneIndex<DummyObject> after;
	for (DummyObject & object : objects) {
		REQUIRE(after.Track(&object, object.X, object.Y));
	}

	std::vector<DummyObject *> before_results;
	std::vector<DummyObject *> after_results;
	before.Query_Bounds(0, 0, 10, 10, before_results);
	after.Query_Bounds(0, 0, 10, 10, after_results);

	CHECK(before.Count() == 3);
	CHECK(after.Count() == 3);
	CHECK(before_results.size() == 3);
	CHECK(after_results.size() == 3);
	for (DummyObject & object : objects) {
		CHECK(Count_Of(before_results, &object) == 1);
		CHECK(Count_Of(after_results, &object) == 1);
	}

	after.Query_Cell(3, 1, after_results);
	CHECK(after_results.size() == 1);
	after.Query_Cell(6, 2, after_results);
	CHECK(after_results.size() == 2);
}
