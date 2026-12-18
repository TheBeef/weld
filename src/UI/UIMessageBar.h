/*******************************************************************************
 * FILENAME:
 *    UIMessageBar.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the types used by the message bars that the comparison
 *    views show above their contents (for example "Files are identical").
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
#ifndef __UIMESSAGEBAR_H_
#define __UIMESSAGEBAR_H_

/***  HEADER FILES TO INCLUDE          ***/
#include <string>
#include <vector>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
typedef enum
{
    e_UIMsgLevel_Info=0,
    e_UIMsgLevel_Warning,
    e_UIMsgLevel_Error,
    e_UIMsgLevelMAX
} e_UIMsgLevelType;

struct UIMessage
{
    int MsgID;                          // Given back with button events
    e_UIMsgLevelType Level;
    std::string Primary;
    std::string Secondary;
    std::vector<std::string> Buttons;   // Button labels (index is returned)
};

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/

#endif   /* end of "#ifndef __UIMESSAGEBAR_H_" */
