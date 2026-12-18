/*******************************************************************************
 * FILENAME:
 *    UIDirDiffView.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the API for the folder comparison view.  The view shows
 *    one tree per folder being compared, side by side.  The trees have the
 *    same rows (an entry that is missing from a folder is shown as a
 *    place holder).  Expanding, collapsing, selection and scrolling are
 *    kept in step between the trees by the UI.
 *
 *    The UI sends events to the program by calling DDV_Event().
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
#ifndef __UIDIRDIFFVIEW_H_
#define __UIDIRDIFFVIEW_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "DirCompare/FileState.h"
#include "UI/UICommands.h"
#include "UI/UIMainWindow.h"
#include "UI/UIMessageBar.h"
#include <stdint.h>
#include <string>
#include <vector>

/***  DEFINES                          ***/
#define UIDDV_MAX_PANES             3

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
struct UIDirDiffView;
typedef struct UIDirDiffView t_UIDirDiffView;

struct UIDDVRow;
typedef struct UIDDVRow t_UIDDVRow;

typedef enum
{
    e_UIDDVRowKind_Entry=0,
    e_UIDDVRowKind_Empty,           // "(Empty)" place holder
    e_UIDDVRowKind_Error,           // An error message
    e_UIDDVRowKindMAX
} e_UIDDVRowKindType;

/* What to show in one pane of a row */
struct UIDDVCell
{
    std::string Text;
    e_FileStateType State;
    e_UIDDVRowKindType Kind;
    bool IsDir;
    bool IsLink;
    bool Marked;
    int64_t Size;           // -1 for none
    double MTime;           // 0 for none
    uint32_t Perms;         // 0 for none
};

typedef enum
{
    e_UIDDVEvent_RowActivated=0,    // A row was double clicked / Enter
    e_UIDDVEvent_SelectionChanged,
    e_UIDDVEvent_FocusChanged,
    e_UIDDVEvent_MessageButton,
    e_UIDDVEvent_PathChanged,       // The user picked a new folder
    e_UIDDVEvent_Command,           // A command from a context menu
    e_UIDDVEventMAX
} e_UIDDVEventType;

struct UIDDVEventMsg
{
    int MsgID;
    int Button;
};

union UIDDVEventData
{
    uintptr_t RowID;
    struct UIDDVEventMsg Msg;
    const char *Path;
    e_CmdType Cmd;
};

struct UIDDVEvent
{
    e_UIDDVEventType EventType;
    uintptr_t ID;           // The ID given to UIDDV_Alloc()
    t_UIDirDiffView *View;
    int Pane;
    union UIDDVEventData Info;
};

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
t_UIDirDiffView *UIDDV_Alloc(t_UIMainWindow *Win,uintptr_t ID);
void UIDDV_Free(t_UIDirDiffView *View);
t_UITabContent *UIDDV_GetTabContent(t_UIDirDiffView *View);
void UIDDV_SetNumPanes(t_UIDirDiffView *View,int Panes);
void UIDDV_SetPaneLabel(t_UIDirDiffView *View,int Pane,const char *Label);
void UIDDV_SetColumns(t_UIDirDiffView *View,bool Size,bool ModTime,
        bool Perms);
void UIDDV_ApplySettings(t_UIDirDiffView *View);

t_UIDDVRow *UIDDV_AddRow(t_UIDirDiffView *View,t_UIDDVRow *Parent,
        int Index,uintptr_t RowID);
void UIDDV_RemoveRow(t_UIDirDiffView *View,t_UIDDVRow *Row);
void UIDDV_ClearRows(t_UIDirDiffView *View);
void UIDDV_SetRowCell(t_UIDirDiffView *View,t_UIDDVRow *Row,int Pane,
        const struct UIDDVCell &Cell);
void UIDDV_ExpandRow(t_UIDirDiffView *View,t_UIDDVRow *Row,bool Expand);
void UIDDV_ExpandAll(t_UIDirDiffView *View,bool Expand);
void UIDDV_SetCurrentRow(t_UIDirDiffView *View,t_UIDDVRow *Row);
std::vector<uintptr_t> UIDDV_GetSelectedRows(t_UIDirDiffView *View);
uintptr_t UIDDV_GetCurrentRow(t_UIDirDiffView *View);
int UIDDV_GetFocusedPane(t_UIDirDiffView *View);
void UIDDV_FocusPane(t_UIDirDiffView *View,int Pane);
void UIDDV_MoveToChange(t_UIDirDiffView *View,int Direction);

void UIDDV_ShowMessage(t_UIDirDiffView *View,const struct UIMessage &Msg);
void UIDDV_ClearMessage(t_UIDirDiffView *View,int MsgID);
void UIDDV_StartFind(t_UIDirDiffView *View);

/* Provided by the program (not the UI) */
bool DDV_Event(const struct UIDDVEvent *Event);

#endif   /* end of "#ifndef __UIDIRDIFFVIEW_H_" */
