/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2025 Electronic Arts Inc.
 * Copyright 2026 OpenTS contributors
 *
 * Contains material derived from Electronic Arts source code.
 * Modified by OpenTS contributors, 2026.
 * EA's GPLv3 Section 7 additional terms and supplemental warranty
 * disclaimers apply; see LICENSE.md.
 ******************************************************************************/

/* $Header: /CounterStrike/MOUSE.CPP 1     3/03/97 10:25a Joe_bostic $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : MOUSE.CPP                                                    *
 *                                                                                             *
 *                   Programmer : Joe L. Bostic                                                *
 *                                                                                             *
 *                   Start Date : 12/15/94                                                     *
 *                                                                                             *
 *                  Last Update : September 21, 1995 [JLB]                                     *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 *   MouseClass::AI -- Process player input as it relates to the mouse                         *
 *   MouseClass::Init_Clear -- Sets the mouse system to a known state                          *
 *   MouseClass::MouseClass -- Default constructor for the mouse handler class.                *
 *   MouseClass::Mouse_Small -- Controls the sizing of the mouse.                              *
 *   MouseClass::One_Time -- Performs the one time initialization of the mouse system.         *
 *   MouseClass::Override_Mouse_Shape -- Alters the shape of the mouse.                        *
 *   MouseClass::Revert_Mouse_Shape -- Reverts the mouse shape to the non overridden shape.    *
 *   MouseClass::Set_Default_Mouse -- Sets the mouse to match the shape specified.             *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#include "always.h"

#include "mouse.h"

#include "_mixfile.h"
#include "animtype.h"
#include "builtype.h"
#include "ccfile.h"
#include "ccini.h"
#include "cell.h"
#include "data.h"
#include "dbgprint.h"
#include "isotype.h"
#include "mixfile.h"
#include "overtype.h"
#include "rawfile.h"
#include "saveload.h"
#include "savestream.h"
#include "scenario.h"
#include "shapeset.h"
#include "smudtype.h"
#include "terrtype.h"
#include "xmouse.h"

#include <algorithm>
#include <cctype>
#include <limits>
#include <memory>
#include <string_view>


#define MOUSE_HOTSPOT_MIN 0
#define MOUSE_HOTSPOT_CENTER 12345
#define MOUSE_HOTSPOT_MAX 54321

#define	HSMIN	MOUSE_HOTSPOT_MIN
#define	HSMAX	MOUSE_HOTSPOT_MAX
#define	HSCNR	MOUSE_HOTSPOT_CENTER


/*
**	This points to the loaded mouse shapes.
*/
ShapeSet const * MouseClass::MouseShapes;


namespace {

char const * const MOUSE_TYPES_SECTION = "MouseTypes";

char const * const StockMouseNames[MOUSE_COUNT] = {
	"Normal",
	"ScrollN",
	"ScrollNE",
	"ScrollE",
	"ScrollSE",
	"ScrollS",
	"ScrollSW",
	"ScrollW",
	"ScrollNW",
	"NoScrollN",
	"NoScrollNE",
	"NoScrollE",
	"NoScrollSE",
	"NoScrollS",
	"NoScrollSW",
	"NoScrollW",
	"NoScrollNW",
	"CanSelect",
	"CanMove",
	"NoMove",
	"StayAttack",
	"CanAttack",
	"AreaGuard",
	"Tote",
	"NoTote",
	"Enter",
	"NoEnter",
	"Deploy",
	"NoDeploy",
	"Undeploy",
	"Sell",
	"SellUnit",
	"NoSell",
	"GRepair",
	"Repair",
	"NoRepair",
	"Waypoint",
	"PlaceWaypoint",
	"NoPlaceWaypoint",
	"SelectWaypoint",
	"EnterWaypointMode",
	"FollowWaypoint",
	"ToteWaypoint",
	"RepairWaypoint",
	"AttackWaypoint",
	"EnterWaypoint",
	"LoopWaypointPath",
	"AirStrike",
	"ChemBomb",
	"Demolitions",
	"NuclearBomb",
	"TogglePower",
	"NoTogglePower",
	"Heal",
	"EMPulse",
	"EMPulseRange",
	"ScrollCoast",
	"ScrollCoastN",
	"ScrollCoastNE",
	"ScrollCoastE",
	"ScrollCoastSE",
	"ScrollCoastS",
	"ScrollCoastSW",
	"ScrollCoastW",
	"ScrollCoastNW",
	"PatrolWaypoint"
};

MouseClass::MouseStruct const StockMouseControl[MOUSE_COUNT] = {
	{0,		1,		0,		1,		1,		0,		HSMIN,	HSMIN},	// MOUSE_NORMAL

	{2,		1,		0,		-1,		0,		0,		HSCNR,	HSMIN},	// MOUSE_N
	{3,		1,		0,		-1,		0,		0,		HSMAX,	HSMIN},	// MOUSE_NE
	{4,		1,		0,		-1,		0,		0,		HSMAX,	HSCNR},	// MOUSE_E
	{5,		1,		0,		-1,		0,		0,		HSMAX,	HSMAX},	// MOUSE_SE
	{6,		1,		0,		-1,		0,		0,		HSCNR,	HSMAX},	// MOUSE_S
	{7,		1,		0,		-1,		0,		0,		HSMIN,	HSMAX},	// MOUSE_SW
	{8,		1,		0,		-1,		0,		0,		HSMIN,	HSCNR},	// MOUSE_W
	{9,		1,		0,		-1,		0,		0,		HSMIN,	HSMIN},	// MOUSE_NW

	{10,	1,		0,		-1,		0,		0,		HSCNR,	HSMIN},	// MOUSE_NO_N
	{11,	1,		0,		-1,		0,		0,		HSMAX,	HSMIN},	// MOUSE_NO_NE
	{12,	1,		0,		-1,		0,		0,		HSMAX,	HSCNR},	// MOUSE_NO_E
	{13,	1,		0,		-1,		0,		0,		HSMAX,	HSMAX},	// MOUSE_NO_SE
	{14,	1,		0,		-1,		0,		0,		HSCNR,	HSMAX},	// MOUSE_NO_S
	{15,	1,		0,		-1,		0,		0,		HSMIN,	HSMAX},	// MOUSE_NO_SW
	{16,	1,		0,		-1,		0,		0,		HSMIN,	HSCNR},	// MOUSE_NO_W
	{17,	1,		0,		-1,		0,		0,		HSMIN,	HSMIN},	// MOUSE_NO_NW

	{18,	13,		4,		-1,		0,		0,		HSCNR,	HSCNR},	// MOUSE_CAN_SELECT
	{31,	10,		4,		42,		10,		4,		HSCNR,	HSCNR},	// MOUSE_CAN_MOVE
	{41,	1,		0,		52,		1,		0,		HSCNR,	HSCNR},	// MOUSE_NO_MOVE
	{53,	5,		4,		63,		5,		4,		HSCNR,	HSCNR},	// MOUSE_STAY_ATTACK
	{58,	5,		4,		63,		5,		4,		HSCNR,	HSCNR},	// MOUSE_CAN_ATTACK
	{68,	5,		4,		73,		5,		4,		HSCNR,	HSCNR},	// MOUSE_AREA_GUARD
	{78,	10,		4,		-1,		0,		0,		HSCNR,	HSCNR},	/// MOUSE_TOTE
	{88,	1,		0,		-1,		0,		0,		HSCNR,	HSCNR},	/// MOUSE_NO_TOTE
	{89,	10,		4,		100,	10,		4,		HSCNR,	HSCNR},	// MOUSE_ENTER
	{99,	1,		0,		63,		1,		0,		HSCNR,	HSCNR},	// MOUSE_NO_ENTER
	{110,	9,		4,		-1,		0,		0,		HSCNR,	HSCNR},	// MOUSE_DEPLOY
	{119,	1,		0,		-1,		0,		0,		HSCNR,	HSCNR},	// MOUSE_NO_DEPLOY
	{120,	9,		4,		-1,		0,		0,		HSCNR,	HSCNR},	/// MOUSE_UNDEPLOY
	{129,	10,		4,		-1,		0,		0,		HSCNR,	HSCNR},	// MOUSE_SELL_BACK
	{139,	10,		4,		-1,		0,		0,		HSCNR,	HSCNR},	// MOUSE_SELL_UNIT
	{149,	1,		0,		-1,		0,		0,		HSCNR,	HSCNR},	// MOUSE_NO_SELL_BACK
	{150,	20,		4,		-1,		0,		0,		HSCNR,	HSCNR},	// MOUSE_GREPAIR
	{170,	20,		4,		-1,		0,		0,		HSCNR,	HSCNR},	// MOUSE_REPAIR
	{190,	1,		0,		-1,		0,		0,		HSCNR,	HSCNR},	// MOUSE_NO_REPAIR

	{191,	10,		4,		-1,		0,		0,		HSCNR,	HSCNR},	/// MOUSE_WAYPOINT
	{201,	10,		4,		-1,		0,		0,		HSCNR,	HSCNR},	/// MOUSE_PLACE_WAYPOINT
	{211,	1,		0,		-1,		0,		0,		HSCNR,	HSCNR},	/// MOUSE_NO_PLACE_WAYPOINT
	{212,	7,		4,		-1,		0,		0,		HSCNR,	HSCNR},	/// MOUSE_SELECT_WAYPOINT
	{219,	10,		4,		-1,		0,		0,		HSCNR,	HSCNR},	/// MOUSE_ENTER_WAYPOINT_MODE
	{229,	10,		4,		-1,		0,		0,		HSCNR,	HSCNR},	/// MOUSE_FOLLOW_WAYPOINT
	{239,	10,		4,		-1,		0,		0,		HSCNR,	HSCNR},	/// MOUSE_WAYPOINT_TOTE
	{249,	10,		4,		-1,		0,		0,		HSCNR,	HSCNR},	/// MOUSE_WAYPOINT_REPAIR
	{259,	10,		4,		-1,		0,		0,		HSCNR,	HSCNR},	/// MOUSE_ATTACK_WAYPOINT
	{269,	10,		4,		-1,		0,		0,		HSCNR,	HSCNR},	/// MOUSE_ENTER_WAYPOINT
	{356,	1,		0,		-1,		0,		0,		HSCNR,	HSCNR},	/// MOUSE_LOOP_WAYPOINT_PATH

	{279,	20,		4,		-1,		0,		0,		HSCNR,	HSCNR},	// MOUSE_AIR_STRIKE
	{299,	10,		4,		-1,		0,		0,		HSCNR,	HSCNR},	/// MOUSE_CHEMBOMB
	{309,	10,		4,		-1,		0,		0,		HSCNR,	HSCNR},	// MOUSE_DEMOLITIONS
	{319,	10,		4,		-1,		0,		0,		HSCNR,	HSCNR},	// MOUSE_NUCLEAR_BOMB

	{329,	16,		2,		-1,		0,		0,		HSCNR,	HSCNR},	/// MOUSE_TOGGLE_POWER
	{345,	1,		0,		-1,		0,		0,		HSCNR,	HSCNR},	/// MOUSE_NO_TOGGLE_POWER

	{346,	10,		4,		42,		10,		4,		HSCNR,	HSCNR},	// MOUSE_HEAL

	{357,	20,		3,		-1,		0,		0,		HSCNR,	HSCNR},	/// MOUSE_EM_PULSE
	{377,	1,		0,		-1,		0,		0,		HSCNR,	HSCNR},	/// MOUSE_EM_PULSE_RANGE

	{378,	1,		0,		-1,		0,		0,		HSCNR,	HSCNR},	/// MOUSE_SCROLL_COASTING
	{379,	1,		0,		-1,		0,		0,		HSCNR,	HSCNR},	/// MOUSE_SCROLL_COASTING_N
	{380,	1,		0,		-1,		0,		0,		HSCNR,	HSCNR},	/// MOUSE_SCROLL_COASTING_NE
	{381,	1,		0,		-1,		0,		0,		HSCNR,	HSCNR},	/// MOUSE_SCROLL_COASTING_E
	{382,	1,		0,		-1,		0,		0,		HSCNR,	HSCNR},	/// MOUSE_SCROLL_COASTING_SE
	{383,	1,		0,		-1,		0,		0,		HSCNR,	HSCNR},	/// MOUSE_SCROLL_COASTING_S
	{384,	1,		0,		-1,		0,		0,		HSCNR,	HSCNR},	/// MOUSE_SCROLL_COASTING_SW
	{385,	1,		0,		-1,		0,		0,		HSCNR,	HSCNR},	/// MOUSE_SCROLL_COASTING_W
	{386,	1,		0,		-1,		0,		0,		HSCNR,	HSCNR},	/// MOUSE_SCROLL_COASTING_NW

	{387,	10,		4,		-1,		0,		0,		HSCNR,	HSCNR},	/// MOUSE_PATROL_WAYPOINT
};

static_assert(sizeof(StockMouseNames)/sizeof(StockMouseNames[0]) == MOUSE_COUNT, "StockMouseNames must name every MouseType");


std::string_view Trim_Field(std::string_view text)
{
	while (!text.empty() && std::isspace((unsigned char)text.front())) {
		text.remove_prefix(1);
	}
	while (!text.empty() && std::isspace((unsigned char)text.back())) {
		text.remove_suffix(1);
	}
	return(text);
}


bool Equals_Ignore_Case(std::string_view lhs, std::string_view rhs)
{
	if (lhs.size() != rhs.size()) {
		return(false);
	}
	for (size_t index = 0; index < lhs.size(); index++) {
		if (std::tolower((unsigned char)lhs[index]) != std::tolower((unsigned char)rhs[index])) {
			return(false);
		}
	}
	return(true);
}


bool Parse_Int_Field(std::string_view text, int & value)
{
	text = Trim_Field(text);
	if (text.empty()) {
		return(false);
	}

	size_t index = 0;
	bool negative = false;
	if (text[index] == '-' || text[index] == '+') {
		negative = text[index] == '-';
		index++;
	}
	if (index == text.size()) {
		return(false);
	}

	long long result = 0;
	for (; index < text.size(); index++) {
		if (!std::isdigit((unsigned char)text[index])) {
			return(false);
		}
		result = result * 10 + (text[index] - '0');
		if (result > (long long)std::numeric_limits<int>::max() + 1) {
			return(false);
		}
	}

	if (negative) {
		result = -result;
	}
	if (result < std::numeric_limits<int>::min() || result > std::numeric_limits<int>::max()) {
		return(false);
	}

	value = (int)result;
	return(true);
}


bool Parse_Hotspot_Field(std::string_view text, bool horizontal, int & value)
{
	text = Trim_Field(text);
	if (horizontal) {
		if (Equals_Ignore_Case(text, "left")) {
			value = MOUSE_HOTSPOT_MIN;
			return(true);
		}
		if (Equals_Ignore_Case(text, "center")) {
			value = MOUSE_HOTSPOT_CENTER;
			return(true);
		}
		if (Equals_Ignore_Case(text, "right")) {
			value = MOUSE_HOTSPOT_MAX;
			return(true);
		}
	} else {
		if (Equals_Ignore_Case(text, "top")) {
			value = MOUSE_HOTSPOT_MIN;
			return(true);
		}
		if (Equals_Ignore_Case(text, "middle")) {
			value = MOUSE_HOTSPOT_CENTER;
			return(true);
		}
		if (Equals_Ignore_Case(text, "bottom")) {
			value = MOUSE_HOTSPOT_MAX;
			return(true);
		}
	}
	return(Parse_Int_Field(text, value));
}


bool Split_Fields(std::string const & text, std::string_view fields[8])
{
	std::string_view rest(text);
	for (int index = 0; index < 8; index++) {
		size_t comma = rest.find(',');
		if (index < 7) {
			if (comma == std::string_view::npos) {
				return(false);
			}
			fields[index] = Trim_Field(rest.substr(0, comma));
			rest.remove_prefix(comma + 1);
		} else {
			if (comma != std::string_view::npos) {
				return(false);
			}
			fields[index] = Trim_Field(rest);
		}
	}
	return(true);
}


bool Parse_Mouse_Entry(std::string const & text, MouseClass::MouseStruct & control)
{
	std::string_view fields[8];
	if (!Split_Fields(text, fields)) {
		return(false);
	}

	MouseClass::MouseStruct parsed = {};
	if (!Parse_Int_Field(fields[0], parsed.StartFrame)
		|| !Parse_Int_Field(fields[1], parsed.FrameCount)
		|| !Parse_Int_Field(fields[2], parsed.FrameRate)
		|| !Parse_Int_Field(fields[3], parsed.SmallFrame)
		|| !Parse_Int_Field(fields[4], parsed.SmallFrameCount)
		|| !Parse_Int_Field(fields[5], parsed.SmallFrameRate)
		|| !Parse_Hotspot_Field(fields[6], true, parsed.X)
		|| !Parse_Hotspot_Field(fields[7], false, parsed.Y)) {
		return(false);
	}

	control = parsed;
	return(true);
}


bool Validate_Mouse_Entry(MouseClass::MouseStruct & control, int image_count, char const * name)
{
	if (control.StartFrame < 0 || control.FrameCount <= 0) {
		DebugString("MOUSE.INI: [%s] %s has an invalid normal frame range; ignored.\n", MOUSE_TYPES_SECTION, name);
		return(false);
	}

	if (image_count > 0) {
		if (control.StartFrame >= image_count) {
			DebugString("MOUSE.INI: [%s] %s starts at frame %d, past the %d frames of MOUSE.SHP; ignored.\n",
				MOUSE_TYPES_SECTION, name, control.StartFrame, image_count);
			return(false);
		}
		if (control.FrameCount > image_count - control.StartFrame) {
			DebugString("MOUSE.INI: [%s] %s normal frame range is clipped to the %d frames of MOUSE.SHP.\n",
				MOUSE_TYPES_SECTION, name, image_count);
			control.FrameCount = image_count - control.StartFrame;
		}
	}

	if (control.FrameRate < 0) {
		control.FrameRate = 0;
	}

	if (control.SmallFrame < 0 || control.SmallFrameCount <= 0) {
		control.SmallFrame = -1;
		control.SmallFrameCount = 0;
		control.SmallFrameRate = 0;
	} else {
		if (image_count > 0) {
			if (control.SmallFrame >= image_count) {
				DebugString("MOUSE.INI: [%s] %s small frame starts at frame %d, past the %d frames of MOUSE.SHP; no small variant.\n",
					MOUSE_TYPES_SECTION, name, control.SmallFrame, image_count);
				control.SmallFrame = -1;
				control.SmallFrameCount = 0;
				control.SmallFrameRate = 0;
			} else if (control.SmallFrameCount > image_count - control.SmallFrame) {
				DebugString("MOUSE.INI: [%s] %s small frame range is clipped to the %d frames of MOUSE.SHP.\n",
					MOUSE_TYPES_SECTION, name, image_count);
				control.SmallFrameCount = image_count - control.SmallFrame;
			}
		}
		if (control.SmallFrameRate < 0) {
			control.SmallFrameRate = 0;
		}
	}

	return(true);
}

} // namespace


/*
**	The stock cursors are copied into the table when the game starts and whenever
**	Reset_Mouse_Control is called. Cursors named only in MOUSE.INI are appended.
*/
std::vector<MouseClass::MouseStruct> MouseClass::MouseControl(StockMouseControl, StockMouseControl + MOUSE_COUNT);
std::vector<std::string> MouseClass::MouseNames(StockMouseNames, StockMouseNames + MOUSE_COUNT);


MouseClass::MouseStruct const * MouseClass::Get_Control(MouseType mouse)
{
	int index = (int)mouse;
	if (index < 0 || index >= (int)MouseControl.size()) {
		index = MOUSE_NORMAL;
	}
	return(&MouseControl[index]);
}


bool MouseClass::Has_Small_Cursor(MouseStruct const & control)
{
	return(control.SmallFrame >= 0 && control.SmallFrameCount > 0);
}


int MouseClass::Active_Frame_Count(MouseStruct const & control, bool wsmall)
{
	int count = (wsmall && Has_Small_Cursor(control)) ? control.SmallFrameCount : control.FrameCount;
	return(count > 0 ? count : 1);
}


int MouseClass::Active_Frame_Rate(MouseStruct const & control, bool wsmall)
{
	int rate = (wsmall && Has_Small_Cursor(control)) ? control.SmallFrameRate : control.FrameRate;
	return(rate > 0 ? rate : 0);
}


/// <summary>
/// Returns the table index of the named cursor, matching the stock cursor names and
/// any name added from MOUSE.INI without regard to case.
/// </summary>
/// <returns>The cursor index, or -1 when no cursor has that name.</returns>
int MouseClass::Find_Mouse(char const * name)
{
	if (name == NULL) {
		return(-1);
	}
	for (size_t index = 0; index < MouseNames.size(); index++) {
		if (Equals_Ignore_Case(name, MouseNames[index])) {
			return((int)index);
		}
	}
	return(-1);
}


/// <summary>
/// Restores the stock cursor table and removes every cursor added from MOUSE.INI.
/// </summary>
void MouseClass::Reset_Mouse_Control(void)
{
	MouseControl.assign(StockMouseControl, StockMouseControl + MOUSE_COUNT);
	MouseNames.assign(StockMouseNames, StockMouseNames + MOUSE_COUNT);
}


/// <summary>
/// Applies the [MouseTypes] entries of MOUSE.INI to the current cursor table.
/// A stock cursor keeps its stock definition when its entry is invalid. A new name with
/// an invalid entry is not added. Frame ranges are checked against MOUSE.SHP when it is
/// loaded, and a range that runs past the last frame is shortened to fit.
/// </summary>
void MouseClass::Read_Mouse_INI(CCINIClass const & ini)
{
	int const image_count = (MouseShapes != NULL) ? MouseShapes->Get_Count() : 0;
	int const count = ini.Entry_Count(MOUSE_TYPES_SECTION);

	for (int index = 0; index < count; index++) {
		char const * name = ini.Get_Entry(MOUSE_TYPES_SECTION, index);
		if (name == NULL) {
			continue;
		}

		std::string const text = ini.Get_String(MOUSE_TYPES_SECTION, name, "");
		MouseStruct control = {};
		if (!Parse_Mouse_Entry(text, control)) {
			DebugString("MOUSE.INI: [%s] %s has an invalid value; ignored.\n", MOUSE_TYPES_SECTION, name);
			continue;
		}

		if (!Validate_Mouse_Entry(control, image_count, name)) {
			continue;
		}

		int existing = Find_Mouse(name);
		if (existing >= 0) {
			MouseControl[existing] = control;
		} else {
			MouseNames.push_back(name);
			MouseControl.push_back(control);
		}
	}
}


/// <summary>
/// Shows the named cursor, returning false when MOUSE.INI and the stock names have no
/// cursor with that name.
/// </summary>
bool MouseClass::Override_Mouse_Shape(char const * name, bool wsmall)
{
	int const index = Find_Mouse(name);
	if (index < 0) {
		return(false);
	}
	return(Override_Mouse_Shape((MouseType)index, wsmall));
}


/// <summary>
/// Makes the named cursor the default, doing nothing when no cursor has that name.
/// </summary>
void MouseClass::Set_Default_Mouse(char const * name, bool wsmall)
{
	int const index = Find_Mouse(name);
	if (index >= 0) {
		Set_Default_Mouse((MouseType)index, wsmall);
	}
}

/*
**	This is the timer that controls the mouse animation. It is always at a fixed
**	rate so it uses the constant system timer.
*/
CDTimerClass<SystemTimerClass> MouseClass::Timer = 0;


/***********************************************************************************************
 * MouseClass::MouseClass -- Default constructor for the mouse handler class.                  *
 *                                                                                             *
 *    This is the default constructor for the mouse handling class. It merely sets up the      *
 *    mouse system to its default state.                                                       *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/24/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
MouseClass::MouseClass(void) :
	IsSmall(false),
	CurrentMouseShape(MOUSE_NORMAL),
	NormalMouseShape(MOUSE_NORMAL),
	Frame(0)
{
}


/***********************************************************************************************
 * MouseClass::Set_Default_Mouse -- Sets the mouse to match the shape specified.               *
 *                                                                                             *
 *    This routine is used to inform the display system as to which mouse shape is desired.    *
 *                                                                                             *
 * INPUT:   mouse -- The mouse shape number to set the mouse to.                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/19/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
void MouseClass::Set_Default_Mouse(MouseType mouse, bool size)
{
	assert((unsigned)mouse < MouseControl.size());

	NormalMouseShape = mouse;
	Override_Mouse_Shape(mouse, size);
}


/***********************************************************************************************
 * MouseClass::Revert_Mouse_Shape -- Reverts the mouse shape to the non overridden shape.      *
 *                                                                                             *
 *    Use this routine to cancel the effects of Override_Mouse_Shape(). It will revert the     *
 *    mouse back to the original shape.                                                        *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   03/27/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void MouseClass::Revert_Mouse_Shape(void)
{
	Override_Mouse_Shape(NormalMouseShape, false);
}


/***********************************************************************************************
 * MouseClass::Mouse_Small -- Controls the sizing of the mouse.                                *
 *                                                                                             *
 *    This routine is called to change the mouse sizing override. If the mouse can change      *
 *    size to that specified, then the mouse imagery will be changed. If a change of imagery   *
 *    cannot occur (due to lack of appropriate artwork), then no action will be performed.     *
 *                                                                                             *
 * INPUT:   small -- Should the mouse be made small? If not, then it will be made large.       *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   09/21/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
void MouseClass::Mouse_Small(bool wsmall)
{
	MouseStruct const * control = Get_Control(CurrentMouseShape);

	if (wsmall && !Has_Small_Cursor(*control)) {
		wsmall = false;
	}

	if (IsSmall == wsmall) {
		return;
	}

	IsSmall	= wsmall;
	Timer = Active_Frame_Rate(*control, wsmall);

	int frame = Get_Mouse_Current_Frame(CurrentMouseShape, wsmall);
	Point2D hotspot = Get_Mouse_Hotspot(CurrentMouseShape);

	MouseCursor->Set_Cursor(hotspot, MouseShapes, frame);
}


/// <summary>
/// Fetches the shape frame to display for the mouse specified.
/// This routine takes the current animation stage into account, and will use the small
/// version of the cursor when small cursors are asked for and the shape has one.
/// </summary>
/// <param name="wsmall">Should the small version of the cursor be used?</param>
/// <returns>Returns with the shape frame number to display.</returns>
int MouseClass::Get_Mouse_Current_Frame(MouseType mouse, bool wsmall) const
{
	MouseStruct const * control = Get_Control(mouse);
	bool const use_small = wsmall && Has_Small_Cursor(*control);
	int const start = use_small ? control->SmallFrame : control->StartFrame;
	int const count = Active_Frame_Count(*control, use_small);
	int offset = Frame % count;
	if (offset < 0) {
		offset += count;
	}

	int frame = start + offset;
	if (MouseShapes != NULL) {
		int const total = MouseShapes->Get_Count();
		if (total <= 0) {
			return(0);
		}
		frame = std::clamp(frame, 0, total - 1);
	}

	return(frame);
}


/// <summary>
/// Fetches the hotspot of the mouse shape specified.
/// This routine translates the symbolic hotspot values held in the mouse control table
/// into a real pixel offset within the cursor shape. It is used whenever the cursor
/// image changes, so that the mouse driver knows which pixel does the pointing.
/// </summary>
/// <returns>Returns with the hotspot offset from the upper left corner of the shape.</returns>
Point2D MouseClass::Get_Mouse_Hotspot(MouseType mouse) const
{
	Point2D hotspot(0,0);

	if (MouseShapes == NULL) {
		return(hotspot);
	}

	MouseStruct const * control = Get_Control(mouse);

	hotspot.X = control->X;
	if (control->X == MOUSE_HOTSPOT_CENTER) {
		hotspot.X = MouseShapes->Get_Width() / 2;
	} else if (control->X == MOUSE_HOTSPOT_MAX) {
		hotspot.X = MouseShapes->Get_Width();
	}

	hotspot.Y = control->Y;
	if (control->Y == MOUSE_HOTSPOT_CENTER) {
		hotspot.Y = MouseShapes->Get_Height() / 2;
	} else if (control->Y == MOUSE_HOTSPOT_MAX) {
		hotspot.Y = MouseShapes->Get_Height();
	}

	return(hotspot);
}


/***********************************************************************************************
 * MouseClass::Override_Mouse_Shape -- Alters the shape of the mouse.                          *
 *                                                                                             *
 *    This routine is used to alter the shape of the mouse as needed.                          *
 *    Typical mouse shape change occurs when scrolling the map or                              *
 *    selecting targets.                                                                       *
 *                                                                                             *
 * INPUT:   mouse -- The mouse shape number to use.                                            *
 *                                                                                             *
 * OUTPUT:  bool; Was the mouse shape changed?                                                 *
 *                                                                                             *
 * WARNINGS:   This is not intended to be used as a means to hide the                          *
 *             mouse. Nor will it work correctly if the mouse shape                            *
 *             file hasn't been loaded.                                                        *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   03/10/1994 JLB : Created.                                                                 *
 *   06/03/1994 JLB : Made into member function.                                               *
 *   12/24/1994 JLB : Added small control parameter.                                           *
 *=============================================================================================*/
bool MouseClass::Override_Mouse_Shape(MouseType mouse, bool wsmall)
{
	assert((unsigned)mouse < MouseControl.size());

	MouseStruct const * control = Get_Control(mouse);
	static bool startup = false;

	/*
	**	Only certain mouse shapes have a small counterpart. If the requested mouse
	**	shape is not one of these, then force the small size override flag to false.
	*/
	if (!Has_Small_Cursor(*control)) {
		wsmall = false;
	}

	/*
	**	If the mouse shape is going to change, then inform the mouse driver of the
	**	change.
	*/
	if (!startup || (MouseShapes && ((mouse != CurrentMouseShape) || (wsmall != IsSmall)))) {
		startup = true;

		Timer = Active_Frame_Rate(*control, wsmall);
		Frame = 0;

		MouseCursor->Set_Cursor(Get_Mouse_Hotspot(mouse), MouseShapes, Get_Mouse_Current_Frame(mouse, wsmall));
		CurrentMouseShape = mouse;
		IsSmall = wsmall;
		return(true);
	}
	return(false);
}


/***********************************************************************************************
 * MouseClass::AI -- Process player input as it relates to the mouse                           *
 *                                                                                             *
 *    This routine will is to be called once per game tick and is passed the player keyboard   *
 *    or mouse input code. It processes this code and updates the mouse shape as appropriate.  *
 *                                                                                             *
 * INPUT:   input -- The player input code as returned from Keyboard->Get().                   *
 *                                                                                             *
 *          x,y   -- The mouse coordinate values to use.                                       *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/24/1994 JLB : Created.                                                                 *
 *   12/31/1994 JLB : Uses mouse coordinate parameters.                                        *
 *   03/27/1995 JLB : New animation control.                                                   *
 *   05/28/1995 JLB : Moderates animation so is more steady regardless of speed.               *
 *   06/30/1995 JLB : Uses constant timer system.                                              *
 *=============================================================================================*/
void MouseClass::AI(KeyNumType &input, Point2D const & xy)
{
	MouseStruct const * control = Get_Control(CurrentMouseShape);
	int const rate = Active_Frame_Rate(*control, IsSmall);

	if (rate && Timer == 0) {

		Frame++;
		Frame %= Active_Frame_Count(*control, IsSmall);
		Timer = rate;

		MouseCursor->Set_Cursor(Get_Mouse_Hotspot(CurrentMouseShape), MouseShapes, Get_Mouse_Current_Frame(CurrentMouseShape, IsSmall));
	}

	BASECLASS::AI(input, xy);
}


/***********************************************************************************************
 * MouseClass::One_Time -- Performs the one time initialization of the mouse system.           *
 *                                                                                             *
 *    Use this routine to load the mouse data file and perform any other necessary one time    *
 *    preparations for the game.                                                               *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   Only call this routine ONCE.                                                    *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/24/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
void MouseClass::One_Time(void)
{
	BASECLASS::One_Time();

	/*
	**	Override the mouse shape file with the one in the current directory, but only if there
	**	is an override file available.
	*/
	#ifdef _DEBUG
		RawFileClass file("MOUSE.SHP");
		if (file.Is_Available()) {
			MouseShapes = (ShapeSet const *)Load_Alloc_Data(file);
		} else {
			MouseShapes = (ShapeSet const *)MFCD::Retrieve("MOUSE.SHP");
		}
	#else
		MouseShapes = (ShapeSet const *)MFCD::Retrieve("MOUSE.SHP");
	#endif

	Reset_Mouse_Control();

	CCFileClass mouse_ini("MOUSE.INI");
	if (mouse_ini.Is_Available()) {
		CCINIClass ini;
		if (ini.Load(mouse_ini, false)) {
			Read_Mouse_INI(ini);
		} else {
			DebugString("MOUSE.INI could not be read; using the stock cursors.\n");
		}
	}
}


/***********************************************************************************************
 * MouseClass::Init_Clear -- Sets the mouse system to a known state                            *
 *                                                                                             *
 *    This routine will reset the mouse handling system. Typically, this routine is called     *
 *    when preparing for the beginning of a new scenario.                                      *
 *                                                                                             *
 * INPUT:   theater  -- The theater that the scenario will take place.                         *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/24/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
void MouseClass::Init_Clear(void)
{
	BASECLASS::Init_Clear();
	IsSmall = false;
	NormalMouseShape = MOUSE_NORMAL;
}


/// <summary>
/// Loads the map layer from a save game stream.
/// This routine tears down the cell array and the zone tables, reads the members of the
/// whole display chain back, then reallocates the map and reads the cells and zone data
/// back into it. Object pointers within the restored state are remapped by the swizzle
/// manager, and the theater specific type data is reinitialized to match the scenario.
/// </summary>
/// <returns>bool; Was the record read whole?</returns>
bool MouseClass::Load(SaveStreamClass & stream)
{
	int i;

	bool result = BASECLASS::Load(stream);
	if (result) {
		int theater;
		stream.Serialize(theater);
		if (stream.Was_Error()) {
			return(false);
		}

		LastTheater = THEATER_NONE;

		/*
		**	Free the cell array, because we're about to overwrite its pointers
		*/
		Free_Cells();

		delete [] CellSubzones;
		CellSubzones = NULL;
		delete [] CellZones;
		CellZones = NULL;
		ZoneAdjacency.clear();

		for (i = 0; i < SUBZONE_COUNT; i++) {
			SubzoneTracking[i].Clear();
			SubzoneTrackingEntryCount[i] = 0;
		}

		for (i = 0; i < MZONE_COUNT; i++) {
			delete [] Zones[i];
			Zones[i] = NULL;
		}

		for (i = 0; i < SUBZONE_COUNT; i++) {
			SubzoneConnectionStaging[i].clear();
		}

		Array.Clear();

		stream.Set_Context("MouseClass");
		Serialize(stream);
		if (stream.Was_Error()) {
			return(false);
		}

		/*
		**	Reallocate the cell array
		*/
		Alloc_Cells();

		/*
		**	Init all cells to empty
		*/
		Init_Cells();

		Set_Map_Dimensions(PlayRect, 1, 0, false);

		CellSubzones = new CellSubzoneStruct[CellZoneCount];
		CellZones = new CellZoneStruct[CellZoneCount];

		for (i = 0; i < SUBZONE_COUNT; i++) {
			int v = (1 << (i + 1));
			SubzoneTracking[i].Clear();
			SubzoneTrackingEntryCount[i] = 0;
			SubzoneTracking[i].Set_Growth_Step((4 * PlayRect.Width * PlayRect.Height) / (v * v));
		}

		/*
		 * These blocks are read raw, so a file whose records are a different size would drag
		 * the rest of the stream out of step.
		 */
		stream.Serialize_Bytes(CellZones, (int)(sizeof(*CellZones) * CellZoneCount));
		if (stream.Was_Error()) {
			return(false);
		}

		for (i = 0; i < MZONE_COUNT; i++) {
			Zones[i] = new int[ZoneCount];
			stream.Serialize_Bytes(Zones[i], (int)(sizeof(*Zones[i]) * ZoneCount));
			if (stream.Was_Error()) {
				return(false);
			}
		}

		stream.Serialize(ZoneConnections);
		if (stream.Was_Error()) {
			return(false);
		}

		for (i = 0; i < Array.Length(); i++) {
			delete Array[i];
			Array[i] = NULL;
		}
		int count;
		stream.Serialize(count);
		if (stream.Was_Error()) {
			return(false);
		}
		for (i = 0; i < count; i++) {
			std::unique_ptr<CellClass> cell = Load_Object_As<CellClass>(stream);
			if (cell == nullptr) {
				return(false);
			}
			// The cell put itself into the map's array as it finished loading, and the map
			// is what deletes it from here on.
			cell.release();
		}

		TerrainTypeClass::Init(Scen->Theater);
		IsometricTileTypeClass::Read_Control_File(Scen->Theater, true);
		IsometricTileTypeClass::Load_Tiles(false, false);
		OverlayTypeClass::Init(Scen->Theater);
		BuildingTypeClass::Init(Scen->Theater);
		AnimTypeClass::Init(Scen->Theater);
		SmudgeTypeClass::Init(Scen->Theater);
		DraggedWaypoint = NULL;
		LastTheater = Scen->Theater;

		result = true;
	}
	return(result);
}


/// <summary>
/// Saves the map layer to a save game stream.
/// This routine writes the theater, the members of the whole display chain, the zone tables
/// and zone connections, and then every valid cell, in the order that Load expects to find
/// them. Each cell writes its own contents as a record of its own.
/// </summary>
/// <returns>bool; Was the record written whole?</returns>
bool MouseClass::Save(SaveStreamClass & stream)
{
	int i;
	int count;

	bool result = BASECLASS::Save(stream);
	if (result) {
		int theater = Scen->Theater;
		stream.Serialize(theater);
		if (stream.Was_Error()) {
			return(false);
		}

		Serialize(stream);
		if (stream.Was_Error()) {
			return(false);
		}

		stream.Serialize_Bytes(CellZones, (int)(sizeof(*CellZones) * CellZoneCount));
		if (stream.Was_Error()) {
			return(false);
		}

		for (i = 0; i < MZONE_COUNT; i++) {
			stream.Serialize_Bytes(Zones[i], (int)(sizeof(*Zones[i]) * ZoneCount));
			if (stream.Was_Error()) {
				return(false);
			}
		}

		stream.Serialize(ZoneConnections);
		if (stream.Was_Error()) {
			return(false);
		}

		count = 0;
		Reset_Iterator();
		CellClass *cptr = Iterate();
		while (cptr != NULL) {
			Cell cell = cptr->CellID;
			if (Is_Valid(cell)) {
				count++;
			}
			cptr = Iterate();
		}
		stream.Serialize(count);
		if (stream.Was_Error()) {
			return(false);
		}
		Reset_Iterator();
		cptr = Iterate();
		while (cptr != NULL) {
			Cell cell = cptr->CellID;
			if (Is_Valid(cell)) {
				Save_Object(stream, cptr);
				count--;
			}
			cptr = Iterate();
		}
		// The count was written before the cells, so a second pass that disagrees with it
		// has already written a map no load can read back.
		if (count != 0) {
			stream.Fail();
			return(false);
		}

		result = true;
	}
	return(result);
}


/// <summary>
/// Lists the members the mouse handler holds.
/// </summary>
/// <param name="stream">The stream carrying the members.</param>
void MouseClass::Serialize(SaveStreamClass & stream)
{
	BASECLASS::Serialize(stream);
	// MouseShapes -- the cursor artwork and the table that drives it, both established by
	// One_Time.
	// MouseControl
	// IsSmall -- the cursor the player is looking at, which the input pass chooses again from
	// whatever lies beneath it.
	// CurrentMouseShape
	// NormalMouseShape
	// Timer
	// Frame
}


/// <summary>
/// Fetches the first shape frame used by a mouse cursor.
/// This routine is used to locate a mouse shape's animation within the combined mouse
/// shape file.
/// </summary>
/// <returns>Returns with the starting frame number of the mouse shape specified.</returns>
int MouseClass::Get_Mouse_Start_Frame(MouseType mouse) const
{
	return(Get_Control(mouse)->StartFrame);
}


/// <summary>
/// Fetches the number of animation frames for a mouse shape.
/// </summary>
/// <returns>Returns with the frame count of the mouse shape specified.</returns>
int MouseClass::Get_Mouse_Frame_Count(MouseType mouse) const
{
	return(Get_Control(mouse)->FrameCount);
}
