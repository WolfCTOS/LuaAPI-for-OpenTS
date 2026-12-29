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

/* $Header: /CounterStrike/TXTLABEL.CPP 1     3/03/97 10:26a Joe_bostic $ */
/***********************************************************************************************
 ***              C O N F I D E N T I A L  ---  W E S T W O O D  S T U D I O S               ***
 ***********************************************************************************************
 *                                                                                             *
 *                 Project Name : Command & Conquer                                            *
 *                                                                                             *
 *                    File Name : TXTLABEL.H                                                   *
 *                                                                                             *
 *                   Programmer : Bill Randolph                                                *
 *                                                                                             *
 *                   Start Date : 02/06/95                                                     *
 *                                                                                             *
 *                  Last Update : February 6, 1995 [BR]                                        *
 *                                                                                             *
 *---------------------------------------------------------------------------------------------*
 * Functions:                                                                                  *
 *   TextLableClass::Draw_Me -- Graphical update routine                                       *
 *   TextLableClass::TextLabelClass -- Constructor                                             *
 * - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - */

#include "always.h"

#include "txtlabel.h"

#include "_surface.h"
#include "dialog.h"
#include "dsurface.h"
#include "font.h"
#include "globals.h"
#include "lightcon.h"
#include "goptions.h"
#include "scheme.h"
#include "utf8.h"
#include "vector.h"


namespace {

bool Draw_Label_Background(Surface & surface, char const * text, int x, int y, TextPrintType style, int pixwidth, ColorScheme * scheme)
{
	int const transparency = Options.TextLabelBackgroundTransparency;

	if (transparency <= 0 || transparency >= 100 || Options.TextBackgroundColor == 0) {
		return(false);
	}

	unsigned int const opacity = 100 - transparency;

	if (text == NULL || *text == '\0' || scheme == NULL || scheme->Converter == NULL) {
		return(false);
	}

	if (surface.Bytes_Per_Pixel() < 2) {
		return(false);
	}

	FontClass * font = Font_From_TPF(style);
	if (font == NULL) {
		return(false);
	}

	unsigned short const pixel = (unsigned short)scheme->Converter->Convert_Pixel(Options.TextBackgroundColor);
	RGBClass const color = DSurface::Deconstruct_Hicolor_Pixel(pixel);

	int origin_x = x;
	switch (style & (TPF_CENTER|TPF_RIGHT)) {
		case TPF_CENTER:
			origin_x -= font->String_Pixel_Width(text) >> 1;
			break;

		case TPF_RIGHT:
			origin_x -= font->String_Pixel_Width(text);
			break;

		default:
			break;
	}

	bool drew = false;
	int line_x = origin_x;
	int line_y = y;
	char const * line = text;

	while (true) {
		char const * scan = line;
		int width = 0;

		while (*scan != '\0' && *scan != '\r' && *scan != '\n') {
			width += font->Char_Pixel_Width(UTF8::Decode(scan));
		}

		if (pixwidth >= 0 && width > pixwidth) {
			width = pixwidth;
		}

		if (width > 0) {
			Rect const rect(line_x, line_y, width, font->Get_Height());
			if (surface.Fill_Rect_Trans(rect, color, opacity)) {
				drew = true;
			}
		}

		if (*scan == '\0') {
			break;
		}

		line_x = (*scan == '\n') ? surface.Get_Rect().X : origin_x;
		line_y += font->Get_Height();
		line = scan + 1;
	}

	return(drew);
}

}


/***********************************************************************************************
 * TextLableClass::TextLabelClass -- Constructor                                               *
 *                                                                                             *
 * INPUT:                                                                                      *
 *      txt         pointer to text buffer to print from                                       *
 *      x            x-coord for text printing                                                 *
 *      y            y-coord for text printing                                                 *
 *      color         color to print in                                                        *
 *      style         style to print (determines the meaning of x & y)                         *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *      none.                                                                                  *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *      none.                                                                                  *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   03/24/1995 BRR : Created.                                                                 *
 *=============================================================================================*/
TextLabelClass::TextLabelClass(char *txt, int x, int y, int color, TextPrintType style) :
	BASECLASS(x, y, 1, 1, 0, 0),
	Text(txt),
	Color(color),
	Style(style),
	UserData1(0),
	UserData2(0),
	PixWidth(-1)
{

}


/// <summary>
/// Applies the text label outline option to a text print style.
/// </summary>
/// <param name="style">The style the label was created with.</param>
/// <returns>The style to print the label with.</returns>
TextPrintType TextLabelClass::Get_Draw_Style(TextPrintType style)
{
	if (!Options.TextLabelOutline) {
		style = TextPrintType(style & ~(TPF_NOSHADOW|TPF_DROPSHADOW|TPF_FULLSHADOW|TPF_LIGHTSHADOW));
		style = TextPrintType(style | TPF_NOSHADOW);
	}
	return(style);
}


/***********************************************************************************************
 * TextLableClass::Draw_Me -- Graphical update routine                                         *
 *                                                                                             *
 * INPUT:                                                                                      *
 *      forced      true = draw regardless of the current redraw flag state                    *
 *                                                                                             *
 * OUTPUT:                                                                                     *
 *      true = gadget was redrawn, false = wasn't                                              *
 *                                                                                             *
 * WARNINGS:                                                                                   *
 *      none.                                                                                  *
 *                                                                                             *
 * HISTORY:                                                                                    *
 *   03/24/1995 BRR : Created.                                                                 *
 *=============================================================================================*/
int TextLabelClass::Draw_Me(int forced)
{
	if (BASECLASS::Draw_Me(forced)) {
		ColorScheme * scheme = ColorSchemes[Color];
		TextPrintType const style = Get_Draw_Style(Style);
		int background = Options.TextBackgroundColor;

		if (background != 0 && Options.TextLabelBackgroundTransparency > 0) {
			if (Options.TextLabelBackgroundTransparency >= 100 || Draw_Label_Background(*LogicalSurface, Text, X, Y, style, PixWidth, scheme)) {
				background = TBLACK;
			}
		}

		if (PixWidth == -1) {
			Simple_Text_Print(Text, *LogicalSurface, LogicalSurface->Get_Rect(), Point2D(X, Y), scheme, background, style, 1);
//			Fancy_Text_Print(Text, X, Y, Color, TBLACK, Style);
		} else {
			Conquer_Clip_Text_Print(Text, *LogicalSurface, LogicalSurface->Get_Rect(), Point2D(X, Y), scheme, background, style, PixWidth);
		}
		return(true);
	}
	return(false);
}
