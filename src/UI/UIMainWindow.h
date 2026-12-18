/*******************************************************************************
 * FILENAME:
 *    UIMainWindow.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the API for the main window.  The main window has the
 *    menu bar, tool bar, status bar and the tabs that hold the
 *    comparisons.
 *
 *    The UI sends events to the program by calling MW_Event() (which is
 *    provided by the program, not the UI).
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
#ifndef __UIMAINWINDOW_H_
#define __UIMAINWINDOW_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/UICommands.h"
#include <stdint.h>
#include <string>
#include <vector>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
struct UIMainWindow;
typedef struct UIMainWindow t_UIMainWindow;

/* Something that can be put in a tab (a file / folder / VC view) */
struct UITabContent;
typedef struct UITabContent t_UITabContent;

typedef enum
{
    e_UIMWEvent_Command=0,          // A menu item / tool bar / key pressed
    e_UIMWEvent_DynMenuToggled,     // An item in a dynamic menu toggled
    e_UIMWEvent_TabChanged,         // The current tab changed
    e_UIMWEvent_TabCloseRequest,    // The user clicked a tab's close button
    e_UIMWEvent_CloseRequest,       // The user wants to close the window
    e_UIMWEvent_FilesDropped,       // Files were dropped on the window
    e_UIMWEventMAX
} e_UIMWEventType;

struct UIMWEventCommand
{
    e_CmdType Cmd;
};

struct UIMWEventDynMenu
{
    e_DynMenuType Menu;
    int Index;
    bool Checked;
};

struct UIMWEventTab
{
    t_UITabContent *Content;    // NULL if there are no tabs
};

struct UIMWEventFiles
{
    const std::vector<std::string> *Paths;
};

union UIMWEventData
{
    struct UIMWEventCommand Cmd;
    struct UIMWEventDynMenu DynMenu;
    struct UIMWEventTab Tab;
    struct UIMWEventFiles Files;
};

struct UIMWEvent
{
    e_UIMWEventType EventType;
    uintptr_t ID;               // The ID given to UIMW_AllocMainWindow()
    t_UIMainWindow *Win;
    union UIMWEventData Info;
};

/* One entry in a dynamic menu */
struct UIDynMenuItem
{
    std::string Label;
    bool Checked;
    bool Enabled;
};

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
t_UIMainWindow *UIMW_AllocMainWindow(uintptr_t ID);
void UIMW_FreeMainWindow(t_UIMainWindow *Win);
void UIMW_Show(t_UIMainWindow *Win);
void UIMW_SetTitle(t_UIMainWindow *Win,const char *Title);
void UIMW_SetGeometry(t_UIMainWindow *Win,int Width,int Height,
        bool Maximized);
void UIMW_GetGeometry(t_UIMainWindow *Win,int &Width,int &Height,
        bool &Maximized);
void UIMW_SetFullscreen(t_UIMainWindow *Win,bool Fullscreen);
void UIMW_ShowToolbar(t_UIMainWindow *Win,bool Show);
void UIMW_ShowStatusbar(t_UIMainWindow *Win,bool Show);

void UIMW_EnableCmd(t_UIMainWindow *Win,e_CmdType Cmd,bool Enable);
void UIMW_CheckCmd(t_UIMainWindow *Win,e_CmdType Cmd,bool Checked);
void UIMW_ShowCmd(t_UIMainWindow *Win,e_CmdType Cmd,bool Show);
void UIMW_SetDynMenu(t_UIMainWindow *Win,e_DynMenuType Menu,
        const std::vector<struct UIDynMenuItem> &Items);

void UIMW_AddTab(t_UIMainWindow *Win,t_UITabContent *Content,
        const char *Label);
void UIMW_RemoveTab(t_UIMainWindow *Win,t_UITabContent *Content);
void UIMW_SetTabLabel(t_UIMainWindow *Win,t_UITabContent *Content,
        const char *Label,const char *ToolTip);
void UIMW_SetCurrentTab(t_UIMainWindow *Win,t_UITabContent *Content);
t_UITabContent *UIMW_GetCurrentTab(t_UIMainWindow *Win);
void UIMW_SwitchTab(t_UIMainWindow *Win,int Delta);

void UIMW_SetStatusText(t_UIMainWindow *Win,const char *Text);
void UIMW_SetBusy(t_UIMainWindow *Win,bool Busy);

/* Provided by the program (not the UI) */
bool MW_Event(const struct UIMWEvent *Event);

#endif   /* end of "#ifndef __UIMAINWINDOW_H_" */
