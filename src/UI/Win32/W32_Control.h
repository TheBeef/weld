/*******************************************************************************
 * FILENAME:
 *    W32_Control.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file converts between the Win32 controls and the UI's handles for
 *    them (see UIControl.h).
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
#ifndef __W32_CONTROL_H_
#define __W32_CONTROL_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/UIControl.h"
#include "UI/Win32/W32_Common.h"

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/

/*******************************************************************************
 * NAME:
 *    W32Control
 *
 * SYNOPSIS:
 *    template<class t_Ctrl> t_Ctrl *W32Control(HWND Win);
 *
 * PARAMETERS:
 *    Win [I] -- The Win32 control.  For number inputs this is the up/down
 *               control (not the edit control beside it).
 *
 * FUNCTION:
 *    Converts a Win32 control into a UI handle.  For example:
 *        W32Control<t_UIButtonCtrl>(GetCtrl(IDC_MY_BUTTON))
 *
 * RETURNS:
 *    The UI handle.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
template<class t_Ctrl>
t_Ctrl *W32Control(HWND Win)
{
    return reinterpret_cast<t_Ctrl *>(Win);
}

#endif   /* end of "#ifndef __W32_CONTROL_H_" */
