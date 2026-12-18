/*******************************************************************************
 * FILENAME:
 *    FileState.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the states a file / folder can be in.  It is shared by
 *    the folder comparison and the version control view.
 *
 * COPYRIGHT:
 *    Copyright 2026 by Paul Hutchinson
 *    Derived from Meld, Copyright (C) 2002-2006 Stephen Kennedy,
 *    2010-2026 Kai Willadsen.
 *
 *    This program is free software; you can redistribute it and/or modify
 *    it under the terms of the GNU General Public License as published by
 *    the Free Software Foundation; either version 2 of the License, or (at
 *    your option) any later version.
 *
 ******************************************************************************/
#ifndef __FILESTATE_H_
#define __FILESTATE_H_

/***  HEADER FILES TO INCLUDE          ***/

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
/* Keep in the same order as Meld's STATE_* constants */
typedef enum
{
    e_FileState_Ignored=0,
    e_FileState_None,           // Unversioned
    e_FileState_Normal,         // Same / unchanged
    e_FileState_NoChange,       // Same after filtering
    e_FileState_Error,
    e_FileState_Empty,          // Placeholder row for an empty folder
    e_FileState_New,
    e_FileState_Modified,
    e_FileState_Renamed,
    e_FileState_Conflict,
    e_FileState_Removed,
    e_FileState_Missing,
    e_FileState_NonExist,       // Not in this pane
    e_FileState_Spinner,        // Still being worked on
    e_FileStateMAX
} e_FileStateType;

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/

#endif   /* end of "#ifndef __FILESTATE_H_" */
