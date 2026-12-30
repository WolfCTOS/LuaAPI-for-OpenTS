/*******************************************************************************
 *                                O P E N  T S
 *******************************************************************************
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright 2026 OpenTS contributors
 *
 * See LICENSE.md for applicable additional terms and warranty disclaimers.
 ******************************************************************************/

#pragma once

#include "artfingerprint.h"

class ShapeSet;


namespace ShroudArt
{
	// The loaded shroud and fog shape sets, or NULL when the file is missing or malformed.
	ShapeSet const * Shroud_Shapes(void);
	ShapeSet const * Fog_Shapes(void);

	// The fingerprint of the shape sets the draw routines use.
	Fingerprint const & Local_Fingerprint(void);
}
