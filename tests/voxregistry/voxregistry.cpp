/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

// Reads the built-in announcement registry and EVA.INI lists of various shapes
// and checks replacement, validation, legacy name translation and side fallback.
// Needs no game data.

#include "dbgprint.h"
#include "ini.h"
#include "vox.h"
#include "xstraw.h"

#include "doctest/doctest.h"

#include <cstring>
#include <string>
#include <vector>

namespace {

void Load(INIClass & ini, char const * text)
{
	BufferStraw straw(text, (int)std::strlen(text));
	ini.Load(straw);
}


bool Read_Registry(char const * text)
{
	INIClass ini;
	Load(ini, text);
	return(Speech_Registry_Read(ini));
}


struct RegistryFixture
{
	RegistryFixture(void) { Speech_Registry_Reset(); }
};

}


TEST_CASE("without EVA.INI the built-in announcements are the registry")
{
	Speech_Registry_Reset();
	CHECK_FALSE(Speech_Registry_Is_Custom());
	CHECK(Speech_Entry_Count() == VOX_COUNT);

	SpeechEntryClass const * entry = Speech_Find_Entry("EVA_UnitReady");
	REQUIRE(entry != nullptr);
	CHECK(entry->Name == "EVA_UnitReady");
	CHECK(entry->Sound == "00-I076");

	CHECK(std::string(Speech_Builtin_Name(VOX_UNIT_READY)) == "EVA_UnitReady");
	CHECK(std::string(Speech_Builtin_File(VOX_UNIT_READY)) == "00-I076");
	CHECK(Speech_From_Builtin_Name("eva_unitready") == VOX_UNIT_READY);
	CHECK(Speech_From_Builtin_Name("00-I076") == VOX_UNIT_READY);
	CHECK(Speech_From_Builtin_Name("NO_SUCH_LINE") == VOX_NONE);
}


TEST_CASE_FIXTURE(RegistryFixture, "a custom list replaces every built-in entry and reordering never changes what a name means")
{
	char const list[] =
		"[DialogList]\r\n"
		"0=EVA_MissionAccomplished\r\n"
		"1=EVA_UnitReady\r\n"
		"\r\n"
		"[EVA_MissionAccomplished]\r\n"
		"Sound=MY_WIN\r\n"
		"\r\n"
		"[EVA_UnitReady]\r\n"
		"Sound=MY_READY\r\n";

	REQUIRE(Read_Registry(list));
	CHECK(Speech_Registry_Is_Custom());
	CHECK(Speech_Entry_Count() == 2);
	CHECK(Speech_Find_Entry("EVA_LowPower") == nullptr);

	SpeechEntryClass const * ready = Speech_Find_Entry("eva_unitready");
	REQUIRE(ready != nullptr);
	CHECK(ready->Name == "EVA_UnitReady");
	CHECK(ready->Sound == "MY_READY");

	// The old number 4 names UnitReady in the historical table, not the fourth entry
	// of the current list.
	CHECK(Speech_Resolve_Reference("4") == "EVA_UnitReady");
	CHECK(Speech_Resolve_Reference("0") == "EVA_MissionAccomplished");
	CHECK(Speech_Resolve_Reference("00-I026") == "EVA_MissionAccomplished");
	CHECK(Speech_Resolve_Reference("EVA_UnitReady") == "EVA_UnitReady");

	char const reordered[] =
		"[DialogList]\r\n"
		"0=EVA_UnitReady\r\n"
		"1=EVA_MissionAccomplished\r\n"
		"\r\n"
		"[EVA_MissionAccomplished]\r\n"
		"Sound=MY_WIN\r\n"
		"\r\n"
		"[EVA_UnitReady]\r\n"
		"Sound=MY_READY\r\n";

	REQUIRE(Read_Registry(reordered));
	ready = Speech_Find_Entry(Speech_Resolve_Reference("4").c_str());
	REQUIRE(ready != nullptr);
	CHECK(ready->Name == "EVA_UnitReady");
	CHECK(ready->Sound == "MY_READY");
	SpeechEntryClass const * win = Speech_Find_Entry(Speech_Resolve_Reference("0").c_str());
	REQUIRE(win != nullptr);
	CHECK(win->Name == "EVA_MissionAccomplished");
	CHECK(win->Sound == "MY_WIN");
}


TEST_CASE_FIXTURE(RegistryFixture, "an omitted engine name resolves to its historical name and has no active definition")
{
	char const list[] =
		"[DialogList]\r\n"
		"0=MY_ONLY_LINE\r\n"
		"\r\n"
		"[MY_ONLY_LINE]\r\n"
		"Sound=MY_SOUND\r\n";

	REQUIRE(Read_Registry(list));
	CHECK(Speech_Resolve_Reference("4") == "EVA_UnitReady");
	CHECK(Speech_Find_Entry("EVA_UnitReady") == nullptr);
	CHECK(Speech_Find_Entry("MY_ONLY_LINE") != nullptr);
}


TEST_CASE_FIXTURE(RegistryFixture, "malformed lists and mappings are refused without replacing the registry")
{
	int const builtin_count = Speech_Entry_Count();
	CHECK(builtin_count == VOX_COUNT);

	char const duplicate[] =
		"[DialogList]\r\n"
		"0=MY_LINE\r\n"
		"1=my_line\r\n"
		"\r\n"
		"[MY_LINE]\r\n"
		"Sound=MY_SOUND\r\n";
	CHECK_FALSE(Read_Registry(duplicate));
	CHECK(Speech_Entry_Count() == builtin_count);

	char const missing_section[] =
		"[DialogList]\r\n"
		"0=MY_LINE\r\n";
	CHECK_FALSE(Read_Registry(missing_section));
	CHECK(Speech_Entry_Count() == builtin_count);

	char const missing_list[] =
		"[MY_LINE]\r\n"
		"Sound=MY_SOUND\r\n";
	CHECK_FALSE(Read_Registry(missing_list));
	CHECK(Speech_Entry_Count() == builtin_count);

	char const empty_list[] =
		"[DialogList]\r\n";
	CHECK_FALSE(Read_Registry(empty_list));
	CHECK(Speech_Entry_Count() == builtin_count);

	char const bad_name[] =
		"[DialogList]\r\n"
		"0=MY LINE\r\n"
		"\r\n"
		"[MY LINE]\r\n"
		"Sound=MY_SOUND\r\n";
	CHECK_FALSE(Read_Registry(bad_name));
	CHECK(Speech_Entry_Count() == builtin_count);

	char const bad_sound[] =
		"[DialogList]\r\n"
		"0=MY_LINE\r\n"
		"\r\n"
		"[MY_LINE]\r\n"
		"Sound=..\\MY_SOUND\r\n";
	CHECK_FALSE(Read_Registry(bad_sound));
	CHECK(Speech_Entry_Count() == builtin_count);

	char const dotted_sound[] =
		"[DialogList]\r\n"
		"0=MY_LINE\r\n"
		"\r\n"
		"[MY_LINE]\r\n"
		"Sound=MY_SOUND.WAV\r\n";
	CHECK_FALSE(Read_Registry(dotted_sound));
	CHECK(Speech_Entry_Count() == builtin_count);

	char const numeric_name[] =
		"[DialogList]\r\n"
		"0=123\r\n"
		"\r\n"
		"[123]\r\n"
		"Sound=MY_SOUND\r\n";
	CHECK_FALSE(Read_Registry(numeric_name));
	CHECK(Speech_Entry_Count() == builtin_count);

	char const none_name[] =
		"[DialogList]\r\n"
		"0=none\r\n"
		"\r\n"
		"[none]\r\n"
		"Sound=MY_SOUND\r\n";
	CHECK_FALSE(Read_Registry(none_name));
	CHECK(Speech_Entry_Count() == builtin_count);

	char const empty_section[] =
		"[DialogList]\r\n"
		"0=MY_LINE\r\n"
		"\r\n"
		"[MY_LINE]\r\n";
	CHECK_FALSE(Read_Registry(empty_section));
	CHECK(Speech_Entry_Count() == builtin_count);

	char const bad_side[] =
		"[DialogList]\r\n"
		"0=MY_LINE\r\n"
		"\r\n"
		"[MY_LINE]\r\n"
		"Sound=MY_SOUND\r\n"
		"GDI=..\\GDI_SOUND\r\n";
	CHECK_FALSE(Read_Registry(bad_side));
	CHECK(Speech_Entry_Count() == builtin_count);
}


TEST_CASE_FIXTURE(RegistryFixture, "Sound defaults to the entry name and side overrides fall back to Sound")
{
	char const list[] =
		"[DialogList]\r\n"
		"0=MY_LINE\r\n"
		"1=MY_SIDE_LINE\r\n"
		"\r\n"
		"[MY_LINE]\r\n"
		"Text=Not spoken.\r\n"
		"Category=System\r\n"
		"\r\n"
		"[MY_SIDE_LINE]\r\n"
		"Sound=MY_DEFAULT\r\n"
		"Text=Not spoken.\r\n"
		"Category=Scenario\r\n"
		"GDI=MY_GDI_SOUND\r\n";

	REQUIRE(Read_Registry(list));
	SpeechEntryClass const * plain = Speech_Find_Entry("MY_LINE");
	REQUIRE(plain != nullptr);
	CHECK(plain->Sound == "MY_LINE");
	CHECK(plain->SideSounds.empty());

	SpeechEntryClass const * sided = Speech_Find_Entry("MY_SIDE_LINE");
	REQUIRE(sided != nullptr);
	CHECK(sided->Sound == "MY_DEFAULT");
	CHECK(sided->SideSounds.size() == 1u);
	CHECK(std::string(Speech_Entry_Sound(*sided, "GDI")) == "MY_GDI_SOUND");
	CHECK(std::string(Speech_Entry_Sound(*sided, "Nod")) == "MY_DEFAULT");
	CHECK(std::string(Speech_Entry_Sound(*sided, nullptr)) == "MY_DEFAULT");
}


TEST_CASE_FIXTURE(RegistryFixture, "EVA classification follows the name or default sound, not the subtitle category")
{
	char const list[] =
		"[DialogList]\r\n"
		"0=EVA_Custom\r\n"
		"1=Mis_Custom\r\n"
		"2=Plain_Custom\r\n"
		"\r\n"
		"[EVA_Custom]\r\n"
		"Sound=MY_VOICE\r\n"
		"Category=Scenario\r\n"
		"\r\n"
		"[Mis_Custom]\r\n"
		"Sound=00-N100\r\n"
		"Category=System\r\n"
		"\r\n"
		"[Plain_Custom]\r\n"
		"Sound=MY_VOICE\r\n"
		"Category=System\r\n";

	REQUIRE(Read_Registry(list));
	CHECK(Speech_Is_Eva_Entry(*Speech_Find_Entry("EVA_Custom")));
	CHECK(Speech_Is_Eva_Entry(*Speech_Find_Entry("Mis_Custom")));
	CHECK_FALSE(Speech_Is_Eva_Entry(*Speech_Find_Entry("Plain_Custom")));
}


TEST_CASE_FIXTURE(RegistryFixture, "a saved registry restores names and mappings and rejects malformed entries")
{
	std::vector<SpeechEntryClass> entries;
	SpeechEntryClass entry;
	entry.Name = "SAVED_LINE";
	entry.Sound = "SAVED_SOUND";
	entry.SideSounds.emplace_back("GDI", "SAVED_GDI");
	entries.push_back(entry);

	REQUIRE(Speech_Registry_Restore(entries, true));
	CHECK(Speech_Registry_Is_Custom());
	CHECK(Speech_Entry_Count() == 1);
	SpeechEntryClass const * restored = Speech_Find_Entry("SAVED_LINE");
	REQUIRE(restored != nullptr);
	CHECK(restored->Sound == "SAVED_SOUND");
	CHECK(std::string(Speech_Entry_Sound(*restored, "GDI")) == "SAVED_GDI");

	std::vector<SpeechEntryClass> duplicate(2, entry);
	CHECK_FALSE(Speech_Registry_Restore(duplicate, true));
	CHECK(Speech_Entry_Count() == 1);

	std::vector<SpeechEntryClass> empty;
	CHECK_FALSE(Speech_Registry_Restore(empty, false));
	CHECK(Speech_Entry_Count() == 1);
}


TEST_CASE("a legacy number outside the built-in table is no announcement, not another entry")
{
	Speech_Registry_Reset();
	CHECK(Speech_Resolve_Reference("-1").empty());
	CHECK(Speech_Resolve_Reference("999999").empty());
	CHECK(Speech_Resolve_Reference("none").empty());
	CHECK(Speech_Resolve_Reference("").empty());
	CHECK(Speech_Resolve_Reference("00-I020") == "EVA_IncomingTransmission");
	CHECK(Speech_Resolve_Reference("EVA_IncomingTransmission") == "EVA_IncomingTransmission");
	CHECK(Speech_Resolve_Reference("UNKNOWN_LINE") == "UNKNOWN_LINE");
}
