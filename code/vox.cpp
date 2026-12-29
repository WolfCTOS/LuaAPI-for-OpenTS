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

#include "always.h"

#include "vox.h"

#include "audio/audioengine.h"
#include "dbgprint.h"
#include "globals.h"
#include "savestream.h"
#include "scenario.h"
#include "side.h"
#include "stimer.h"
#include "timer.h"
#include "voxqueue.h"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <set>
#include <string>
#include <utility>
#include <vector>

CDTimerClass<SystemTimerClass> SpeakTimer;

namespace {

int const PRIORITY_NORMAL = 50;
int const PRIORITY_CRITICAL = 255;
int const SETTLE_TICKS = TIMER_SECOND;
int const GAP_TICKS = TIMER_SECOND / 2;
int const MAX_MISSING_REPORTS = 16;
int const MAX_SAVED_SPEECH_ENTRIES = 65536;

// The lines waiting to be spoken, the one speaking, and the silence between.
VoxQueueClass Queue;
AudioHandle Current;
std::string CurrentVoice;
CDTimerClass<SystemTimerClass> SpeakGapTimer;

std::set<std::string> ReportedMissing;
int MissingReportCount = 0;


bool Is_Critical_Line(char const * name)
{
	return(_stricmp(name, "EVA_MissionAccomplished") == 0 || _stricmp(name, "EVA_MissionFailed") == 0);
}


char const * Current_Side_Name(void)
{
	if (Scen != NULL) {
		SideType side = Scen->SpeechSide != SIDE_NONE ? Scen->SpeechSide : Scen->PlayerSide;
		if (side != SIDE_NONE && (int)side >= SIDE_FIRST && (int)side < Sides.Count()) {
			return(Sides[side]->IniName);
		}
	}
	return(NULL);
}


void Report_Missing_Speech(char const * name)
{
	if (name == NULL || name[0] == '\0') {
		return;
	}
	std::string key(name);
	std::transform(key.begin(), key.end(), key.begin(), [](unsigned char c) { return((char)std::tolower(c)); });
	if (ReportedMissing.find(key) != ReportedMissing.end()) {
		return;
	}
	if (MissingReportCount >= MAX_MISSING_REPORTS) {
		return;
	}
	ReportedMissing.insert(key);
	MissingReportCount++;
	DebugString("Speech: no announcement named '%s' is registered.\n", name);
}

} // namespace

static int SpeechVolume = 255;
static bool SpeechEnabled = true;

#ifdef _DEBUG
/***********************************************************************************************
 * Speech_Name -- Fetches the name for the voice specified.                                    *
 *                                                                                             *
 *    Use this routine to fetch the ASCII name of the speech id specified. Typical use of this *
 *    would be to build a displayable list of the speech types. The trigger system uses this   *
 *    so that a speech type can be selected.                                                   *
 *                                                                                             *
 * INPUT:   speech   -- The speech type id to convert to ASCII string.                         *
 *                                                                                             *
 * OUTPUT:  Returns with a pointer to the speech ASCII representation of the speech id type.   *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   06/01/1996 JLB : Created.                                                                 *
 *=============================================================================================*/
char const * Speech_Name(VoxType speech)
{
	if (speech == VOX_NONE) return("none");
	return(Speech[speech]);
}
#endif


/***********************************************************************************************
 * Speak -- Computer speaks to the player.                                                     *
 *                                                                                             *
 *    This routine is used to have the game computer (EVA) speak to the player. A request     *
 *    names an announcement in the active registry. A missing name is silent and reported     *
 *    once; it never falls back to another entry.                                              *
 *                                                                                             *
 * INPUT:   name -- The stable announcement name to speak.                                    *
 *          now  -- Should the line go ahead of the waiting lines?                            *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *=============================================================================================*/
void Speak(char const * name, bool now)
{
	if (Debug_Quiet || SpeechVolume <= 0 || !AudioEngine.Is_Available()) {
		return;
	}
	if (name == NULL || name[0] == '\0') {
		return;
	}

	SpeechEntryClass const * entry = Speech_Find_Entry(name);
	if (entry == NULL) {
		Report_Missing_Speech(name);
		return;
	}
	if (!SpeechEnabled && Speech_Is_Eva_Entry(*entry)) {
		return;
	}

	bool critical = Is_Critical_Line(entry->Name.c_str());
	bool idle = !Current.Is_Valid() && Queue.Count() == 0;
	VoxControlType control = now ? VOXC_QUEUED_INTERRUPT : (critical ? VOXC_CRITICAL : VOXC_QUEUE);
	int priority = critical ? PRIORITY_CRITICAL : PRIORITY_NORMAL;
	std::string playing = Current.Is_Valid() ? CurrentVoice : std::string();
	if (Queue.Submit(entry->Name, priority, control, playing)) {
		AudioEngine.Stop_Stream(Current);
		Current.Clear();
		CurrentVoice.clear();
	}

	// A burst settles for a second before its first line, unless one is wanted at once.
	if (idle) {
		SpeakTimer = SETTLE_TICKS;
		SpeakGapTimer = 0;
	}
	if (now) {
		SpeakTimer = 0;
	}
	Speak_AI();
}


/***********************************************************************************************
 * Speak -- Computer speaks a built-in announcement by its number.                            *
 *                                                                                             *
 *    The number is turned into the announcement's stable name and then played through the    *
 *    active registry, so a custom EVA.INI may replace or omit it.                            *
 *                                                                                             *
 * INPUT:   voice -- The built-in speech number to speak.                                     *
 *          now   -- Should the line go ahead of the waiting lines?                           *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *=============================================================================================*/
void Speak(VoxType voice, bool now)
{
	char const * name = Speech_Builtin_Name(voice);
	if (name != NULL) {
		Speak(name, now);
	}
}


/***********************************************************************************************
 * Speak_AI -- Handles starting the EVA voices.                                                *
 *                                                                                             *
 *    This starts the EVA voice talking as well. If there is any speech request in the queue,  *
 *    it will be started when the current voice is finished. Call this routine as often as     *
 *    possible (once per game tick is sufficient).                                             *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/27/1994 JLB : Created.                                                                 *
 *   10/11/1996 JLB : Handles multiple speech buffers.                                         *
 *=============================================================================================*/
void Speak_AI(void)
{
	if (Debug_Quiet || !AudioEngine.Is_Available()) return;

	if (Current.Is_Valid()) {
		return;
	}
	if (!CurrentVoice.empty()) {
		// The line has ended; the next one waits its half second.
		CurrentVoice.clear();
		SpeakGapTimer = GAP_TICKS;
	}
	if (Queue.Count() == 0 || SpeakTimer > 0 || SpeakGapTimer > 0) {
		return;
	}

	// A line whose name or file is missing is passed over for the next.
	std::string next;
	while (Queue.Next(next)) {
		SpeechEntryClass const * entry = Speech_Find_Entry(next.c_str());
		if (entry == NULL) {
			Report_Missing_Speech(next.c_str());
			continue;
		}

		char name[_MAX_FNAME + _MAX_EXT];
		bool found = false;
		char const * side_name = Current_Side_Name();
		if (side_name != NULL) {
			char const * side_sound = Speech_Entry_Sound(*entry, side_name);
			if (side_sound != entry->Sound.c_str() && AudioEngineClass::Find_Named_File(side_sound, name, sizeof(name))) {
				found = true;
			}
		}
		if (!found && AudioEngineClass::Find_Named_File(entry->Sound.c_str(), name, sizeof(name))) {
			found = true;
		}
		if (!found) {
			continue;
		}
		Current = AudioEngine.Open_Stream(name, AUDIO_GROUP_SPEECH, 1.0f, false);
		if (Current.Is_Valid()) {
			CurrentVoice = next;
			return;
		}
	}
}


/***********************************************************************************************
 * Stop_Speaking -- Forces the EVA voice to stop talking.                                      *
 *                                                                                             *
 *    Use this routine to immediately stop the EVA voice from speaking. It also clears out     *
 *    the pending voice queue.                                                                 *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   12/27/1994 JLB : Created.                                                                 *
 *=============================================================================================*/
void Stop_Speaking(void)
{
	Queue.Clear();
	if (Current.Is_Valid()) {
		AudioEngine.Stop_Stream(Current);
	}
	Current.Clear();
	CurrentVoice.clear();
	SpeakGapTimer = 0;
}


/***********************************************************************************************
 * Is_Speaking -- Checks to see if the eva voice is still playing.                             *
 *                                                                                             *
 *    Call this routine when the EVA voice being played needs to be checked. A typical use     *
 *    of this would be when some action needs to be delayed until the voice has finished --    *
 *    say the end of the game.                                                                 *
 *                                                                                             *
 * INPUT:   none                                                                               *
 *                                                                                             *
 * OUTPUT:  bool; Is the EVA voice still playing?                                              *
 *                                                                                             *
 * WARNINGS:   none                                                                            *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   03/12/1995 JLB : Created.                                                                 *
 *=============================================================================================*/
bool Is_Speaking(void)
{
	Speak_AI();
	return(!Debug_Quiet && AudioEngine.Is_Available() && (Current.Is_Valid() || Queue.Count() > 0));
}


/// <summary>
/// Sets the volume that the EVA voice plays at.
/// The options screen calls this as the player drags the voice slider. Any speech already
/// playing has its volume adjusted to match, so the change is heard immediately.
/// </summary>
/// <param name="volume">The desired volume, where 255 is the loudest.</param>
void Set_Speech_Volume(int volume)
{
	SpeechVolume = std::min(volume, 255);
	AudioEngine.Set_Group_Gain(AUDIO_GROUP_SPEECH, (float)std::max(SpeechVolume, 0) / 255.0f);
}


/// <summary>
/// Sets whether the EVA voice lines may be spoken.
/// The trigger system uses this to keep EVA quiet while a scripted sequence plays. With
/// it turned off, only the speech outside the EVA voice set is allowed through.
/// </summary>
/// <param name="state">Should EVA be allowed to speak her own lines?</param>
void Set_Speech_State(bool state)
{
	SpeechEnabled = state;
}


/// <summary>
/// Determines if the EVA voice lines are enabled.
/// </summary>
/// <returns>bool; Is EVA allowed to speak her own lines?</returns>
bool Get_Speech_State(void)
{
	return(SpeechEnabled);
}


/// <summary>
/// Writes the active announcement names and their sound mappings to a save stream.
/// The pending queue is not written, so loading a save never replays waiting speech.
/// </summary>
/// <returns>bool; Was the registry written whole?</returns>
bool Save_Speech_Registry(SaveStreamClass & stream)
{
	bool custom = Speech_Registry_Is_Custom();
	stream.Serialize(custom);

	int count = Speech_Entry_Count();
	stream.Serialize(count);
	for (int index = 0; index < count; index++) {
		SpeechEntryClass const * entry = Speech_Get_Entry(index);
		if (entry == NULL) {
			stream.Fail();
			return(false);
		}
		std::string name = entry->Name;
		std::string sound = entry->Sound;
		stream.Serialize(name);
		stream.Serialize(sound);

		int side_count = (int)entry->SideSounds.size();
		stream.Serialize(side_count);
		for (std::pair<std::string, std::string> const & side : entry->SideSounds) {
			std::string side_name = side.first;
			std::string side_sound = side.second;
			stream.Serialize(side_name);
			stream.Serialize(side_sound);
		}
	}
	return(!stream.Was_Error());
}


/// <summary>
/// Restores and validates the announcement registry a save was written with.
/// The registry is replaced only when every saved entry is valid; a malformed or
/// incomplete list fails the load.
/// </summary>
/// <returns>bool; Was a valid registry restored?</returns>
bool Load_Speech_Registry(SaveStreamClass & stream)
{
	bool custom = false;
	int count = 0;
	stream.Serialize(custom);
	stream.Serialize(count);
	if (stream.Was_Error()) {
		return(false);
	}
	if (count <= 0 || count > MAX_SAVED_SPEECH_ENTRIES) {
		stream.Fail();
		return(false);
	}

	std::vector<SpeechEntryClass> entries;
	entries.reserve((std::size_t)count);
	for (int index = 0; index < count; index++) {
		SpeechEntryClass entry;
		stream.Serialize(entry.Name);
		stream.Serialize(entry.Sound);

		int side_count = 0;
		stream.Serialize(side_count);
		if (stream.Was_Error()) {
			return(false);
		}
		if (side_count < 0 || side_count > MAX_SAVED_SPEECH_ENTRIES) {
			stream.Fail();
			return(false);
		}
		entry.SideSounds.reserve((std::size_t)side_count);
		for (int side_index = 0; side_index < side_count; side_index++) {
			std::string side_name;
			std::string side_sound;
			stream.Serialize(side_name);
			stream.Serialize(side_sound);
			if (stream.Was_Error()) {
				return(false);
			}
			entry.SideSounds.emplace_back(std::move(side_name), std::move(side_sound));
		}
		entries.push_back(std::move(entry));
	}

	// Nothing read from the file is trusted until the whole list passes validation.
	if (!Speech_Registry_Restore(entries, custom)) {
		stream.Fail();
		return(false);
	}
	ReportedMissing.clear();
	MissingReportCount = 0;
	return(true);
}
