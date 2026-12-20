/*******************************************************************************
 * FILENAME:
 *    Dialog_NewVersionCheck.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the API to the check for a new version dialog.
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
#ifndef __DIALOG_NEWVERSIONCHECK_H_
#define __DIALOG_NEWVERSIONCHECK_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/UIMainWindow.h"

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
void RunNewVersionCheckDialog(t_UIMainWindow *Win,bool AlreadyChecked);
bool IsNewVersionCheckDialogOpen(void);

#endif   /* end of "#ifndef __DIALOG_NEWVERSIONCHECK_H_" */
