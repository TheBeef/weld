/*******************************************************************************
 * FILENAME:
 *    Dialog_Commit.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the commit dialog.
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
#ifndef __DIALOG_COMMIT_H_
#define __DIALOG_COMMIT_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/UIMainWindow.h"
#include <string>
#include <vector>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
struct CommitRequest
{
    std::vector<std::string> Files;     // Files that will be committed
    std::string Message;                // In: prefill, Out: the message
    std::vector<std::string> History;   // Previous messages
    bool ShowMargin;
    int Margin;
};

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
bool RunCommitDialog(t_UIMainWindow *Win,struct CommitRequest &Req);

#endif   /* end of "#ifndef __DIALOG_COMMIT_H_" */
