/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "rtti.hh"

#include <algorithm>
#include <array>
#include <string_view>


enum SidebarModeType {
	SIDEBAR_MODE_DEFAULT = -1,
	SIDEBAR_MODE_CLASSIC = 0,
	SIDEBAR_MODE_TABBED = 1
};


enum SidebarTabType {
	SIDEBAR_TAB_STRUCTURE = 0,
	SIDEBAR_TAB_INFANTRY,
	SIDEBAR_TAB_UNIT,
	SIDEBAR_TAB_SPECIAL,
	SIDEBAR_TAB_COUNT,
	SIDEBAR_TAB_NONE = -1
};


// Reports whether two setting names match, ignoring ASCII case.
constexpr bool Sidebar_Names_Match(std::string_view left, std::string_view right)
{
	if (left.size() != right.size()) {
		return(false);
	}
	for (std::size_t index = 0; index < left.size(); index++) {
		char a = left[index];
		char b = right[index];
		if (a >= 'A' && a <= 'Z') a = char(a - 'A' + 'a');
		if (b >= 'A' && b <= 'Z') b = char(b - 'A' + 'a');
		if (a != b) {
			return(false);
		}
	}
	return(true);
}


// Maps a SidebarMode value to its layout. Every name other than "Tabbed", including an
// absent or invalid one, selects Classic.
constexpr SidebarModeType Sidebar_Mode_From_Name(std::string_view name)
{
	if (Sidebar_Names_Match(name, "Tabbed")) {
		return(SIDEBAR_MODE_TABBED);
	}
	return(SIDEBAR_MODE_CLASSIC);
}


constexpr char const * Sidebar_Mode_Name(SidebarModeType mode)
{
	if (mode == SIDEBAR_MODE_TABBED) {
		return("Tabbed");
	}
	return("Classic");
}


// Assigns each buildable kind to the tab that holds it. Structure holds every building,
// including defenses; Special holds aircraft and super weapons.
constexpr SidebarTabType Sidebar_Tab_For_Type(RTTIType type)
{
	switch (type) {
		case RTTI_BUILDINGTYPE:
		case RTTI_BUILDING:
			return(SIDEBAR_TAB_STRUCTURE);

		case RTTI_INFANTRYTYPE:
		case RTTI_INFANTRY:
			return(SIDEBAR_TAB_INFANTRY);

		case RTTI_UNITTYPE:
		case RTTI_UNIT:
			return(SIDEBAR_TAB_UNIT);

		case RTTI_AIRCRAFTTYPE:
		case RTTI_AIRCRAFT:
		case RTTI_SPECIAL:
			return(SIDEBAR_TAB_SPECIAL);

		default:
			return(SIDEBAR_TAB_NONE);
	}
}


// Returns the sidebar strip that stores the entries of a tab. Structures live in the first
// strip, as in the Classic layout, so the storage and the save layout are the same in both.
constexpr int Sidebar_Tab_Column(SidebarTabType tab)
{
	return(tab == SIDEBAR_TAB_STRUCTURE ? 0 : 1);
}


class SidebarTabStateClass
{
	public:
		SidebarTabStateClass(void) {
			Reset();
		}

		void Reset(void)
		{
			Counts.fill(0);
			ScrollPositions.fill(0);
			Marked.fill(false);
			ActiveTab = SIDEBAR_TAB_NONE;
			MaxVisible = 1;
		}

		static bool Is_Tab(int tab)
		{
			return(tab >= SIDEBAR_TAB_STRUCTURE && tab < SIDEBAR_TAB_COUNT);
		}

		void Set_Count(int tab, int count)
		{
			if (Is_Tab(tab)) {
				Counts[tab] = count > 0 ? count : 0;
			}
		}

		int Count(int tab) const
		{
			return(Is_Tab(tab) ? Counts[tab] : 0);
		}

		bool Is_Empty(int tab) const
		{
			return(Count(tab) <= 0);
		}

		int Active(void) const
		{
			return(ActiveTab);
		}

		bool Is_Active(int tab) const
		{
			return(ActiveTab == tab);
		}

		bool Is_Marked(int tab) const
		{
			return(Is_Tab(tab) && Marked[tab]);
		}

		// Marks a tab whose building or super weapon has just become ready. The active tab is
		// already open, so it is not marked.
		void Notify_Ready(int tab)
		{
			if (Is_Tab(tab) && tab != ActiveTab) {
				Marked[tab] = true;
			}
		}

		bool Clear_Mark(int tab)
		{
			if (Is_Tab(tab) && Marked[tab]) {
				Marked[tab] = false;
				return(true);
			}
			return(false);
		}

		// Opens a nonempty tab and clears its mark. Returns true when the active tab changed.
		bool Select_Tab(int tab)
		{
			if (!Is_Tab(tab) || Is_Empty(tab)) {
				return(false);
			}
			Clear_Mark(tab);
			if (ActiveTab == tab) {
				return(false);
			}
			ActiveTab = tab;
			return(true);
		}

		// Moves the active tab to the first nonempty tab when the active one is empty or unset.
		// Returns true when the active tab changed.
		bool Update_Active(void)
		{
			if (ActiveTab != SIDEBAR_TAB_NONE && !Is_Empty(ActiveTab)) {
				return(false);
			}
			int next = SIDEBAR_TAB_NONE;
			for (int tab = SIDEBAR_TAB_STRUCTURE; tab < SIDEBAR_TAB_COUNT; tab++) {
				if (!Is_Empty(tab)) {
					next = tab;
					break;
				}
			}
			if (next == ActiveTab) {
				return(false);
			}
			ActiveTab = next;
			if (Is_Tab(ActiveTab)) {
				Marked[ActiveTab] = false;
			}
			return(true);
		}

		void Set_Max_Visible(int max_visible)
		{
			MaxVisible = max_visible > 0 ? max_visible : 1;
			for (int tab = SIDEBAR_TAB_STRUCTURE; tab < SIDEBAR_TAB_COUNT; tab++) {
				ScrollPositions[tab] = std::clamp(ScrollPositions[tab], 0, Max_Scroll(tab));
			}
		}

		int Max_Scroll(int tab) const
		{
			if (!Is_Tab(tab)) {
				return(0);
			}
			return(std::max(0, Counts[tab] - MaxVisible));
		}

		int Scroll_Position(int tab) const
		{
			return(Is_Tab(tab) ? ScrollPositions[tab] : 0);
		}

		void Set_Scroll_Position(int tab, int top)
		{
			if (Is_Tab(tab)) {
				ScrollPositions[tab] = std::clamp(top, 0, Max_Scroll(tab));
			}
		}

	private:
		std::array<int, SIDEBAR_TAB_COUNT> Counts;
		std::array<int, SIDEBAR_TAB_COUNT> ScrollPositions;
		std::array<bool, SIDEBAR_TAB_COUNT> Marked;
		int ActiveTab;
		int MaxVisible;
};
