/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "airborneindex.h"
#include "coord.h"

#include <vector>

class FootClass;

extern AirborneIndex<FootClass> AirborneTracker;

bool Is_Grounded_Carryall_With_Cargo(FootClass const * object);
bool Is_Airborne_Object(FootClass const * object);

void Refresh_Airborne_Object(FootClass * object);
void Query_Airborne_Objects(Coord const & coord, int range_cells, std::vector<FootClass *> & results);
void Rebuild_Airborne_Objects(void);
