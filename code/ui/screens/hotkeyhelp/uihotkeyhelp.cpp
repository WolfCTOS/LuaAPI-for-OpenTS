/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "ui/screens/hotkeyhelp/uihotkeyhelp.h"

#include "ui/rml/rmlview.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <utility>


UIHotkeyHelpPresenterClass::UIHotkeyHelpPresenterClass(UIKeyboardServiceClass & service, UIHotkeyHelpState state) :
	State(std::move(state)),
	Service(service)
{
	Reload();
}


void UIHotkeyHelpPresenterClass::Execute(UIIntent const & intent)
{
	if (intent.Name == "close" || intent.Name == "cancel" || intent.Name == "ok") {
		Closed = true;
	}
}


void UIHotkeyHelpPresenterClass::Refresh(void)
{
}


void UIHotkeyHelpPresenterClass::Reload(void)
{
	State.Rows.clear();

	int unbound = 0;
	int unavailable = 0;
	int conflicts = 0;

	for (int command = 0; command < (int)State.Commands.size(); command++) {
		UIHotkeyCommand const & info = State.Commands[command];

		UIHotkeyHelpRow row;
		row.Command = command;
		row.Name = info.Name;
		row.Category = info.Category;

		std::vector<int> keys;
		for (UIHotkeyBinding const & binding : State.Bindings) {
			if (binding.Command == command && binding.Key != 0
				&& std::find(keys.begin(), keys.end(), binding.Key) == keys.end()) {
				keys.push_back(binding.Key);
			}
		}

		row.Unbound = keys.empty();
		if (row.Unbound) {
			unbound++;
			row.Key = "Unbound";
		} else {
			for (int key : keys) {
				if (!row.Key.empty()) {
					row.Key += ", ";
				}
				row.Key += Service.Key_Name(key);
			}
			for (int key : keys) {
				for (UIHotkeyBinding const & binding : State.Bindings) {
					if (binding.Key == key && binding.Command != command
						&& binding.Command >= 0 && binding.Command < (int)State.Commands.size()) {
						row.Conflict = true;
						break;
					}
				}
				if (row.Conflict) {
					break;
				}
			}
		}
		if (row.Conflict) {
			conflicts++;
		}

		row.Unavailable = !info.Available;
		if (row.Unavailable) {
			unavailable++;
			row.Status = info.UnavailableReason.empty() ? std::string("Unavailable") : info.UnavailableReason;
		} else if (row.Conflict) {
			row.Status = "Key conflict";
		} else if (row.Unbound) {
			row.Status = "No key assigned";
		}

		State.Rows.push_back(std::move(row));
	}

	std::stable_sort(State.Rows.begin(), State.Rows.end(), [](UIHotkeyHelpRow const & a, UIHotkeyHelpRow const & b) {
		int order = stricmp(a.Category.c_str(), b.Category.c_str());
		if (order != 0) {
			return(order < 0);
		}
		order = stricmp(a.Name.c_str(), b.Name.c_str());
		if (order != 0) {
			return(order < 0);
		}
		return(a.Command < b.Command);
	});

	char buffer[256];
	if (conflicts > 0) {
		std::snprintf(buffer, sizeof(buffer), "%d commands, %d unbound, %d unavailable, %d conflicts",
			(int)State.Commands.size(), unbound, unavailable, conflicts);
	} else {
		std::snprintf(buffer, sizeof(buffer), "%d commands, %d unbound, %d unavailable",
			(int)State.Commands.size(), unbound, unavailable);
	}
	State.Summary = buffer;
}


namespace
{

class UIHotkeyHelpViewClass : public UIRmlViewClass
{
	public:
		explicit UIHotkeyHelpViewClass(UIHotkeyHelpPresenterClass & presenter) :
			UIRmlViewClass(presenter, "hotkeyhelp.rml", "hotkeyhelp"),
			Data(presenter)
		{
		}

		virtual void Sync(void) override
		{
			Model.DirtyAllVariables();
		}

	protected:
		virtual bool Bind(Rml::DataModelConstructor & model) override
		{
			Rml::StructHandle<UIHotkeyHelpRow> row = model.RegisterStruct<UIHotkeyHelpRow>();
			if (!row) {
				return(false);
			}
			row.RegisterMember("command", &UIHotkeyHelpRow::Command);
			row.RegisterMember("key", &UIHotkeyHelpRow::Key);
			row.RegisterMember("name", &UIHotkeyHelpRow::Name);
			row.RegisterMember("category", &UIHotkeyHelpRow::Category);
			row.RegisterMember("status", &UIHotkeyHelpRow::Status);
			row.RegisterMember("unbound", &UIHotkeyHelpRow::Unbound);
			row.RegisterMember("unavailable", &UIHotkeyHelpRow::Unavailable);
			row.RegisterMember("conflict", &UIHotkeyHelpRow::Conflict);

			UIHotkeyHelpState & state = Data.State;
			return(model.RegisterArray<std::vector<UIHotkeyHelpRow>>()
				&& model.Bind("rows", &state.Rows)
				&& model.Bind("summary", &state.Summary));
		}

	private:
		UIHotkeyHelpPresenterClass & Data;
};

}


std::unique_ptr<UIViewClass> UI_Hotkey_Help_View(UIHotkeyHelpPresenterClass & presenter)
{
	return(std::make_unique<UIHotkeyHelpViewClass>(presenter));
}
