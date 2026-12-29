/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "uicontrol.h"

#include "ccfile.h"
#include "ccini.h"
#include "dbgprint.h"

#include <cctype>
#include <climits>
#include <cstdlib>
#include <utility>


namespace {

char const * const INGAME = "Ingame";
char const * const PIPS = "Pips";
char const * const LOADING_SCREENS = "LoadingScreens";


struct LoadingScreenLayout
{
	Point2D Size;
	Point2D SingleplayerPos;
	Point2D MultiplayerPos;
};


/*
 * The built-in layout positions, matching the original GDI loading screens. Nod's built-in
 * artwork shifts them down by seven pixels, which the fallback in scenario.cpp still does.
 */
LoadingScreenLayout const LOADING_SCREEN_LAYOUTS[] = {
	{Point2D(640, 400), Point2D(436, 161), Point2D(566, 158)},
	{Point2D(640, 480), Point2D(436, 192), Point2D(566, 183)},
	{Point2D(800, 600), Point2D(546, 239), Point2D(711, 233)},
};


LoadingScreenLayout const & Layout_For_Size(Point2D const & size)
{
	for (LoadingScreenLayout const & layout : LOADING_SCREEN_LAYOUTS) {
		if (layout.Size == size) {
			return(layout);
		}
	}
	return(LOADING_SCREEN_LAYOUTS[0]);
}


bool Trim_Token(std::string & token)
{
	size_t start = 0;
	while (start < token.size() && std::isspace(static_cast<unsigned char>(token[start]))) {
		start++;
	}
	size_t end = token.size();
	while (end > start && std::isspace(static_cast<unsigned char>(token[end - 1]))) {
		end--;
	}
	token = token.substr(start, end - start);
	return(!token.empty());
}


bool Parse_Int(std::string const & token, int & value)
{
	char const * text = token.c_str();
	char * end = nullptr;
	long parsed = std::strtol(text, &end, 10);
	if (end == text || *end != '\0' || parsed < INT_MIN || parsed > INT_MAX) {
		return(false);
	}
	value = static_cast<int>(parsed);
	return(true);
}


void Split_Loading_Screen_Entry(std::string const & value, std::vector<std::string> & tokens)
{
	tokens.clear();
	size_t start = 0;
	for (;;) {
		size_t comma = value.find(',', start);
		if (comma == std::string::npos) {
			tokens.push_back(value.substr(start));
			break;
		}
		tokens.push_back(value.substr(start, comma - start));
		start = comma + 1;
	}
	for (std::string & token : tokens) {
		Trim_Token(token);
	}
}


bool Parse_Loading_Screen(std::string const & value, UIControlsClass::LoadingScreenType & screen)
{
	std::vector<std::string> tokens;
	Split_Loading_Screen_Entry(value, tokens);
	if (tokens.size() < 4) {
		return(false);
	}

	int house = -1;
	if (!Parse_Int(tokens[0], house) || house < HOUSE_FIRST) {
		return(false);
	}

	if (tokens[1].empty()) {
		return(false);
	}

	int width = 0;
	int height = 0;
	if (!Parse_Int(tokens[2], width) || width <= 0) {
		return(false);
	}
	if (!Parse_Int(tokens[3], height) || height <= 0) {
		return(false);
	}

	screen.House = static_cast<HousesType>(house);
	screen.Filename = tokens[1];
	screen.Size = Point2D(width, height);

	Point2D default_sp;
	Point2D default_mp;
	UIControlsClass::Default_Loading_Screen_Positions(screen.Size, default_sp, default_mp);

	int sp_x = 0;
	int sp_y = 0;
	int mp_x = 0;
	int mp_y = 0;
	bool has_sp = tokens.size() > 5
		&& Parse_Int(tokens[4], sp_x) && Parse_Int(tokens[5], sp_y)
		&& sp_x > 0 && sp_y > 0;
	bool has_mp = tokens.size() > 7
		&& Parse_Int(tokens[6], mp_x) && Parse_Int(tokens[7], mp_y)
		&& mp_x > 0 && mp_y > 0;

	screen.SingleplayerPos = has_sp ? Point2D(sp_x, sp_y) : default_sp;
	screen.MultiplayerPos = has_mp ? Point2D(mp_x, mp_y) : default_mp;
	return(true);
}

}


/// <summary>
/// Reads every value the file names and keeps the current value of any it leaves out.
/// </summary>
bool UIControlsClass::Read_INI(CCINIClass const & ini)
{
	IsAlwaysShowActionLines = ini.Get_Bool(INGAME, "AlwaysShowActionLines", IsAlwaysShowActionLines);

	IsMovementLineDashed = ini.Get_Bool(INGAME, "MovementLineDashed", IsMovementLineDashed);
	IsMovementLineDropShadow = ini.Get_Bool(INGAME, "MovementLineDropShadow", IsMovementLineDropShadow);
	IsMovementLineThick = ini.Get_Bool(INGAME, "MovementLineThick", IsMovementLineThick);
	MovementLineColor = ini.Get_RGBClass(INGAME, "MovementLineColor", MovementLineColor);
	MovementLineDropShadowColor = ini.Get_RGBClass(INGAME, "MovementLineDropShadowColor", MovementLineDropShadowColor);

	IsTargetLineDashed = ini.Get_Bool(INGAME, "TargetLineDashed", IsTargetLineDashed);
	IsTargetLineDropShadow = ini.Get_Bool(INGAME, "TargetLineDropShadow", IsTargetLineDropShadow);
	IsTargetLineThick = ini.Get_Bool(INGAME, "TargetLineThick", IsTargetLineThick);
	TargetLineColor = ini.Get_RGBClass(INGAME, "TargetLineColor", TargetLineColor);
	TargetLineDropShadowColor = ini.Get_RGBClass(INGAME, "TargetLineDropShadowColor", TargetLineDropShadowColor);

	IsTargetLaserDashed = ini.Get_Bool(INGAME, "TargetLaserDashed", IsTargetLaserDashed);
	IsTargetLaserDropShadow = ini.Get_Bool(INGAME, "TargetLaserDropShadow", IsTargetLaserDropShadow);
	IsTargetLaserThick = ini.Get_Bool(INGAME, "TargetLaserThick", IsTargetLaserThick);
	TargetLaserColor = ini.Get_RGBClass(INGAME, "TargetLaserColor", TargetLaserColor);
	TargetLaserDropShadowColor = ini.Get_RGBClass(INGAME, "TargetLaserDropShadowColor", TargetLaserDropShadowColor);
	TargetLaserTime = ini.Get_Int(INGAME, "TargetLaserTime", TargetLaserTime);

	IsShowNavComQueueLines = ini.Get_Bool(INGAME, "ShowNavComQueueLines", IsShowNavComQueueLines);
	IsNavComQueueLineDashed = ini.Get_Bool(INGAME, "NavComQueueLineDashed", IsNavComQueueLineDashed);
	IsNavComQueueLineDropShadow = ini.Get_Bool(INGAME, "NavComQueueLineDropShadow", IsNavComQueueLineDropShadow);
	IsNavComQueueLineThick = ini.Get_Bool(INGAME, "NavComQueueLineThick", IsNavComQueueLineThick);
	NavComQueueLineColor = ini.Get_RGBClass(INGAME, "NavComQueueLineColor", NavComQueueLineColor);
	NavComQueueLineDropShadowColor = ini.Get_RGBClass(INGAME, "NavComQueueLineDropShadowColor", NavComQueueLineDropShadowColor);

	InfantryHealthBarPos = ini.Get_Point(INGAME, "InfantryHealthBarPos", InfantryHealthBarPos);
	UnitHealthBarPos = ini.Get_Point(INGAME, "UnitHealthBarPos", UnitHealthBarPos);

	UnitGroupNumberOffset = ini.Get_Point(PIPS, "UnitGroupNumberOffset", UnitGroupNumberOffset);
	InfantryGroupNumberOffset = ini.Get_Point(PIPS, "InfantryGroupNumberOffset", InfantryGroupNumberOffset);
	BuildingGroupNumberOffset = ini.Get_Point(PIPS, "BuildingGroupNumberOffset", BuildingGroupNumberOffset);
	AircraftGroupNumberOffset = ini.Get_Point(PIPS, "AircraftGroupNumberOffset", AircraftGroupNumberOffset);
	UnitWithPipGroupNumberOffset = ini.Get_Point(PIPS, "UnitWithPipGroupNumberOffset", UnitWithPipGroupNumberOffset);
	InfantryWithPipGroupNumberOffset = ini.Get_Point(PIPS, "InfantryWithPipGroupNumberOffset", InfantryWithPipGroupNumberOffset);
	BuildingWithPipGroupNumberOffset = ini.Get_Point(PIPS, "BuildingWithPipGroupNumberOffset", BuildingWithPipGroupNumberOffset);
	AircraftWithPipGroupNumberOffset = ini.Get_Point(PIPS, "AircraftWithPipGroupNumberOffset", AircraftWithPipGroupNumberOffset);

	Read_Loading_Screens(ini, LoadingScreens);

	return(true);
}


/// <summary>
/// Replaces the list with the valid entries of the ini's [LoadingScreens] section, in file
/// order. An entry is valid when it has a house index, a picture name, and positive layout
/// dimensions; optional position pairs that are missing or not both positive fall back to the
/// built-in positions of the layout.
/// </summary>
void UIControlsClass::Read_Loading_Screens(CCINIClass const & ini, LoadingScreenList & entries)
{
	entries.clear();

	int count = ini.Entry_Count(LOADING_SCREENS);
	for (int index = 0; index < count; index++) {
		char const * key = ini.Get_Entry(LOADING_SCREENS, index);
		if (key == NULL) {
			continue;
		}

		std::string value = ini.Get_String(LOADING_SCREENS, key);
		LoadingScreenType screen;
		if (Parse_Loading_Screen(value, screen)) {
			entries.push_back(std::move(screen));
		} else {
			DebugString("Invalid [%s] entry: %s\n", LOADING_SCREENS, value.c_str());
		}
	}
}


/// <summary>
/// Returns every entry of the house whose layout fits the screen and has the largest area.
/// More than one entry can tie, so the caller chooses among them.
/// </summary>
std::vector<UIControlsClass::LoadingScreenType const *> UIControlsClass::Find_Loading_Screens(LoadingScreenList const & entries, HousesType house, Point2D const & screen_size)
{
	std::vector<LoadingScreenType const *> matches;
	long long largest_area = 0;

	for (LoadingScreenType const & entry : entries) {
		if (entry.House != house) {
			continue;
		}
		if (screen_size.X < entry.Size.X || screen_size.Y < entry.Size.Y) {
			continue;
		}

		long long area = static_cast<long long>(entry.Size.X) * static_cast<long long>(entry.Size.Y);
		if (area > largest_area) {
			matches.clear();
			matches.push_back(&entry);
			largest_area = area;
		} else if (area == largest_area) {
			matches.push_back(&entry);
		}
	}

	return(matches);
}


/// <summary>
/// Fills in the built-in progress-text positions for a layout size. A size other than
/// 640x400, 640x480 or 800x600 uses the 640x400 positions.
/// </summary>
void UIControlsClass::Default_Loading_Screen_Positions(Point2D const & layout_size, Point2D & singleplayer, Point2D & multiplayer)
{
	LoadingScreenLayout const & layout = Layout_For_Size(layout_size);
	singleplayer = layout.SingleplayerPos;
	multiplayer = layout.MultiplayerPos;
}


/// <summary>
/// Returns the file name of a configured loading-screen picture. The game appends .PCX unless
/// the name already ends with it, in any letter case.
/// </summary>
std::string UIControlsClass::Loading_Screen_Filename(std::string const & name)
{
	if (name.size() >= 4 && stricmp(name.c_str() + name.size() - 4, ".PCX") == 0) {
		return(name);
	}
	return(name + ".PCX");
}


/// <summary>
/// Reads the named file through the game's file layer. A missing or unreadable file leaves
/// the current values alone, which after a reset are the defaults.
/// </summary>
/// <param name="reset">Return every value to its default before reading.</param>
/// <returns>bool; Was the file read?</returns>
bool UIControlsClass::Read_INI_File(char const * filename, bool reset)
{
	if (reset) {
		*this = UIControlsClass();
	}

	CCFileClass file(filename);
	if (!file.Is_Available()) {
		return(false);
	}

	CCINIClass ini;
	if (!ini.Load(file, false)) {
		return(false);
	}
	return(Read_INI(ini));
}


UILineStyleType UIControlsClass::Movement_Line_Style(void) const
{
	return(UILineStyleType{IsMovementLineDashed, IsMovementLineThick, IsMovementLineDropShadow, MovementLineColor, MovementLineDropShadowColor});
}


UILineStyleType UIControlsClass::Target_Line_Style(void) const
{
	return(UILineStyleType{IsTargetLineDashed, IsTargetLineThick, IsTargetLineDropShadow, TargetLineColor, TargetLineDropShadowColor});
}


UILineStyleType UIControlsClass::Target_Laser_Style(void) const
{
	return(UILineStyleType{IsTargetLaserDashed, IsTargetLaserThick, IsTargetLaserDropShadow, TargetLaserColor, TargetLaserDropShadowColor});
}


UILineStyleType UIControlsClass::Navigation_Queue_Line_Style(void) const
{
	return(UILineStyleType{IsNavComQueueLineDashed, IsNavComQueueLineThick, IsNavComQueueLineDropShadow, NavComQueueLineColor, NavComQueueLineDropShadowColor});
}


/// <summary>
/// Returns where an object's control group number is printed, relative to the corner its
/// pips start from. Any kind other than infantry, a structure or an aircraft uses the
/// vehicle offsets.
/// </summary>
/// <param name="has_pips">Does the object's type draw pips?</param>
Point2D UIControlsClass::Group_Number_Offset(RTTIType rtti, bool has_pips) const
{
	switch (rtti) {
		case RTTI_INFANTRY:
			return(has_pips ? InfantryWithPipGroupNumberOffset : InfantryGroupNumberOffset);

		case RTTI_BUILDING:
			return(has_pips ? BuildingWithPipGroupNumberOffset : BuildingGroupNumberOffset);

		case RTTI_AIRCRAFT:
			return(has_pips ? AircraftWithPipGroupNumberOffset : AircraftGroupNumberOffset);

		default:
			return(has_pips ? UnitWithPipGroupNumberOffset : UnitGroupNumberOffset);
	}
}
