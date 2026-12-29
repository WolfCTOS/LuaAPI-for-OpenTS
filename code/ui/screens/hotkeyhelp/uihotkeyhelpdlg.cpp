/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "_ui.h"
#include "globals.h"
#include "nettiming.h"
#include "ui/screens/hotkeyhelp/uihotkeyhelp.h"
#include "ui/screens/keyboard/uikeyboard.h"
#include "ui/uishell.h"
#include "ui/uiview.h"

#include <memory>
#include <utility>


namespace
{

constexpr NetTiming::Milliseconds UI_HOTKEY_HELP_REFRESH = 250;

std::unique_ptr<UIHotkeyHelpPresenterClass> Presenter;
std::unique_ptr<UIViewClass> View;
NetTiming::Milliseconds LastBuild = 0;


NetTiming::Milliseconds Now(void)
{
	return(NetTiming::Default_Clock().Now());
}


bool Can_Show(void)
{
	return(GameActive && PlayerPtr != NULL && SpecialDialog == SDLG_NONE && !UIShell.Screen_Shown());
}

}


void UI_Hotkey_Help_State(UIHotkeyHelpState & state)
{
	state = UIHotkeyHelpState();

	UIKeyboardState keyboard;
	UI_Keyboard_State(keyboard);
	state.Commands = std::move(keyboard.Commands);
	state.Bindings = std::move(keyboard.Bindings);
}


/// <summary>
/// Opens the read-only hotkey help beside the game, or closes it when it is open. It opens in
/// any game, including multiplayer, and never runs a command or changes a binding.
/// </summary>
void UI_Hotkey_Help_Toggle(void)
{
	if (View != nullptr) {
		UI_Hotkey_Help_Close();
		return;
	}

	if (!Can_Show()) {
		return;
	}

	UIHotkeyHelpState state;
	UI_Hotkey_Help_State(state);

	Presenter = std::make_unique<UIHotkeyHelpPresenterClass>(UI_Keyboard_Service(), std::move(state));
	View = UI_Hotkey_Help_View(*Presenter);
	if (!UIShell.Show_Modeless(*View, true)) {
		View.reset();
		Presenter.reset();
		return;
	}
	LastBuild = Now();
}


/// <summary>
/// Keeps the open help in step with the current bindings and command availability.
/// </summary>
void UI_Hotkey_Help_Update(void)
{
	if (View == nullptr) {
		return;
	}

	if (!Can_Show()) {
		UI_Hotkey_Help_Close();
		return;
	}

	Presenter->Drain();
	if (Presenter->Closed) {
		UI_Hotkey_Help_Close();
		return;
	}

	if (!NetTiming::Milliseconds_Have_Elapsed(LastBuild, Now(), UI_HOTKEY_HELP_REFRESH)) {
		return;
	}
	LastBuild = Now();

	UIHotkeyHelpState state;
	UI_Hotkey_Help_State(state);
	if (state.Commands == Presenter->State.Commands && state.Bindings == Presenter->State.Bindings) {
		return;
	}

	Presenter->State.Commands = std::move(state.Commands);
	Presenter->State.Bindings = std::move(state.Bindings);
	Presenter->Reload();
	View->Sync();
}


void UI_Hotkey_Help_Close(void)
{
	if (View != nullptr) {
		UIShell.Hide_Modeless(*View);
		View.reset();
	}
	Presenter.reset();
}


bool UI_Hotkey_Help_Is_Shown(void)
{
	return(View != nullptr);
}
