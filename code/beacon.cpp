/*******************************************************************************
 *                                O P E N T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "beacon.h"

#include "_map.h"
#include "_rect.h"
#include "_rules.h"
#include "_surface.h"
#include "_tactica.h"
#include "cell.h"
#include "coord.h"
#include "data.h"
#include "dbgprint.h"
#include "dialog.h"
#include "dsurface.h"
#include "globals.h"
#include "goptions.h"
#include "house.h"
#include "ipxmgr.h"
#include "language/language.h"
#include "mpload.h"
#include "msglist.h"
#include "netbeacon.h"
#include "netglobal.h"
#include "options.h"
#include "radar.h"
#include "rules.h"
#include "scenario.h"
#include "scheme.h"
#include "session.h"
#include "stimer.h"
#include "sun.h"
#include "tactical.h"
#include "utf8.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <span>
#include <string>
#include <vector>


namespace
{
	NetBeacon::State BeaconState;

	enum class ArmMode
	{
		NONE,
		PLACE,
		EDIT,
		REMOVE,
	};

	enum class EditKind
	{
		NONE,
		PLACE,
		UPDATE,
	};

	ArmMode Armed = ArmMode::NONE;
	EditKind Editing = EditKind::NONE;
	int PendingCellX = 0;
	int PendingCellY = 0;
	std::uint32_t PendingMarkerID = 0;
	std::int64_t LastStatusTime = 0;
	bool DisplayDirty = false;
	std::array<bool, NetBeacon::MAX_OWNERS> HiddenOwners = {};


	NetBeacon::Limits Limits_From_Options(void)
	{
		NetBeacon::Limits limits;
		limits.OwnerLimit = Options.BeaconOwnerLimit;
		limits.MatchLimit = Options.BeaconMatchLimit;
		limits.LabelMaxBytes = Options.BeaconLabelMaxBytes;
		limits.ChangesPerSecond = Options.BeaconChangesPerSecond;
		limits.Burst = Options.BeaconBurst;
		return(NetBeacon::Sanitize_Limits(limits));
	}


	std::int64_t Beacon_Time(void)
	{
		return(Monotonic_Milliseconds());
	}


	HouseClass * House_For_Owner(std::uint8_t owner)
	{
		if (static_cast<int>(owner) < Houses.Count()) {
			HouseClass * house = Houses[owner];
			if (house != NULL && house->HeapID == owner) {
				return(house);
			}
		}
		for (int index = 0; index < Houses.Count(); index++) {
			if (Houses[index] != NULL && Houses[index]->HeapID == owner) {
				return(Houses[index]);
			}
		}
		return(NULL);
	}


	NetBeacon::ViewerKind Viewer_Kind(HouseClass const * viewer)
	{
		if (viewer->IsObserver || viewer->Sees_Whole_Map()) {
			return(NetBeacon::ViewerKind::OBSERVER);
		}
		if (viewer->IsDefeated) {
			return(NetBeacon::ViewerKind::COACH);
		}
		return(NetBeacon::ViewerKind::PLAYER);
	}


	bool Mutual_Ally(HouseClass const * viewer, HouseClass const * owner)
	{
		return(viewer != NULL && owner != NULL && viewer != owner
			&& viewer->Is_Ally(owner) && owner->Is_Ally(viewer));
	}


	bool Ensure_Mission(void)
	{
		if (!Beacon_Is_Available()) {
			return(false);
		}

		BeaconState.Set_Limits(Limits_From_Options());
		BeaconState.Set_Map_Bounds(MAP_CELL_W, MAP_CELL_H);
		std::uint8_t const owner = static_cast<std::uint8_t>(PlayerPtr->HeapID);
		if (!BeaconState.Is_Active() || BeaconState.Local_Owner() != owner) {
			if (BeaconState.Is_Active()) {
				BeaconState.Advance_Mission();
			}
			BeaconState.Start_Mission(owner);
			LastStatusTime = Beacon_Time();
		}
		return(true);
	}


	void Refresh_Display(void)
	{
		if (PlayerPtr != NULL && ScenarioActive) {
			Map.Flag_To_Redraw(GS_REDRAW_ALL);
			Map.Redraw_Radar(false);
		}
	}


	void Show_Refusal(void)
	{
		if (PlayerPtr != NULL) {
			Session.Messages.Add_Message(NULL, 0, Fetch_String(TXT_BEACON_REFUSED), PlayerPtr->Scheme,
				TextPrintType(TPF_6PT_GRAD | TPF_USE_GRAD_PAL | TPF_FULLSHADOW),
				int(Rule->MessageDelay * TICKS_PER_MINUTE));
			Map.Flag_To_Redraw();
		}
	}


	bool Encode_Packet(NetBeacon::Operation const & op, GlobalPacketType & packet)
	{
		NetGlobal::Initialize_Packet(packet, NET_BEACON);
		std::size_t const length = NetBeacon::Encode(op, std::span<std::byte>(packet.Beacon.Data, sizeof(packet.Beacon.Data)));
		if (length == 0 || length > NetBeacon::MAX_WIRE_SIZE) {
			return(false);
		}
		packet.Beacon.Length = static_cast<unsigned short>(length);
		return(true);
	}


	void Send_Operation_To(NetBeacon::Operation const & op, HouseClass * recipient)
	{
		if (!Session.Is_Network_Game() || recipient == NULL || recipient == PlayerPtr) {
			return;
		}
		IPXAddressClass * address = Ipx.Connection_Address(recipient->HeapID);
		if (address == NULL) {
			return;
		}

		GlobalPacketType packet;
		if (!Encode_Packet(op, packet)) {
			return;
		}
		Ipx.Send_Global_Message(&packet, sizeof(packet), 1, address);
		Ipx.Service();
	}


	void Send_Operation(NetBeacon::Operation const & op)
	{
		if (!Session.Is_Network_Game() || PlayerPtr == NULL) {
			return;
		}
		for (int index = 0; index < Ipx.Num_Connections(); index++) {
			int const id = Ipx.Connection_ID(index);
			if (id < 0 || id >= Houses.Count()) {
				continue;
			}
			HouseClass * house = Houses[id];
			if (house != NULL && house != PlayerPtr && Beacon_House_Can_See(house, PlayerPtr)) {
				Send_Operation_To(op, house);
			}
		}
	}


	void Send_Snapshot_To(HouseClass * recipient)
	{
		if (recipient == NULL || recipient == PlayerPtr) {
			return;
		}
		if (!Beacon_House_Can_See(recipient, PlayerPtr)) {
			return;
		}
		std::vector<NetBeacon::Operation> const chunks = BeaconState.Make_Snapshot();
		for (NetBeacon::Operation const & chunk : chunks) {
			Send_Operation_To(chunk, recipient);
		}
	}


	std::string Clamp_Label(char const * text)
	{
		if (text == NULL) {
			return(std::string());
		}
		std::string label(text);
		int const max_bytes = BeaconState.Get_Limits().LabelMaxBytes;
		if (label.size() > static_cast<std::size_t>(max_bytes)) {
			label.resize(UTF8::Boundary_Before(text, static_cast<std::size_t>(max_bytes)));
		}
		while (!label.empty() && label.back() == ' ') {
			label.pop_back();
		}
		return(label);
	}


	bool Open_Label_Editor(EditKind kind, std::uint32_t marker_id, int cell_x, int cell_y, std::string const & initial)
	{
		if (PlayerPtr == NULL || Session.Messages.Is_Edit()) {
			return(false);
		}

		char prefix[80];
		std::snprintf(prefix, sizeof(prefix), "%s", Fetch_String(TXT_BEACON_PROMPT));
		if (Session.Messages.Add_Edit(PlayerPtr->Scheme,
				TextPrintType(TPF_6PT_GRAD | TPF_USE_GRAD_PAL | TPF_FULLSHADOW),
				prefix, 0, -1) == NULL) {
			return(false);
		}
		if (!initial.empty()) {
			Session.Messages.Set_Edit_Text(initial.c_str());
		}

		Editing = kind;
		PendingMarkerID = marker_id;
		PendingCellX = cell_x;
		PendingCellY = cell_y;
		Map.Flag_To_Redraw();
		return(true);
	}
}


/// <summary>Reports whether beacons are switched on for the running game type.</summary>
bool Beacon_Is_Available(void)
{
	if (PlayerPtr == NULL || !ScenarioActive || !GameActive) {
		return(false);
	}
	switch (Session.Type) {
		case GAME_IPX:
		case GAME_INTERNET:
			return(Options.Beacons);

		case GAME_SKIRMISH:
			return(Options.SkirmishBeacons);

		default:
			return(false);
	}
}


/// <summary>Reports whether the local house is a live player that may change its own markers.</summary>
bool Beacon_Can_Modify(void)
{
	if (!Beacon_Is_Available()) {
		return(false);
	}
	return(NetBeacon::Can_Modify_Marker(Viewer_Kind(PlayerPtr),
		static_cast<std::uint8_t>(PlayerPtr->HeapID), static_cast<std::uint8_t>(PlayerPtr->HeapID),
		Beacon_House_Is_Active(PlayerPtr)));
}


/// <summary>Reports whether a house is an active marker owner, not an observer, defeated or departed.</summary>
bool Beacon_House_Is_Active(HouseClass const * house)
{
	if (house == NULL || house->IsObserver || house->IsDefeated || house->LostConnection) {
		return(false);
	}
	if (Session.Is_Player_Removed(house)) {
		return(false);
	}
	if (Session.Is_Network_Game() && house != PlayerPtr) {
		if (Ipx.Connection_Address(house->HeapID) == NULL) {
			return(false);
		}
	}
	return(true);
}


/// <summary>Applies the audience rule for a viewer and an owner. Used before sending and before display.</summary>
bool Beacon_House_Can_See(HouseClass const * viewer, HouseClass const * owner)
{
	if (viewer == NULL || owner == NULL) {
		return(false);
	}
	return(NetBeacon::Can_See_Marker(Viewer_Kind(viewer),
		static_cast<std::uint8_t>(viewer->HeapID), static_cast<std::uint8_t>(owner->HeapID),
		Beacon_House_Is_Active(owner), Mutual_Ally(viewer, owner)));
}


/// <summary>Discards every marker and advances the mission generation.</summary>
void Beacon_Clear(void)
{
	Beacon_Cancel_Modes();
	BeaconState.Advance_Mission();
	HiddenOwners.fill(false);
	LastStatusTime = 0;
	DisplayDirty = true;
}


/// <summary>Discards every marker and the match's owner history when the match ends.</summary>
void Beacon_End_Match(void)
{
	Beacon_Cancel_Modes();
	BeaconState.Reset_All();
	HiddenOwners.fill(false);
	LastStatusTime = 0;
	DisplayDirty = false;
	Refresh_Display();
}


/// <summary>Prunes invisible or inactive owners and services status and repair traffic.</summary>
void Beacon_Service(void)
{
	if (!Ensure_Mission()) {
		return;
	}

	if (DisplayDirty) {
		DisplayDirty = false;
		Refresh_Display();
	}

	std::int64_t const now = Beacon_Time();
	bool changed = false;
	for (std::size_t owner_id = 0; owner_id < NetBeacon::MAX_OWNERS; owner_id++) {
		std::uint8_t const owner = static_cast<std::uint8_t>(owner_id);
		if (owner == static_cast<std::uint8_t>(PlayerPtr->HeapID)) {
			continue;
		}
		if (BeaconState.Owner_Count(owner) == 0 && !BeaconState.Needs_Repair(owner) && !HiddenOwners[owner_id]) {
			continue;
		}
		HouseClass * owner_house = House_For_Owner(owner);
		if (owner_house == NULL || !Beacon_House_Can_See(PlayerPtr, owner_house)) {
			BeaconState.Remove_Owner(owner);
			HiddenOwners[owner_id] = true;
			changed = true;
		} else if (HiddenOwners[owner_id]) {
			HiddenOwners[owner_id] = false;
			BeaconState.Mark_Needs_Repair(owner);
		}
	}
	if (changed) {
		Refresh_Display();
	}

	if (!Session.Is_Network_Game()) {
		return;
	}

	if (BeaconState.Local_Revision() > 0 && now - LastStatusTime >= NetBeacon::STATUS_INTERVAL_MS) {
		LastStatusTime = now;
		NetBeacon::Operation const status = BeaconState.Make_Status();
		Send_Operation(status);
	}

	for (std::size_t owner_id = 0; owner_id < NetBeacon::MAX_OWNERS; owner_id++) {
		std::uint8_t const owner = static_cast<std::uint8_t>(owner_id);
		if (!BeaconState.Needs_Repair(owner)) {
			continue;
		}
		HouseClass * owner_house = House_For_Owner(owner);
		if (owner_house == NULL || !Beacon_House_Can_See(PlayerPtr, owner_house)) {
			continue;
		}
		NetBeacon::Operation request;
		if (BeaconState.Build_Repair_Request(now, owner, request)) {
			Send_Operation_To(request, owner_house);
		}
	}
}


void Beacon_Begin_Place(void)
{
	if (!Beacon_Can_Modify() || Session.Messages.Is_Edit()) {
		return;
	}
	if (Armed == ArmMode::PLACE) {
		Armed = ArmMode::NONE;
		return;
	}
	Armed = ArmMode::PLACE;
}


void Beacon_Begin_Edit(void)
{
	if (!Beacon_Can_Modify() || Session.Messages.Is_Edit()) {
		return;
	}
	if (Armed == ArmMode::EDIT) {
		Armed = ArmMode::NONE;
		return;
	}
	Armed = ArmMode::EDIT;
}


void Beacon_Begin_Delete(void)
{
	if (!Beacon_Can_Modify() || Session.Messages.Is_Edit()) {
		return;
	}
	if (Armed == ArmMode::REMOVE) {
		Armed = ArmMode::NONE;
		return;
	}
	Armed = ArmMode::REMOVE;
}


void Beacon_Cancel_Modes(void)
{
	Armed = ArmMode::NONE;
	if (Editing != EditKind::NONE) {
		if (Session.Messages.Is_Edit()) {
			Session.Messages.Remove_Edit();
		}
		Editing = EditKind::NONE;
	}
}


bool Beacon_Is_Mode_Armed(void)
{
	return(Armed != ArmMode::NONE);
}


/// <summary>Handles a tactical-map left click while a beacon command is armed.</summary>
bool Beacon_Handle_Click(Cell const & cell)
{
	if (Armed == ArmMode::NONE) {
		return(false);
	}
	ArmMode const mode = Armed;
	Armed = ArmMode::NONE;

	if (!Beacon_Can_Modify() || !Ensure_Mission()) {
		return(true);
	}
	if (!Map.Is_Valid(cell) || !Map.In_Radar(cell)) {
		return(true);
	}

	if (mode == ArmMode::PLACE) {
		Open_Label_Editor(EditKind::PLACE, 0, cell.X, cell.Y, std::string());
		return(true);
	}

	std::vector<NetBeacon::Marker> const markers = BeaconState.Markers_At(static_cast<std::uint8_t>(PlayerPtr->HeapID), cell.X, cell.Y);
	if (markers.empty()) {
		return(true);
	}
	NetBeacon::Marker const & marker = markers.front();
	if (mode == ArmMode::EDIT) {
		Open_Label_Editor(EditKind::UPDATE, marker.MarkerID, marker.CellX, marker.CellY, marker.Label);
	} else if (mode == ArmMode::REMOVE) {
		NetBeacon::Operation op;
		if (BeaconState.Delete(Beacon_Time(), marker.MarkerID, op)) {
			Send_Operation(op);
			Refresh_Display();
		}
	}
	return(true);
}


bool Beacon_Is_Editing_Label(void)
{
	if (Editing != EditKind::NONE && !Session.Messages.Is_Edit()) {
		Editing = EditKind::NONE;
	}
	return(Editing != EditKind::NONE && Session.Messages.Is_Edit());
}


/// <summary>Applies a typed label to the pending beacon placement or edit.</summary>
void Beacon_Confirm_Label(char const * text)
{
	if (Editing == EditKind::NONE) {
		return;
	}
	EditKind const kind = Editing;
	Editing = EditKind::NONE;

	if (!Beacon_Can_Modify() || !Ensure_Mission()) {
		return;
	}

	std::string const label = Clamp_Label(text);
	NetBeacon::Operation op;
	bool placed = false;
	if (kind == EditKind::PLACE) {
		placed = BeaconState.Place(Beacon_Time(), PendingCellX, PendingCellY, label, op);
	} else {
		placed = BeaconState.Update(Beacon_Time(), PendingMarkerID, label, op);
	}

	if (placed) {
		Send_Operation(op);
		Refresh_Display();
	} else {
		Show_Refusal();
	}
}


void Beacon_Cancel_Label(void)
{
	if (Editing != EditKind::NONE) {
		if (Session.Messages.Is_Edit()) {
			Session.Messages.Remove_Edit();
		}
		Editing = EditKind::NONE;
		Map.Flag_To_Redraw();
	}
}


/// <summary>Validates and applies one beacon global packet. The sender is identified by the caller.</summary>
void Beacon_Receive(GlobalPacketType const & packet, HouseClass * sender)
{
	if (packet.Command != NET_BEACON) {
		return;
	}
	if (!Ensure_Mission() || sender == NULL || PlayerPtr == NULL) {
		return;
	}
	if (packet.Beacon.Length == 0 || packet.Beacon.Length > NetBeacon::MAX_WIRE_SIZE) {
		return;
	}

	NetBeacon::Operation op;
	if (NetBeacon::Decode(std::span<std::byte const>(packet.Beacon.Data, packet.Beacon.Length), BeaconState.Get_Limits(), op) != NetBeacon::DecodeError::NONE) {
		return;
	}
	if (op.Owner != static_cast<std::uint8_t>(sender->HeapID)) {
		return;
	}

	if (op.Kind == NetBeacon::OpKind::REQUEST) {
		if (sender == PlayerPtr || !Beacon_House_Can_See(sender, PlayerPtr)) {
			return;
		}
		if (!BeaconState.Accept_Request(op, static_cast<std::uint8_t>(sender->HeapID))) {
			return;
		}
		Send_Snapshot_To(sender);
		return;
	}

	if (!Beacon_House_Can_See(PlayerPtr, sender)) {
		return;
	}

	NetBeacon::Result const result = BeaconState.Apply(op, static_cast<std::uint8_t>(sender->HeapID));
	if (result == NetBeacon::Result::APPLIED) {
		if (op.Kind != NetBeacon::OpKind::STATUS) {
			Refresh_Display();
		}
	}
}


void Beacon_Remove_Owner(HouseClass const * owner)
{
	if (owner == NULL) {
		return;
	}
	if (owner == PlayerPtr) {
		Beacon_Cancel_Modes();
	}
	BeaconState.Remove_Owner(static_cast<std::uint8_t>(owner->HeapID));
	Refresh_Display();
}


void Beacon_Remove_Owner(int house_id)
{
	if (house_id < 0) {
		return;
	}
	Beacon_Remove_Owner(House_For_Owner(static_cast<std::uint8_t>(house_id)));
}


/// <summary>Collects the markers this house may see, filtered again by the current audience and map shroud.</summary>
void Beacon_Collect_Visible(std::vector<BeaconView> & out)
{
	out.clear();
	if (PlayerPtr == NULL || !Beacon_Is_Available()) {
		return;
	}
	if (!BeaconState.Is_Active() || BeaconState.Local_Owner() != static_cast<std::uint8_t>(PlayerPtr->HeapID)) {
		return;
	}

	for (NetBeacon::Marker const & marker : BeaconState.Markers()) {
		HouseClass * owner = House_For_Owner(marker.Owner);
		if (owner == NULL || !Beacon_House_Can_See(PlayerPtr, owner)) {
			continue;
		}
		Cell cell(marker.CellX, marker.CellY);
		if (!Map.Is_Valid(cell) || !Map.In_Radar(cell)) {
			continue;
		}
		// An unexplored cell must not reveal terrain or objects through a marker or label.
		if (!Map[cell].IsMapped[PlayerPtr]) {
			continue;
		}

		BeaconView view;
		view.Owner = marker.Owner;
		view.MarkerID = marker.MarkerID;
		view.CellX = marker.CellX;
		view.CellY = marker.CellY;
		view.House = owner;
		view.Label = marker.Label;
		out.push_back(std::move(view));
	}
}


/// <summary>Draws visible beacon markers and labels over the tactical view.</summary>
void Beacon_Draw_Tactical(void)
{
	if (PlayerPtr == NULL || TacticalMap == NULL || LogicalSurface == NULL) {
		return;
	}

	std::vector<BeaconView> markers;
	Beacon_Collect_Visible(markers);
	for (BeaconView const & marker : markers) {
		HouseClass * owner = marker.House;
		if (owner == NULL) {
			continue;
		}

		Coord coord = Cell(marker.CellX, marker.CellY).As_Coord();
		coord.Z = Map.Get_Height_GL(coord);
		Point2D pixel;
		if (!TacticalMap->Coord_To_Pixel(coord, pixel)) {
			continue;
		}
		pixel += TacticalRect.Top_Left();
		if (!TacticalRect.Is_Point_Within(pixel)) {
			continue;
		}

		int const color = DSurface::Build_Hicolor_Pixel(owner->RemapColorRGB);
		Rect const outer(pixel.X - 3, pixel.Y - 3, 7, 7);
		Rect const inner(pixel.X - 2, pixel.Y - 2, 5, 5);
		LogicalSurface->Fill_Rect(Intersect(TacticalRect, outer), color);
		LogicalSurface->Fill_Rect(Intersect(TacticalRect, inner), color);
		Rect const edge(pixel.X - 1, pixel.Y - 1, 3, 3);
		LogicalSurface->Fill_Rect(Intersect(TacticalRect, edge), 0);

		if (!marker.Label.empty()) {
			Simple_Text_Print(marker.Label.c_str(), *LogicalSurface, TacticalRect,
				Point2D(pixel.X + 6, pixel.Y - 9), ColorSchemes[owner->Scheme], 0,
				TextPrintType(TPF_6PT_GRAD | TPF_USE_GRAD_PAL | TPF_FULLSHADOW), 1);
		}
	}
}
