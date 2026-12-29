/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/


#pragma once

#include "house.hh"
#include "point.h"
#include "rgb.h"
#include "rtti.hh"
#include "stimer.h"

#include <string>
#include <vector>

class CCINIClass;


/*
 * How one kind of order line is drawn: dashed or solid, single or doubled, and whether a
 * shadow is laid below it.
 */
struct UILineStyleType
{
	bool IsDashed = false;
	bool IsThick = false;
	bool IsDropShadow = false;
	RGBClass Color;
	RGBClass DropShadowColor;
};


/*
 * The presentation settings UI.INI carries. Every value has a default, so the file is
 * optional and may name only what it changes.
 */
class UIControlsClass
{
	public:
		/*
		 * One entry of a [LoadingScreens] section: the house it belongs to, the picture name
		 * without its extension, the reference layout size, and the progress-text positions
		 * for single-player and multiplayer games.
		 */
		struct LoadingScreenType
		{
			HousesType House = HOUSE_NONE;
			std::string Filename;
			Point2D Size = Point2D(0, 0);
			Point2D SingleplayerPos = Point2D(0, 0);
			Point2D MultiplayerPos = Point2D(0, 0);
		};

		using LoadingScreenList = std::vector<LoadingScreenType>;

		bool Read_INI(CCINIClass const & ini);
		bool Read_INI_File(char const * filename, bool reset);

		static void Read_Loading_Screens(CCINIClass const & ini, LoadingScreenList & entries);
		static std::vector<LoadingScreenType const *> Find_Loading_Screens(LoadingScreenList const & entries, HousesType house, Point2D const & screen_size);
		static void Default_Loading_Screen_Positions(Point2D const & layout_size, Point2D & singleplayer, Point2D & multiplayer);
		static std::string Loading_Screen_Filename(std::string const & name);

		UILineStyleType Movement_Line_Style(void) const;
		UILineStyleType Target_Line_Style(void) const;
		UILineStyleType Target_Laser_Style(void) const;
		UILineStyleType Navigation_Queue_Line_Style(void) const;
		Point2D Group_Number_Offset(RTTIType rtti, bool has_pips) const;

		bool IsAlwaysShowActionLines = false;

		bool IsMovementLineDashed = false;
		bool IsMovementLineDropShadow = false;
		bool IsMovementLineThick = false;
		RGBClass MovementLineColor = RGBClass(0, 170, 0);
		RGBClass MovementLineDropShadowColor = RGBClass(0, 0, 0);

		bool IsTargetLineDashed = false;
		bool IsTargetLineDropShadow = false;
		bool IsTargetLineThick = false;
		RGBClass TargetLineColor = RGBClass(173, 0, 0);
		RGBClass TargetLineDropShadowColor = RGBClass(0, 0, 0);

		bool IsTargetLaserDashed = true;
		bool IsTargetLaserDropShadow = false;
		bool IsTargetLaserThick = false;
		RGBClass TargetLaserColor = RGBClass(173, 0, 0);
		RGBClass TargetLaserDropShadowColor = RGBClass(0, 0, 0);
		int TargetLaserTime = TICKS_PER_SECOND;

		bool IsShowNavComQueueLines = true;
		bool IsNavComQueueLineDashed = false;
		bool IsNavComQueueLineDropShadow = false;
		bool IsNavComQueueLineThick = false;
		RGBClass NavComQueueLineColor = RGBClass(74, 77, 255);
		RGBClass NavComQueueLineDropShadowColor = RGBClass(0, 0, 0);

		Point2D UnitGroupNumberOffset = Point2D(-4, -4);
		Point2D InfantryGroupNumberOffset = Point2D(-4, -4);
		Point2D BuildingGroupNumberOffset = Point2D(-4, -4);
		Point2D AircraftGroupNumberOffset = Point2D(-4, -4);
		Point2D UnitWithPipGroupNumberOffset = Point2D(-4, -8);
		Point2D InfantryWithPipGroupNumberOffset = Point2D(-4, -8);
		Point2D BuildingWithPipGroupNumberOffset = Point2D(-4, -8);
		Point2D AircraftWithPipGroupNumberOffset = Point2D(-4, -8);

		Point2D InfantryHealthBarPos = Point2D(-5, -24);
		Point2D UnitHealthBarPos = Point2D(-15, -25);

		LoadingScreenList LoadingScreens;
};
