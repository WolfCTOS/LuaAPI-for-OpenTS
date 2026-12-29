/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "electricbolt.h"

#include "_map.h"
#include "_rect.h"
#include "_surface.h"
#include "_tactica.h"
#include "dsurface.h"
#include "globals.h"
#include "goptions.h"
#include "scenario.h"
#include "tactical.h"
#include "vector.h"

DynamicVectorClass<ElectricBoltDrawClass *> ElectricBoltDrawClass::ElectricBolts;

namespace {

int Point_Depth(int start_depth, int end_depth, int index, int segments)
{
	if (segments <= 0) {
		return(start_depth);
	}
	return(start_depth + static_cast<int>((static_cast<long long>(end_depth - start_depth) * index) / segments));
}

}


ElectricBoltDrawClass::ElectricBoltDrawClass(Coord start, Coord end, int zadjust,
	RGBClass color1, RGBClass color2, RGBClass color3,
	int segment_count, int lifetime, int iterations, float deviation) :
	StageClass(),
	Start(start),
	End(end),
	ZAdjust(zadjust),
	Color1(color1),
	Color2(color2),
	Color3(color3),
	SegmentCount(Clamp_Electric_Bolt_Segment_Count(segment_count)),
	Duration(Clamp_Electric_Bolt_Lifetime(lifetime)),
	Iterations(Clamp_Electric_Bolt_Iterations(iterations)),
	Deviation(Clamp_Electric_Bolt_Deviation(deviation))
{
	Set_Stage(0);
	Set_Rate(1);
	ElectricBolts.Add(this);
}


ElectricBoltDrawClass::~ElectricBoltDrawClass(void)
{
	ElectricBolts.Delete(this);
}


void ElectricBoltDrawClass::All_Clear(void)
{
	while (ElectricBolts.Count()) {
		delete ElectricBolts[0];
	}
}


void ElectricBoltDrawClass::AI(void)
{
	Graphic_Logic();
	if (Is_Electric_Bolt_Expired(Fetch_Stage(), Duration)) {
		delete this;
	}
}


void ElectricBoltDrawClass::Update_All(void)
{
	for (int i = ElectricBolts.Count() - 1; i >= 0; i--) {
		ElectricBolts[i]->AI();
	}
}


void ElectricBoltDrawClass::Draw_All(void)
{
	for (int i = ElectricBolts.Count() - 1; i >= 0; i--) {
		ElectricBolts[i]->Draw_It();
	}
}


/// <summary>
/// Draws the electric bolt onto the logical surface.
/// Each draw iteration plots three jagged strands from start to end, one in each configured color.
/// A bolt that has expired or lies under the fog of war draws nothing.
/// </summary>
void ElectricBoltDrawClass::Draw_It(void)
{
	if (Is_Electric_Bolt_Expired(Fetch_Stage(), Duration)) {
		return;
	}

	if (Scen->Special.IsFogOfWar && Map.Is_Fogged(Start) && Map.Is_Fogged(End)) {
		return;
	}

	int const start_depth = ZAdjust - TacticalMap->Z_Lepton_To_Pixel(Start.Z) - 2;
	int const end_depth = -TacticalMap->Z_Lepton_To_Pixel(End.Z) - 2;

	Coord points[ELECTRIC_BOLT_MAX_SEGMENTS + 1];
	Point2D pixels[ELECTRIC_BOLT_MAX_SEGMENTS + 1];
	int depths[ELECTRIC_BOLT_MAX_SEGMENTS + 1];

	RGBClass colors[3] = { Color1, Color2, Color3 };
	int const draw_order[3] = { 1, 2, 0 };

	for (int iteration = 0; iteration < Iterations; iteration++) {
		for (int color_index : draw_order) {
			RGBClass color = colors[color_index];
			int const count = Build_Electric_Bolt_Points(Start, End, SegmentCount, Deviation, points, ELECTRIC_BOLT_MAX_SEGMENTS + 1);
			if (count < 2) {
				continue;
			}

			int const segments = count - 1;
			for (int i = 0; i < count; i++) {
				TacticalMap->Coord_To_Pixel(points[i], pixels[i]);
				depths[i] = Point_Depth(start_depth, end_depth, i, segments);
			}

			bool const has_red = color.Get_Red() > 0;
			bool const has_green = color.Get_Green() > 0;
			bool const has_blue = color.Get_Blue() > 0;

			for (int i = 0; i < segments; i++) {
				if (Options.DetailLevel != 0) {
					LogicalSurface->Draw_Depth_Antialiased_Line(TacticalRect, pixels[i], pixels[i + 1], color, depths[i], depths[i + 1], false, has_red, has_green, has_blue, 1.0f);
				} else {
					LogicalSurface->Draw_Depth_Shaded_Line(TacticalRect, pixels[i], pixels[i + 1], DSurface::Build_Hicolor_Pixel(color.Get_Red(), color.Get_Green(), color.Get_Blue()), depths[i], depths[i + 1], false);
				}
			}
		}
	}
}
