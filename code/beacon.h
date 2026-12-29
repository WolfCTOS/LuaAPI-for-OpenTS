/*******************************************************************************
 *                                O P E N T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include <cstdint>
#include <string>
#include <vector>


class Cell;
class HouseClass;
struct GlobalPacketType;


struct BeaconView
{
	std::uint8_t Owner = 0;
	std::uint32_t MarkerID = 0;
	int CellX = 0;
	int CellY = 0;
	HouseClass * House = nullptr;
	std::string Label;
};


// Mission beacons are optional, client-side markers. They are never part of the simulation,
// checksums, saves or replays.
bool Beacon_Is_Available(void);
bool Beacon_Can_Modify(void);
bool Beacon_House_Can_See(HouseClass const * viewer, HouseClass const * owner);
bool Beacon_House_Is_Active(HouseClass const * house);

void Beacon_Clear(void);
void Beacon_End_Match(void);
void Beacon_Service(void);

void Beacon_Begin_Place(void);
void Beacon_Begin_Edit(void);
void Beacon_Begin_Delete(void);
void Beacon_Cancel_Modes(void);
bool Beacon_Is_Mode_Armed(void);
bool Beacon_Handle_Click(Cell const & cell);

bool Beacon_Is_Editing_Label(void);
void Beacon_Confirm_Label(char const * text);
void Beacon_Cancel_Label(void);

void Beacon_Receive(GlobalPacketType const & packet, HouseClass * sender);
void Beacon_Remove_Owner(HouseClass const * owner);
void Beacon_Remove_Owner(int house_id);

void Beacon_Collect_Visible(std::vector<BeaconView> & out);
void Beacon_Draw_Tactical(void);
