/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "coord.h"
#include "rgb.h"
#include "stage.h"

template<class T> class DynamicVectorClass;

inline constexpr int ELECTRIC_BOLT_DEFAULT_SEGMENT_COUNT = 8;
inline constexpr int ELECTRIC_BOLT_DEFAULT_LIFETIME = 17;
inline constexpr int ELECTRIC_BOLT_DEFAULT_ITERATIONS = 1;
inline constexpr int ELECTRIC_BOLT_MAX_SEGMENTS = 32;
inline constexpr int ELECTRIC_BOLT_MAX_LIFETIME = 60;
inline constexpr int ELECTRIC_BOLT_MAX_ITERATIONS = 8;
inline constexpr float ELECTRIC_BOLT_DEFAULT_DEVIATION = 1.0f;
inline constexpr float ELECTRIC_BOLT_MAX_DEVIATION = 8.0f;

/// <summary>
/// Limits an electric bolt's segment count to the supported range.
/// A count of zero draws one straight segment; larger counts add interior jagged vertices.
/// </summary>
int Clamp_Electric_Bolt_Segment_Count(int value);

/// <summary>
/// Limits an electric bolt's lifetime to the supported range.
/// A lifetime of zero draws nothing and expires immediately.
/// </summary>
int Clamp_Electric_Bolt_Lifetime(int value);

/// <summary>
/// Limits an electric bolt's draw iteration count to the supported range.
/// </summary>
int Clamp_Electric_Bolt_Iterations(int value);

/// <summary>
/// Limits an electric bolt's deviation scale to the supported range.
/// Non-finite values fall back to the default.
/// </summary>
float Clamp_Electric_Bolt_Deviation(float value);

/// <summary>
/// Reports whether an electric bolt at the given stage has expired.
/// </summary>
bool Is_Electric_Bolt_Expired(int stage, int lifetime);

/// <summary>
/// Builds one jagged strand of an electric bolt as a polyline.
/// Writes at most capacity points and returns the number written, or zero when the buffer is too
/// small. The first point is start and the last is end.
/// </summary>
int Build_Electric_Bolt_Points(Coord const & start, Coord const & end, int segment_count, float deviation, Coord * points, int capacity);

class ElectricBoltDrawClass : public StageClass
{
	public:
		ElectricBoltDrawClass(Coord start, Coord end, int zadjust,
			RGBClass color1, RGBClass color2, RGBClass color3,
			int segment_count, int lifetime, int iterations, float deviation);
		~ElectricBoltDrawClass(void);

		void Draw_It(void);
		void AI(void);

		static void Update_All(void);
		static void All_Clear(void);
		static void Draw_All(void);

	public:
		Coord Start;
		Coord End;

		/*
		 * This is the depth bias applied to the starting end of the bolt so that a shot leaving a
		 * muzzle above or below the firing object's own render row still sorts correctly against it.
		 */
		int ZAdjust;

		RGBClass Color1;
		RGBClass Color2;
		RGBClass Color3;

		/* Number of segments in each strand. Zero and negative values draw one straight segment. */
		int SegmentCount;

		/* Lifetime in game frames, limited to ELECTRIC_BOLT_MAX_LIFETIME. */
		int Duration;

		/* Number of times the three strands are redrawn over each other. */
		int Iterations;

		/* Scale of the sideways displacement of each strand. Zero draws straight lines. */
		float Deviation;

		/*
		 * This is the master list of every electric bolt that is currently active. A bolt adds
		 * itself here when it is created and removes itself when it is deleted.
		 */
		static DynamicVectorClass<ElectricBoltDrawClass *> ElectricBolts;
};
