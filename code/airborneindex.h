/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <algorithm>
#include <cstdint>
#include <unordered_map>
#include <vector>


/*
 * Tracks objects by cell and answers queries for the objects in a rectangle of
 * cells. Each object is stored in exactly one cell list, so a query never returns
 * the same object twice.
 */
template<class T>
class AirborneIndex
{
	public:
		struct Entry {
			int X;
			int Y;
		};

		AirborneIndex(void) = default;
		AirborneIndex(AirborneIndex const &) = delete;
		AirborneIndex & operator = (AirborneIndex const &) = delete;

		bool Is_Tracked(T const * object) const;
		bool Track(T * object, int x, int y);
		bool Untrack(T * object);
		bool Update_Position(T * object, int x, int y);

		void Query_Bounds(int min_x, int min_y, int max_x, int max_y, std::vector<T *> & results) const;
		void Query_Cell(int x, int y, std::vector<T *> & results) const;

		void Clear(void);
		int Count(void) const;

	private:
		static std::uint64_t Key(int x, int y);
		void Remove_From_Cell(T * object, int x, int y);

		std::unordered_map<T const *, Entry> Entries;
		std::unordered_map<std::uint64_t, std::vector<T *>> Cells;
};


template<class T>
std::uint64_t AirborneIndex<T>::Key(int x, int y)
{
	return((std::uint64_t)(std::uint32_t)x << 32) | (std::uint32_t)y;
}


template<class T>
void AirborneIndex<T>::Remove_From_Cell(T * object, int x, int y)
{
	auto const cell = Cells.find(Key(x, y));
	if (cell == Cells.end()) {
		return;
	}

	std::vector<T *> & objects = cell->second;
	objects.erase(std::remove(objects.begin(), objects.end(), object), objects.end());
	if (objects.empty()) {
		Cells.erase(cell);
	}
}


template<class T>
bool AirborneIndex<T>::Is_Tracked(T const * object) const
{
	return(Entries.find(object) != Entries.end());
}


template<class T>
bool AirborneIndex<T>::Track(T * object, int x, int y)
{
	if (object == nullptr) {
		return(false);
	}

	auto const existing = Entries.find(object);
	if (existing != Entries.end()) {
		if (existing->second.X == x && existing->second.Y == y) {
			return(false);
		}
		Remove_From_Cell(object, existing->second.X, existing->second.Y);
		existing->second.X = x;
		existing->second.Y = y;
		Cells[Key(x, y)].push_back(object);
		return(true);
	}

	Entries.emplace(object, Entry{x, y});
	Cells[Key(x, y)].push_back(object);
	return(true);
}


template<class T>
bool AirborneIndex<T>::Untrack(T * object)
{
	auto const existing = Entries.find(object);
	if (existing == Entries.end()) {
		return(false);
	}

	Remove_From_Cell(object, existing->second.X, existing->second.Y);
	Entries.erase(existing);
	return(true);
}


template<class T>
bool AirborneIndex<T>::Update_Position(T * object, int x, int y)
{
	auto const existing = Entries.find(object);
	if (existing == Entries.end() || (existing->second.X == x && existing->second.Y == y)) {
		return(false);
	}

	Remove_From_Cell(object, existing->second.X, existing->second.Y);
	existing->second.X = x;
	existing->second.Y = y;
	Cells[Key(x, y)].push_back(object);
	return(true);
}


template<class T>
void AirborneIndex<T>::Query_Bounds(int min_x, int min_y, int max_x, int max_y, std::vector<T *> & results) const
{
	results.clear();
	for (int x = min_x; x <= max_x; x++) {
		for (int y = min_y; y <= max_y; y++) {
			auto const cell = Cells.find(Key(x, y));
			if (cell != Cells.end()) {
				results.insert(results.end(), cell->second.begin(), cell->second.end());
			}
		}
	}
}


template<class T>
void AirborneIndex<T>::Query_Cell(int x, int y, std::vector<T *> & results) const
{
	Query_Bounds(x, y, x, y, results);
}


template<class T>
void AirborneIndex<T>::Clear(void)
{
	Entries.clear();
	Cells.clear();
}


template<class T>
int AirborneIndex<T>::Count(void) const
{
	return((int)Entries.size());
}
