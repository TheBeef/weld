/*******************************************************************************
 * FILENAME:
 *    Dialog_Prefs.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the preferences dialog.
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
#ifndef __DIALOG_PREFS_H_
#define __DIALOG_PREFS_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "Settings/Settings.h"
#include "UI/UIMainWindow.h"
#include "UI/UIPrefsDialog.h"

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
bool RunPrefsDialog(t_UIMainWindow *Win,struct Settings &Prefs,
        e_UIPRD_PageType Page);

#endif   /* end of "#ifndef __DIALOG_PREFS_H_" */
