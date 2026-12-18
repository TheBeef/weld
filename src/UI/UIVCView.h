/*******************************************************************************
 * FILENAME:
 *    UIVCView.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the API for the version control view.  The view shows
 *    the files in a working copy along with their version control state,
 *    and has a console that shows the output of the version control
 *    commands.
 *
 *    The UI sends events to the program by calling VCV_Event().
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
#ifndef __UIVCVIEW_H_
#define __UIVCVIEW_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "DirCompare/FileState.h"
#include "UI/UICommands.h"
#include "UI/UIMainWindow.h"
#include "UI/UIMessageBar.h"
#include <stdint.h>
#include <string>
#include <vector>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
struct UIVCView;
typedef struct UIVCView t_UIVCView;

struct UIVCVRow;
typedef struct UIVCVRow t_UIVCVRow;

struct UIVCVRowInfo
{
    std::string Name;
    std::string Location;
    std::string Status;
    std::string Extra;
    e_FileStateType State;
    bool IsDir;
    bool IsPlaceholder;     // "(Empty)" / error row
};

typedef enum
{
    e_UIVCVConsole_Command=0,   // The command that is being run
    e_UIVCVConsole_Output,      // Normal output
    e_UIVCVConsole_Error,       // Error output
    e_UIVCVConsoleMAX
} e_UIVCVConsoleType;

typedef enum
{
    e_UIVCVEvent_RowActivated=0,
    e_UIVCVEvent_SelectionChanged,
    e_UIVCVEvent_LocationChanged,   // The user picked a new folder
    e_UIVCVEvent_VCChanged,         // The user picked a different VC
    e_UIVCVEvent_MessageButton,
    e_UIVCVEvent_Command,           // A command from a context menu
    e_UIVCVEventMAX
} e_UIVCVEventType;

struct UIVCVEventMsg
{
    int MsgID;
    int Button;
};

union UIVCVEventData
{
    uintptr_t RowID;
    const char *Text;
    struct UIVCVEventMsg Msg;
    e_CmdType Cmd;
};

struct UIVCVEvent
{
    e_UIVCVEventType EventType;
    uintptr_t ID;           // The ID given to UIVCV_Alloc()
    t_UIVCView *View;
    union UIVCVEventData Info;
};

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
t_UIVCView *UIVCV_Alloc(t_UIMainWindow *Win,uintptr_t ID);
void UIVCV_Free(t_UIVCView *View);
t_UITabContent *UIVCV_GetTabContent(t_UIVCView *View);
void UIVCV_SetLocation(t_UIVCView *View,const char *Location);
void UIVCV_SetVCList(t_UIVCView *View,const std::vector<std::string> &Names,
        int Current);
void UIVCV_ShowConsole(t_UIVCView *View,bool Show);
void UIVCV_AddConsoleText(t_UIVCView *View,e_UIVCVConsoleType Type,
        const std::string &Text);

t_UIVCVRow *UIVCV_AddRow(t_UIVCView *View,t_UIVCVRow *Parent,
        uintptr_t RowID);
void UIVCV_SetRow(t_UIVCView *View,t_UIVCVRow *Row,
        const struct UIVCVRowInfo &Info);
void UIVCV_ClearRows(t_UIVCView *View);
void UIVCV_ExpandRow(t_UIVCView *View,t_UIVCVRow *Row,bool Expand);
void UIVCV_SetCurrentRow(t_UIVCView *View,t_UIVCVRow *Row);
std::vector<uintptr_t> UIVCV_GetSelectedRows(t_UIVCView *View);
uintptr_t UIVCV_GetCurrentRow(t_UIVCView *View);
void UIVCV_MoveToChange(t_UIVCView *View,int Direction);

void UIVCV_ShowMessage(t_UIVCView *View,const struct UIMessage &Msg);
void UIVCV_ClearMessage(t_UIVCView *View,int MsgID);

/* Provided by the program (not the UI) */
bool VCV_Event(const struct UIVCVEvent *Event);

#endif   /* end of "#ifndef __UIVCVIEW_H_" */
