/*******************************************************************************
 * FILENAME:
 *    W32_System.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the parts of the general GUI services (see UISystem.h)
 *    that the rest of the Win32 GUI needs.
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
#ifndef __W32_SYSTEM_H_
#define __W32_SYSTEM_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/UISystem.h"
#include "UI/Win32/W32_Common.h"

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
bool W32SYS_Init(void);
void W32SYS_Shutdown(void);
bool W32SYS_RunIdleTimers(void);
HWND W32SYS_GetDialogOwner(void);

#endif   /* end of "#ifndef __W32_SYSTEM_H_" */
