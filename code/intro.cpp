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

/* $Header: /CounterStrike/INTRO.CPP 1     3/03/97 10:24a Joe_bostic $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : INTRO.H                                                      *
 *                                                                                             *
 *                   Programmer : Barry W. Green                                               *
 *                                                                                             *
 *                   Start Date : May 8, 1995                                                  *
 *                                                                                             *
 *                  Last Update : May 8, 1995  [BWG]                                           *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#include "always.h"

#include "intro.h"

#include "ccfile.h"
#include "movie.h"

#include <cstdio>


/***********************************************************************************************
 * Choose_Side -- play the introduction movies, select house                                   *
 *                                                                                             *
 * INPUT:   side  -- the side whose intro to play, as its disc number.                         *
 *                                                                                             *
 * OUTPUT:  none                                                                               *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   5/08/1995 BWG : Created.                                                                  *
 *=============================================================================================*/
void Choose_Side(int side)
{
	char name[16];
	std::snprintf(name, sizeof(name), "INTR%d.VQA", side);

	// Each side's intro was INTRO.VQA on its own disc, so an installation
	// holding both has to keep them apart by name.
	if (CCFileClass(name).Is_Available()) {
		Play_Movie(name);
		return;
	}

	Play_Movie("INTRO.VQA");
}


/// <summary>
/// Plays the introduction movies for the main menu's Intro / Sneak Peek item.
/// Each side's INTR&lt;n&gt;.VQA plays when that file is available, and INTRO.VQA plays
/// instead when neither side's file is. A missing movie is skipped without stopping the menu.
/// </summary>
void Play_Menu_Intros(void)
{
	bool played_side_intro = false;

	for (int side = 0; side < 2; side++) {
		char name[16];
		std::snprintf(name, sizeof(name), "INTR%d.VQA", side);

		if (CCFileClass(name).Is_Available()) {
			Play_Movie(name);
			played_side_intro = true;
		}
	}

	if (!played_side_intro) {
		Play_Movie("INTRO.VQA");
	}
}
