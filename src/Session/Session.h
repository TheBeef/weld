/*******************************************************************************
 * FILENAME:
 *    Session.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the session info.  This is the things the user does while
 *    using the program that are remembered for the next time it is run (like
 *    the last folder used).
 *
 *    This is not for preferences.  Things the user sets in the preferences
 *    dialog go in Settings/Settings.h.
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
#ifndef __SESSION_H_
#define __SESSION_H_

/***  HEADER FILES TO INCLUDE          ***/
#include <stdint.h>
#include <string>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
struct Session
{
    /* New comparison dialog (the last folder picked for each input) */
    std::string NewDiffFileDir0;        // File, left
    std::string NewDiffFileDir1;        // File, middle / right
    std::string NewDiffFileDir2;        // File, right (3 way)
    std::string NewDiffFolderDir0;      // Folder, left
    std::string NewDiffFolderDir1;      // Folder, middle / right
    std::string NewDiffFolderDir2;      // Folder, right (3 way)
    std::string NewDiffVCDir;           // Version control
    std::string NewDiffPatchFolderDir;  // Patch, folder
    std::string NewDiffPatchFileDir;    // Patch, patch file

    /* New version check */
    int64_t NextCheckTime;              // When to check next (seconds since the epoch, 0 = not set)
};

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/
extern struct Session g_Session;

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
void SetDefaultSession(struct Session &S);
bool LoadSession(void);
bool SaveSession(void);

#endif   /* end of "#ifndef __SESSION_H_" */
