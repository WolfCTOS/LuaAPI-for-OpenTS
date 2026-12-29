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

#include "_rand.h"
#include "random.h"

#include <algorithm>
#include <cmath>

int Clamp_Electric_Bolt_Segment_Count(int value)
{
	return(std::clamp(value, 0, ELECTRIC_BOLT_MAX_SEGMENTS));
}


int Clamp_Electric_Bolt_Lifetime(int value)
{
	return(std::clamp(value, 0, ELECTRIC_BOLT_MAX_LIFETIME));
}


int Clamp_Electric_Bolt_Iterations(int value)
{
	return(std::clamp(value, 1, ELECTRIC_BOLT_MAX_ITERATIONS));
}


float Clamp_Electric_Bolt_Deviation(float value)
{
	if (!std::isfinite(value)) {
		return(ELECTRIC_BOLT_DEFAULT_DEVIATION);
	}
	return(std::clamp(value, 0.0f, ELECTRIC_BOLT_MAX_DEVIATION));
}


bool Is_Electric_Bolt_Expired(int stage, int lifetime)
{
	return(lifetime <= 0 || stage >= lifetime);
}


/// <summary>
/// Builds one jagged strand of an electric bolt as a polyline.
/// Writes at most capacity points and returns the number written, or zero when the buffer is too
/// small. The first point is start and the last is end.
/// </summary>
int Build_Electric_Bolt_Points(Coord const & start, Coord const & end, int segment_count, float deviation, Coord * points, int capacity)
{
	if (points == nullptr || capacity < 2) {
		return(0);
	}

	int segments = std::max(1, Clamp_Electric_Bolt_Segment_Count(segment_count));
	if (segments > capacity - 1) {
		segments = capacity - 1;
	}

	points[0] = start;
	points[segments] = end;

	Coord const span = end - start;
	double const distance = start.Distance_To(end);
	float const clamped_deviation = Clamp_Electric_Bolt_Deviation(deviation);
	int max_deviation = 0;
	if (clamped_deviation > 0.0f && distance > 0.0) {
		double const scaled = clamped_deviation * distance * 23.0 / CELL_LEPTON_W;
		max_deviation = static_cast<int>(std::min(scaled, 1000000.0));
	}

	for (int i = 1; i < segments; i++) {
		Coord point(
			start.X + static_cast<int>((static_cast<long long>(span.X) * i) / segments),
			start.Y + static_cast<int>((static_cast<long long>(span.Y) * i) / segments),
			start.Z + static_cast<int>((static_cast<long long>(span.Z) * i) / segments)
		);
		if (max_deviation > 0) {
			point.X += NonCriticalRandomNumber(-max_deviation, max_deviation);
			point.Y += NonCriticalRandomNumber(-max_deviation, max_deviation);
			point.Z += NonCriticalRandomNumber(-max_deviation, max_deviation);
		}
		points[i] = point;
	}

	return(segments + 1);
}
