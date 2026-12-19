/*******************************************************************************
 * FILENAME:
 *    Dialog_Patch.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the "Format as Patch" dialog.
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
#ifndef __DIALOG_PATCH_H_
#define __DIALOG_PATCH_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/UIMainWindow.h"
#include <functional>
#include <string>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
/* Builds the patch text.  'Side' is 0 for left/middle or 1 for
   middle/right.  'Reverse' swaps the direction of the patch. */
typedef std::function<std::string(int Side,bool Reverse)> t_PatchMaker;

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
void RunPatchDialog(t_UIMainWindow *Win,int NumPanes,
        const t_PatchMaker &MakePatch);

#endif   /* end of "#ifndef __DIALOG_PATCH_H_" */
