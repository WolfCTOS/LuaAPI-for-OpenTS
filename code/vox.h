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

#pragma once

#include "vox.hh"

#include <string>
#include <utility>
#include <vector>

class INIClass;
class SaveStreamClass;

// The longest announcement name or speech file base name, in characters.
enum { SPEECH_NAME_MAX = 64 };

/*
 * One named announcement in the active EVA registry. Sound is the base file name
 * without its extension; SideSounds holds per-side overrides keyed by the side's INI
 * name.
 */
class SpeechEntryClass
{
	public:
		std::string Name;
		std::string Sound;
		std::vector<std::pair<std::string, std::string>> SideSounds;
};

// Built-in announcement names and historical audio file names.
char const * Speech_Builtin_Name(VoxType speech);
char const * Speech_Builtin_File(VoxType speech);
VoxType Speech_From_Builtin_Name(char const * name);

// The active announcement registry, read from EVA.INI or restored from a save.
void Speech_Registry_Reset(void);
bool Speech_Registry_Read(INIClass const & ini);
bool Speech_Registry_Restore(std::vector<SpeechEntryClass> const & entries, bool is_custom);
bool Speech_Registry_Is_Custom(void);
int Speech_Entry_Count(void);
SpeechEntryClass const * Speech_Get_Entry(int index);
SpeechEntryClass const * Speech_Find_Entry(char const * name);
std::string Speech_Resolve_Reference(char const * text);
char const * Speech_Entry_Sound(SpeechEntryClass const & entry, char const * side_name);
bool Speech_Is_Eva_Entry(SpeechEntryClass const & entry);

bool Save_Speech_Registry(SaveStreamClass & stream);
bool Load_Speech_Registry(SaveStreamClass & stream);

void Speak(char const * name, bool now=false);
void Speak(VoxType voice, bool now=false);
void Speak_AI(void);
void Stop_Speaking(void);
bool Is_Speaking(void);

void Set_Speech_Volume(int volume);
void Set_Speech_State(bool state);
bool Get_Speech_State(void);

char const * Speech_Name(VoxType speech);

extern char const * Speech[VOX_COUNT];
