/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

class CommandClass
{
	public:
		virtual ~CommandClass(void) {}

		virtual char const * Get_Unique_Name(void) const = 0;
		virtual char const * Get_Display_Name(void) const { return(Get_Unique_Name()); }
		virtual char const * Get_Category(void) const = 0;
		virtual char const * Get_Description(void) const = 0;
		virtual bool Is_Available(void) const { return(true); }
		virtual char const * Get_Unavailable_Reason(void) const { return(nullptr); }
		virtual bool Is_Developer_Only(void) const { return(false); }
		virtual void Execute(void) const = 0;
};

bool Command_Is_Available(CommandClass const & command);
char const * Command_Unavailable_Reason(CommandClass const & command);
