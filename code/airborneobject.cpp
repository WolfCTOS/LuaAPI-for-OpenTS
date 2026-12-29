/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "airborneobject.h"

#include "aircraft.h"
#include "airctype.h"
#include "classids.h"
#include "foot.h"
#include "loco.h"

AirborneIndex<FootClass> AirborneTracker;

namespace {

// A loaded carryall settles at 100 leptons instead of landing (AircraftClass::Landing_Altitude).
constexpr int CARRYALL_GROUND_HEIGHT = 100;


bool Is_Airborne_Locomotion(ClassID const & classid)
{
	return(classid == ClassID_FlyerLocomotion
		|| classid == ClassID_JumpjetLocomotion
		|| classid == ClassID_LevitateLocomotion);
}

}


/// <summary>
/// Reports whether the object is a carryall sitting on the ground while holding cargo.
/// Such a carryall hovers 100 leptons above the ground and leaves the cell list, so
/// queries that find airborne objects must still return it.
/// </summary>
/// <param name="object">The object to test.</param>
/// <returns>bool; Is it a grounded carryall holding cargo?</returns>
bool Is_Grounded_Carryall_With_Cargo(FootClass const * object)
{
	if (object == NULL || object->RTTI != RTTI_AIRCRAFT) {
		return(false);
	}

	AircraftClass const * aircraft = static_cast<AircraftClass const *>(object);
	if (aircraft->Class == NULL || !aircraft->Class->IsCarryall) {
		return(false);
	}
	if (!aircraft->Cargo.Is_Something_Attached()) {
		return(false);
	}
	return(aircraft->HeightAGL <= CARRYALL_GROUND_HEIGHT);
}


/// <summary>
/// Reports whether the object belongs in the airborne index.
/// An object is airborne when it is active, not in limbo, uses the flyer, jumpjet
/// or levitate locomotor, and is either above the ground or a grounded carryall with
/// cargo. Levitating objects are always hovering. The rocket locomotor does not exist
/// in OpenTS.
/// </summary>
/// <param name="object">The object to test.</param>
/// <returns>bool; Should the object be in the airborne index?</returns>
bool Is_Airborne_Object(FootClass const * object)
{
	if (object == NULL || !object->IsActive || object->IsInLimbo) {
		return(false);
	}

	ClassID const classid = Locomotion_Class_ID(object->Locomotion.get());
	if (!Is_Airborne_Locomotion(classid)) {
		return(false);
	}
	if (Is_Grounded_Carryall_With_Cargo(object)) {
		return(true);
	}
	if (classid == ClassID_LevitateLocomotion) {
		return(true);
	}
	return(object->HeightAGL > 0);
}


/// <summary>
/// Brings one object's airborne index membership and position up to date.
/// The object is removed when it no longer qualifies and otherwise tracked in the
/// cell holding its center coordinate.
/// </summary>
/// <param name="object">The object to refresh.</param>
void Refresh_Airborne_Object(FootClass * object)
{
	if (object == NULL) {
		return;
	}

	if (!Is_Airborne_Object(object)) {
		AirborneTracker.Untrack(object);
		return;
	}

	Cell const cell = object->Get_Cell();
	AirborneTracker.Track(object, cell.X, cell.Y);
}


/// <summary>
/// Fills the result list with every airborne object whose cell lies within range_cells
/// of the coordinate's cell. Results are not filtered by eligibility; callers still
/// test activity, placement, strength and distance.
/// </summary>
/// <param name="coord">The coordinate to search around.</param>
/// <param name="range_cells">The number of cells to search in each direction.</param>
/// <param name="results">The list to fill.</param>
void Query_Airborne_Objects(Coord const & coord, int range_cells, std::vector<FootClass *> & results)
{
	Cell const cell = coord.As_Cell();
	AirborneTracker.Query_Bounds(
		cell.X - range_cells,
		cell.Y - range_cells,
		cell.X + range_cells,
		cell.Y + range_cells,
		results);
}


/// <summary>
/// Rebuilds the airborne index from all objects on the map.
/// Called after loading a saved game, since the index is derived state and is not
/// written to the save file.
/// </summary>
void Rebuild_Airborne_Objects(void)
{
	AirborneTracker.Clear();
	for (int index = 0; index < Feet.Count(); index++) {
		Refresh_Airborne_Object(Feet[index]);
	}
}
