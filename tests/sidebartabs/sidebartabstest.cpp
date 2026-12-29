/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Tests the four-category mapping, sidebar layout setting names, and the local tab state that
// tracks counts, the active tab, per-tab scroll positions and ready marks.
//
// Needs no game data.

#include "sidebartabs.h"

#include "doctest/doctest.h"

#include <ostream>
#include <string_view>


TEST_CASE("SidebarMode reads Tabbed case-insensitively and treats every other value as Classic")
{
	CHECK(Sidebar_Mode_From_Name("Classic") == SIDEBAR_MODE_CLASSIC);
	CHECK(Sidebar_Mode_From_Name("classic") == SIDEBAR_MODE_CLASSIC);
	CHECK(Sidebar_Mode_From_Name("Tabbed") == SIDEBAR_MODE_TABBED);
	CHECK(Sidebar_Mode_From_Name("TABBED") == SIDEBAR_MODE_TABBED);
	CHECK(Sidebar_Mode_From_Name("") == SIDEBAR_MODE_CLASSIC);
	CHECK(Sidebar_Mode_From_Name("TabbedSidebar") == SIDEBAR_MODE_CLASSIC);
	CHECK(Sidebar_Mode_From_Name("unknown") == SIDEBAR_MODE_CLASSIC);
	CHECK(std::string_view(Sidebar_Mode_Name(SIDEBAR_MODE_CLASSIC)) == "Classic");
	CHECK(std::string_view(Sidebar_Mode_Name(SIDEBAR_MODE_TABBED)) == "Tabbed");
}


TEST_CASE("the four categories hold buildings, infantry, vehicles, and aircraft or super weapons")
{
	CHECK(Sidebar_Tab_For_Type(RTTI_BUILDINGTYPE) == SIDEBAR_TAB_STRUCTURE);
	CHECK(Sidebar_Tab_For_Type(RTTI_BUILDING) == SIDEBAR_TAB_STRUCTURE);
	CHECK(Sidebar_Tab_For_Type(RTTI_INFANTRYTYPE) == SIDEBAR_TAB_INFANTRY);
	CHECK(Sidebar_Tab_For_Type(RTTI_INFANTRY) == SIDEBAR_TAB_INFANTRY);
	CHECK(Sidebar_Tab_For_Type(RTTI_UNITTYPE) == SIDEBAR_TAB_UNIT);
	CHECK(Sidebar_Tab_For_Type(RTTI_UNIT) == SIDEBAR_TAB_UNIT);
	CHECK(Sidebar_Tab_For_Type(RTTI_AIRCRAFTTYPE) == SIDEBAR_TAB_SPECIAL);
	CHECK(Sidebar_Tab_For_Type(RTTI_AIRCRAFT) == SIDEBAR_TAB_SPECIAL);
	CHECK(Sidebar_Tab_For_Type(RTTI_SPECIAL) == SIDEBAR_TAB_SPECIAL);
	CHECK(Sidebar_Tab_For_Type(RTTI_NONE) == SIDEBAR_TAB_NONE);
	CHECK(Sidebar_Tab_For_Type(RTTI_ANIM) == SIDEBAR_TAB_NONE);

	CHECK(Sidebar_Tab_Column(SIDEBAR_TAB_STRUCTURE) == 0);
	CHECK(Sidebar_Tab_Column(SIDEBAR_TAB_INFANTRY) == 1);
	CHECK(Sidebar_Tab_Column(SIDEBAR_TAB_UNIT) == 1);
	CHECK(Sidebar_Tab_Column(SIDEBAR_TAB_SPECIAL) == 1);
}


TEST_CASE("the active tab follows the first nonempty tab in Structure, Infantry, Unit, Special order")
{
	SidebarTabStateClass state;
	CHECK(state.Active() == SIDEBAR_TAB_NONE);
	CHECK(!state.Update_Active());

	state.Set_Count(SIDEBAR_TAB_SPECIAL, 2);
	state.Set_Count(SIDEBAR_TAB_UNIT, 1);
	CHECK(state.Update_Active());
	CHECK(state.Active() == SIDEBAR_TAB_UNIT);

	state.Set_Count(SIDEBAR_TAB_UNIT, 0);
	CHECK(state.Update_Active());
	CHECK(state.Active() == SIDEBAR_TAB_SPECIAL);

	state.Set_Count(SIDEBAR_TAB_INFANTRY, 1);
	state.Set_Count(SIDEBAR_TAB_SPECIAL, 0);
	CHECK(state.Update_Active());
	CHECK(state.Active() == SIDEBAR_TAB_INFANTRY);

	state.Set_Count(SIDEBAR_TAB_INFANTRY, 0);
	CHECK(state.Update_Active());
	CHECK(state.Active() == SIDEBAR_TAB_NONE);

	state.Set_Count(SIDEBAR_TAB_STRUCTURE, 1);
	CHECK(state.Update_Active());
	CHECK(state.Active() == SIDEBAR_TAB_STRUCTURE);

	state.Select_Tab(SIDEBAR_TAB_SPECIAL);
	CHECK(state.Active() == SIDEBAR_TAB_STRUCTURE);
	CHECK(!state.Select_Tab(SIDEBAR_TAB_SPECIAL));
	CHECK(state.Active() == SIDEBAR_TAB_STRUCTURE);
}


TEST_CASE("each tab keeps its own scroll position and every position stays clamped")
{
	SidebarTabStateClass state;
	state.Set_Max_Visible(4);
	state.Set_Count(SIDEBAR_TAB_STRUCTURE, 10);
	state.Set_Count(SIDEBAR_TAB_INFANTRY, 4);
	state.Set_Count(SIDEBAR_TAB_UNIT, 7);

	state.Set_Scroll_Position(SIDEBAR_TAB_STRUCTURE, 99);
	state.Set_Scroll_Position(SIDEBAR_TAB_INFANTRY, 2);
	state.Set_Scroll_Position(SIDEBAR_TAB_UNIT, 2);
	CHECK(state.Scroll_Position(SIDEBAR_TAB_STRUCTURE) == 6);
	CHECK(state.Scroll_Position(SIDEBAR_TAB_INFANTRY) == 0);
	CHECK(state.Scroll_Position(SIDEBAR_TAB_UNIT) == 2);

	state.Set_Count(SIDEBAR_TAB_UNIT, 5);
	state.Set_Max_Visible(4);
	CHECK(state.Scroll_Position(SIDEBAR_TAB_UNIT) == 1);

	state.Set_Count(SIDEBAR_TAB_UNIT, 2);
	state.Set_Max_Visible(4);
	CHECK(state.Scroll_Position(SIDEBAR_TAB_UNIT) == 0);

	state.Set_Scroll_Position(SIDEBAR_TAB_SPECIAL, -5);
	CHECK(state.Scroll_Position(SIDEBAR_TAB_SPECIAL) == 0);
	CHECK(state.Scroll_Position(SIDEBAR_TAB_STRUCTURE) == 6);
}


TEST_CASE("a ready mark waits on a non-active tab, never takes focus, and clears when opened")
{
	SidebarTabStateClass state;
	state.Set_Max_Visible(4);
	state.Set_Count(SIDEBAR_TAB_STRUCTURE, 2);
	state.Set_Count(SIDEBAR_TAB_INFANTRY, 2);
	state.Set_Count(SIDEBAR_TAB_SPECIAL, 2);
	state.Update_Active();
	CHECK(state.Active() == SIDEBAR_TAB_STRUCTURE);

	// Ready in the active tab does not mark it.
	state.Notify_Ready(SIDEBAR_TAB_STRUCTURE);
	CHECK(!state.Is_Marked(SIDEBAR_TAB_STRUCTURE));

	// Ready in another tab marks it without changing focus.
	state.Notify_Ready(SIDEBAR_TAB_SPECIAL);
	CHECK(state.Is_Marked(SIDEBAR_TAB_SPECIAL));
	CHECK(state.Active() == SIDEBAR_TAB_STRUCTURE);

	// Opening the tab clears its mark and focuses it.
	CHECK(state.Select_Tab(SIDEBAR_TAB_SPECIAL));
	CHECK(state.Active() == SIDEBAR_TAB_SPECIAL);
	CHECK(!state.Is_Marked(SIDEBAR_TAB_SPECIAL));

	// Stays unmarked until another ready notification arrives.
	CHECK(!state.Is_Marked(SIDEBAR_TAB_SPECIAL));
	state.Notify_Ready(SIDEBAR_TAB_INFANTRY);
	CHECK(state.Is_Marked(SIDEBAR_TAB_INFANTRY));
	CHECK(state.Active() == SIDEBAR_TAB_SPECIAL);

	// If the active tab empties, focus moves to the first nonempty tab and clears its mark.
	state.Set_Count(SIDEBAR_TAB_SPECIAL, 0);
	CHECK(state.Update_Active());
	CHECK(state.Active() == SIDEBAR_TAB_STRUCTURE);
}
