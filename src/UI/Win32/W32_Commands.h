/*******************************************************************************
 * FILENAME:
 *    W32_Commands.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the list of what each command looks like (its text, icon,
 *    and keyboard shortcuts) and what is in each menu and on the tool bar.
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
#ifndef __W32_COMMANDS_H_
#define __W32_COMMANDS_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/UICommands.h"
#include "UI/Win32/W32_Common.h"

/***  DEFINES                          ***/
#define W32CMD_NO_ICON          -1
#define W32CMD_MENU_BAR_COUNT   8       // The first menus are on the bar

/* Used with the MOD_xxx flags.  The key is a character instead of a virtual
   key code (where these are depends on the user's keyboard). */
#define W32CMD_KEY_IS_CHAR      0x8000

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
struct W32CmdInfo
{
    e_CmdType Cmd;
    const wchar_t *Text;
    const wchar_t *Help;        // For the status bar and tool tip (or NULL)
    const wchar_t *KeyName;     // The shortcut to show in the menu (or NULL)
    int Key;                    // 0 for none
    int KeyMods;                // MOD_xxx flags
    int ExtraKey;               // Another key that does the same thing
    int ExtraKeyMods;
    int Icon;                   // e_W32IconType or W32CMD_NO_ICON
    bool CanCheck;
};

typedef enum
{
    e_W32Menu_File=0,
    e_W32Menu_Edit,
    e_W32Menu_View,
    e_W32Menu_Changes,
    e_W32Menu_Comparison,
    e_W32Menu_VersionControl,
    e_W32Menu_Tabs,
    e_W32Menu_Help,
    e_W32Menu_TextFilters,
    e_W32Menu_FileFilters,
    e_W32Menu_FileStatus,
    e_W32Menu_VCStatus,
    e_W32MenuMAX
} e_W32MenuType;

typedef enum
{
    e_W32MenuItem_End=0,        // The end of the list
    e_W32MenuItem_Cmd,          // Value is an e_CmdType
    e_W32MenuItem_Separator,
    e_W32MenuItem_SubMenu,      // Value is an e_W32MenuType
    e_W32MenuItemMAX
} e_W32MenuItemType;

struct W32MenuItem
{
    e_W32MenuItemType Type;
    int Value;
};

struct W32Menu
{
    const wchar_t *Title;
    const struct W32MenuItem *Items;    // NULL if filled in by the program
};

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/
extern const struct W32Menu g_W32CmdMenus[e_W32MenuMAX];
extern const struct W32MenuItem g_W32CmdToolbar[];

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
const struct W32CmdInfo &W32Cmd_GetInfo(e_CmdType Cmd);
bool W32Cmd_FindKey(int Key,int Mods,e_CmdType &Cmd);

#endif   /* end of "#ifndef __W32_COMMANDS_H_" */
