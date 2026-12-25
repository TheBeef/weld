/*******************************************************************************
 * FILENAME:
 *    W32_GdiPlus.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file includes GDI+ (part of Windows).  GDI+ needs a few things that
 *    WIN32_LEAN_AND_MEAN and NOMINMAX turn off, so use this file instead of
 *    including gdiplus.h directly.
 *
 * COPYRIGHT:
 *    Copyright 2026 by Paul Hutchinson
 *
 *    This program is free software; you can redistribute it and/or modify
 *    it under the terms of the GNU General Public License as published by
 *    the Free Software Foundation; either version 2 of the License, or (at
 *    your option) any later version.
 *
 ******************************************************************************/
#ifndef __W32_GDIPLUS_H_
#define __W32_GDIPLUS_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/Win32/W32_Common.h"
#include <algorithm>
#include <objidl.h>
#include <propidl.h>
namespace Gdiplus
{
    using std::min;
    using std::max;
}
#include <gdiplus.h>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/

#endif   /* end of "#ifndef __W32_GDIPLUS_H_" */
