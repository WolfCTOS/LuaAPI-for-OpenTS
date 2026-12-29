/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "savever.h"

#include "savefile.h"

#include "dbgprint.h"
#include "session.h"
#include "utf8.h"

#include <cstdint>
#include <cstring>


/// <summary>
/// Reports whether the text is a well-formed run identity: exactly 32 lowercase hexadecimal
/// characters.
/// </summary>
bool Is_Valid_Run_Identity(char const * identity)
{
	if (identity == nullptr || std::strlen(identity) != SAVE_RUN_IDENTITY_LENGTH) {
		return(false);
	}

	for (int index = 0; index < SAVE_RUN_IDENTITY_LENGTH; index++) {
		char const c = identity[index];
		if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) {
			return(false);
		}
	}
	return(true);
}


namespace
{

char const Hex_Digits[] = "0123456789abcdef";


std::uint64_t Mix_Identity_Value(std::uint64_t value)
{
	value += 0x9E3779B97F4A7C15ULL;
	value = (value ^ (value >> 30)) * 0xBF58476D1CE4E5B9ULL;
	value = (value ^ (value >> 27)) * 0x94D049BB133111EBULL;
	return(value ^ (value >> 31));
}


void Write_Hex64(char * into, std::uint64_t value)
{
	for (int index = 0; index < 16; index++) {
		into[index] = Hex_Digits[(value >> ((15 - index) * 4)) & 0xF];
	}
}

}


/// <summary>
/// Writes a fresh run identity into the buffer, or an empty string when the buffer cannot hold
/// one.
/// </summary>
void Generate_Run_Identity(char * identity, int size)
{
	if (identity == nullptr || size <= SAVE_RUN_IDENTITY_LENGTH) {
		if (identity != nullptr && size > 0) {
			identity[0] = '\0';
		}
		return;
	}

	FILETIME now;
	GetSystemTimeAsFileTime(&now);
	LARGE_INTEGER performance;
	QueryPerformanceCounter(&performance);
	static volatile LONG sequence = 0;
	LONG const turn = InterlockedIncrement(&sequence);

	std::uint64_t seed = ((std::uint64_t)now.dwHighDateTime << 32) | now.dwLowDateTime;
	seed ^= (std::uint64_t)performance.QuadPart;
	seed ^= ((std::uint64_t)GetCurrentProcessId() << 32) | (std::uint64_t)GetCurrentThreadId();
	seed ^= (std::uint64_t)(unsigned long)turn * 0x9E3779B97F4A7C15ULL;

	std::uint64_t const high = Mix_Identity_Value(seed);
	std::uint64_t const low = Mix_Identity_Value(high ^ seed ^ 0xD1B54A32D192ED03ULL);
	Write_Hex64(identity, high);
	Write_Hex64(identity + 16, low);
	identity[SAVE_RUN_IDENTITY_LENGTH] = '\0';
}


/// <summary>
/// Creates an empty save file information block.
/// Every value starts blank so that a block which is only partly filled in -- either by the
/// game before a save or by the loader reading an older save -- still reads sensibly.
/// </summary>
SaveVersionInfo::SaveVersionInfo(void) :
	InternalVersion(0),
	Version(0),
	CampaignNumber(-1),
	ScenarioNumber(0),
	GameType(GAME_NORMAL),
	RunIdentityStatus(RUN_IDENTITY_MISSING)
{
	ScenarioDescription[0] = '\0';
	PlayerHouse[0] = '\0';
	ExecutableName[0] = '\0';
	RunIdentity[0] = '\0';

	StartTime.dwLowDateTime = 0;
	StartTime.dwHighDateTime = 0;

	PlayTime.dwLowDateTime = 0;
	PlayTime.dwHighDateTime = 0;

	LastSaveTime.dwLowDateTime = 0;
	LastSaveTime.dwHighDateTime = 0;

}


/// <summary>
/// Records the version stamp of the save file.
/// This is the save file's own version, kept alongside the internal build version that the
/// load dialog tests compatibility against.
/// </summary>
/// <param name="num">The version number to stamp the save with.</param>
void SaveVersionInfo::Set_Version(int num)
{
	Version = num;
}


/// <summary>
/// Fetches the version stamp of the save file.
/// </summary>
/// <returns>Returns with the version stamp recorded in the save.</returns>
int SaveVersionInfo::Get_Version(void)
{
	return(Version);
}


/// <summary>
/// Records the build version of the game writing the save.
/// The load dialog tests this value against the version it expects and hides any save it
/// does not recognize, so this is what decides whether a save can be offered at all.
/// </summary>
/// <param name="num">The internal version number to stamp the save with.</param>
void SaveVersionInfo::Set_Internal_Version(int num)
{
	InternalVersion = num;
}


/// <summary>
/// Fetches the build version of the game that wrote the save.
/// </summary>
/// <returns>Returns with the internal version recorded in the save.</returns>
int SaveVersionInfo::Get_Internal_Version(void)
{
	return(InternalVersion);
}


/// <summary>
/// Records the description to show for this save.
/// This is the text the load game dialog lists the save under. It is truncated if it will
/// not fit the buffer it is kept in.
/// </summary>
void SaveVersionInfo::Set_Scenario_Description(const char * desc)
{
	UTF8::Copy(ScenarioDescription, ARRAY_SIZE(ScenarioDescription), desc);
}


/// <summary>
/// Fetches the description shown for this save.
/// </summary>
/// <returns>Returns with the description recorded in the save.</returns>
const char * SaveVersionInfo::Get_Scenario_Description(void)
{
	return(ScenarioDescription);
}


/// <summary>
/// Records the house the player was commanding.
/// The name is truncated if it will not fit the buffer it is kept in.
/// </summary>
void SaveVersionInfo::Set_Player_House(const char * name)
{
	PlayerHouse[ARRAY_SIZE(PlayerHouse) - 1] = 0;
	strncpy(PlayerHouse, name, ARRAY_SIZE(PlayerHouse) - 1);
}


/// <summary>
/// Fetches the house the player was commanding.
/// </summary>
/// <returns>Returns with the house name recorded in the save.</returns>
const char * SaveVersionInfo::Get_Player_House(void)
{
	return(PlayerHouse);
}


/// <summary>
/// Records the campaign this save was made in.
/// </summary>
/// <param name="num">The campaign number, or -1 when the game is not part of a campaign.</param>
void SaveVersionInfo::Set_Campaign_Number(int num)
{
	CampaignNumber = num;
}


/// <summary>
/// Fetches the campaign this save was made in.
/// </summary>
/// <returns>Returns with the campaign number recorded in the save, or -1 if the game was
/// not part of a campaign.</returns>
int SaveVersionInfo::Get_Campaign_Number(void)
{
	return(CampaignNumber);
}


/// <summary>
/// Records the scenario this save was made in.
/// </summary>
/// <param name="num">The scenario number within the campaign.</param>
void SaveVersionInfo::Set_Scenario_Number(int num)
{
	ScenarioNumber = num;
}


/// <summary>
/// Fetches the scenario this save was made in.
/// </summary>
/// <returns>Returns with the scenario number recorded in the save.</returns>
int SaveVersionInfo::Get_Scenario_Number(void)
{
	return(ScenarioNumber);
}


/// <summary>
/// Records the name of the program writing the save.
/// The name is truncated if it will not fit the buffer it is kept in.
/// </summary>
void SaveVersionInfo::Set_Executable_Name(const char * name)
{
	ExecutableName[sizeof(ExecutableName) - 1] = 0;
	strncpy(ExecutableName, name, sizeof(ExecutableName) - 1);
}


/// <summary>
/// Fetches the name of the program that wrote the save.
/// </summary>
/// <returns>Returns with the executable name recorded in the save.</returns>
const char * SaveVersionInfo::Get_Executable_Name(void)
{
	return(ExecutableName);
}


/// <summary>
/// Records the time this game was begun.
/// </summary>
void SaveVersionInfo::Set_Start_Time(FILETIME &time)
{
	StartTime = time;
}


/// <summary>
/// Fetches the time this game was begun.
/// </summary>
/// <returns>Returns with the time stamp taken when the game was started.</returns>
FILETIME SaveVersionInfo::Get_Start_Time(void)
{
	return(StartTime);
}


/// <summary>
/// Records how long this game has been played.
/// </summary>
void SaveVersionInfo::Set_Play_Time(FILETIME &time)
{
	PlayTime = time;
}


/// <summary>
/// Fetches how long this game has been played.
/// </summary>
/// <returns>Returns with the accumulated play time recorded in the save.</returns>
FILETIME SaveVersionInfo::Get_Play_Time(void)
{
	return(PlayTime);
}


/// <summary>
/// Records the time this game was last saved.
/// </summary>
void SaveVersionInfo::Set_Last_Time(FILETIME &time)
{
	LastSaveTime = time;
}


/// <summary>
/// Fetches the time this game was last saved.
/// </summary>
/// <returns>Returns with the time stamp of the most recent save.</returns>
FILETIME SaveVersionInfo::Get_Last_Time(void)
{
	return(LastSaveTime);
}


/// <summary>
/// Records the kind of game being saved.
/// </summary>
/// <param name="type">The session type the game is being played as.</param>
void SaveVersionInfo::Set_Game_Type(int type)
{
	GameType = type;
}


/// <summary>
/// Fetches the kind of game this save was made in.
/// </summary>
/// <returns>Returns with the session type recorded when the game was saved.</returns>
int SaveVersionInfo::Get_Game_Type(void)
{
	return(GameType);
}


/// <summary>
/// Records the identity of the run that wrote the save.
/// </summary>
void SaveVersionInfo::Set_Run_Identity(char const * identity)
{
	if (identity == nullptr) {
		RunIdentity[0] = '\0';
		RunIdentityStatus = RUN_IDENTITY_MISSING;
		return;
	}

	std::strncpy(RunIdentity, identity, ARRAY_SIZE(RunIdentity) - 1);
	RunIdentity[ARRAY_SIZE(RunIdentity) - 1] = '\0';
	if (RunIdentity[0] == '\0') {
		RunIdentityStatus = RUN_IDENTITY_MISSING;
	} else {
		RunIdentityStatus = Is_Valid_Run_Identity(RunIdentity) ? RUN_IDENTITY_VALID : RUN_IDENTITY_MALFORMED;
	}
}


/// <summary>
/// Fetches the identity of the run that wrote the save, or an empty string when the save has
/// none.
/// </summary>
char const * SaveVersionInfo::Get_Run_Identity(void) const
{
	return(RunIdentity);
}


/// <summary>
/// Reports whether the save has no run identity, a well-formed one, or a malformed one.
/// </summary>
SaveVersionInfo::RunIdentityState SaveVersionInfo::Get_Run_Identity_State(void) const
{
	return(RunIdentityStatus);
}


/// <summary>
/// Writes every listing field into the file's field table.
/// </summary>
void SaveVersionInfo::Save(SaveFileClass & file) const
{
	file.Set_String(PIDSI_SCEN_DESCRIP, ScenarioDescription);
	file.Set_String(PIDSI_PLAYER_HOUSE, PlayerHouse);
	file.Set_Int(PIDSI_G_VERSION, Version);
	file.Set_Int(PIDSI_INTERNAL_VER, InternalVersion);
	file.Set_Time(PIDSI_G_START_TIME, StartTime);
	file.Set_Time(PIDSI_LAST_SAVE_TIME, LastSaveTime);
	file.Set_Time(PIDSI_G_PLAY_TIME, PlayTime);
	file.Set_String(PIDSI_EXEC_NAME, ExecutableName);
	file.Set_Int(PIDSI_SCENARIO_NUM, ScenarioNumber);
	file.Set_Int(PIDSI_CAMPAIGN_NUM, CampaignNumber);
	file.Set_Int(PIDSI_GAME_TYPE, GameType);
	if (RunIdentity[0] != '\0') {
		file.Set_String(PIDSI_RUN_ID, RunIdentity);
	}
}


/// <summary>
/// Reads the listing fields the file carries; a field the file lacks keeps its default.
/// </summary>
/// <returns>bool; Does the file record an internal version at all?</returns>
bool SaveVersionInfo::Load(SaveFileClass const & file)
{
	file.Get_String(PIDSI_SCEN_DESCRIP, ScenarioDescription, sizeof(ScenarioDescription));
	file.Get_String(PIDSI_PLAYER_HOUSE, PlayerHouse, sizeof(PlayerHouse));
	file.Get_Int(PIDSI_G_VERSION, &Version);
	file.Get_Time(PIDSI_G_START_TIME, &StartTime);
	file.Get_Time(PIDSI_LAST_SAVE_TIME, &LastSaveTime);
	file.Get_Time(PIDSI_G_PLAY_TIME, &PlayTime);
	file.Get_String(PIDSI_EXEC_NAME, ExecutableName, sizeof(ExecutableName));
	file.Get_Int(PIDSI_SCENARIO_NUM, &ScenarioNumber);
	file.Get_Int(PIDSI_CAMPAIGN_NUM, &CampaignNumber);
	file.Get_Int(PIDSI_GAME_TYPE, &GameType);

	RunIdentity[0] = '\0';
	RunIdentityStatus = RUN_IDENTITY_MISSING;
	if (file.Has_Field(PIDSI_RUN_ID)) {
		std::size_t length = 0;
		if (!file.Get_String(PIDSI_RUN_ID, RunIdentity, sizeof(RunIdentity), &length)) {
			RunIdentityStatus = RUN_IDENTITY_MALFORMED;
		} else if (length == 0) {
			RunIdentityStatus = RUN_IDENTITY_MISSING;
		} else if (length == SAVE_RUN_IDENTITY_LENGTH && Is_Valid_Run_Identity(RunIdentity)) {
			RunIdentityStatus = RUN_IDENTITY_VALID;
		} else {
			RunIdentityStatus = RUN_IDENTITY_MALFORMED;
		}
	}

	return(file.Get_Int(PIDSI_INTERNAL_VER, &InternalVersion));
}
