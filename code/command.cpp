/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#include "always.h"

#include "command.h"
#include "session.h"


/// <summary>
/// Whether a command may run in this build and session. Developer commands are unavailable
/// outside Debug builds and in every multiplayer game, including one with a single human player.
/// </summary>
bool Command_Is_Available(CommandClass const & command)
{
	if (command.Is_Developer_Only()) {
#ifdef _DEBUG
		if (Session.Is_Network_Game()) {
			return(false);
		}
#else
		return(false);
#endif
	}
	return(command.Is_Available());
}


/// <summary>
/// The player-facing reason a command may not run, or null when it is available or the command
/// gives no reason.
/// </summary>
char const * Command_Unavailable_Reason(CommandClass const & command)
{
	if (command.Is_Developer_Only()) {
#ifdef _DEBUG
		if (Session.Is_Network_Game()) {
			return("Not available in multiplayer");
		}
#else
		return("Not available in this build");
#endif
	}
	return(command.Get_Unavailable_Reason());
}
