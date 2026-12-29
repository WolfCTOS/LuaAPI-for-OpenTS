/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "ui/screens/keyboard/uikeyboard.h"
#include "ui/uiscreen.h"

#include <memory>
#include <string>
#include <vector>

class UIViewClass;


struct UIHotkeyHelpRow
{
	int Command = -1;
	std::string Key;
	std::string Name;
	std::string Category;
	std::string Status;
	bool Unbound = false;
	bool Unavailable = false;
	bool Conflict = false;

	bool operator==(UIHotkeyHelpRow const &) const = default;
};


struct UIHotkeyHelpState
{
	std::vector<UIHotkeyCommand> Commands;
	std::vector<UIHotkeyBinding> Bindings;
	std::vector<UIHotkeyHelpRow> Rows;
	std::string Summary;
};


class UIHotkeyHelpPresenterClass : public UIPresenterClass
{
	public:
		UIHotkeyHelpPresenterClass(UIKeyboardServiceClass & service, UIHotkeyHelpState state);
		virtual void Execute(UIIntent const & intent) override;
		virtual void Refresh(void) override;
		void Reload(void);

		UIHotkeyHelpState State;
		bool Closed = false;

	private:
		UIKeyboardServiceClass & Service;
};


std::unique_ptr<UIViewClass> UI_Hotkey_Help_View(UIHotkeyHelpPresenterClass & presenter);

// Engine side, in uihotkeyhelpdlg.cpp.
void UI_Hotkey_Help_State(UIHotkeyHelpState & state);
void UI_Hotkey_Help_Toggle(void);
void UI_Hotkey_Help_Update(void);
void UI_Hotkey_Help_Close(void);
bool UI_Hotkey_Help_Is_Shown(void);
