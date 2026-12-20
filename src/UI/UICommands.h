/*******************************************************************************
 * FILENAME:
 *    UICommands.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the list of commands (menu items / tool bar buttons /
 *    keyboard shortcuts) that the UI can send to the program.  The UI
 *    decides how they are shown; the program decides what they do.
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
#ifndef __UICOMMANDS_H_
#define __UICOMMANDS_H_

/***  HEADER FILES TO INCLUDE          ***/

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
typedef enum
{
    /* File */
    e_Cmd_NewComparison=0,
    e_Cmd_Save,
    e_Cmd_SaveAs,
    e_Cmd_SaveAll,
    e_Cmd_Revert,
    e_Cmd_OpenExternal,
    e_Cmd_FormatAsPatch,
    e_Cmd_CloseTab,
    e_Cmd_Quit,

    /* Edit */
    e_Cmd_Undo,
    e_Cmd_Redo,
    e_Cmd_Cut,
    e_Cmd_Copy,
    e_Cmd_Paste,
    e_Cmd_SelectAll,
    e_Cmd_Find,
    e_Cmd_FindNext,
    e_Cmd_FindPrevious,
    e_Cmd_Replace,
    e_Cmd_GoToLine,
    e_Cmd_Preferences,

    /* View */
    e_Cmd_ShowToolbar,
    e_Cmd_ShowStatusbar,
    e_Cmd_Fullscreen,
    e_Cmd_ShowOverviewMap,
    e_Cmd_ShowLineNumbers,
    e_Cmd_ShowWhitespace,
    e_Cmd_HighlightCurrentLine,
    e_Cmd_WrapLines,
    e_Cmd_LockScrolling,
    e_Cmd_ZoomIn,
    e_Cmd_ZoomOut,
    e_Cmd_ZoomReset,
    e_Cmd_IgnoreBlankLines,
    e_Cmd_FolderShowSame,
    e_Cmd_FolderShowNew,
    e_Cmd_FolderShowNewLeft,
    e_Cmd_FolderShowNewMiddle,
    e_Cmd_FolderShowNewRight,
    e_Cmd_FolderShowModified,
    e_Cmd_FolderIgnoreCase,
    e_Cmd_VCShowModified,
    e_Cmd_VCShowNormal,
    e_Cmd_VCShowUnversioned,
    e_Cmd_VCShowIgnored,
    e_Cmd_VCFlatten,
    e_Cmd_VCConsole,

    /* Changes (file comparison) */
    e_Cmd_PrevChange,
    e_Cmd_NextChange,
    e_Cmd_PrevConflict,
    e_Cmd_NextConflict,
    e_Cmd_PushLeft,
    e_Cmd_PushRight,
    e_Cmd_PullLeft,
    e_Cmd_PullRight,
    e_Cmd_CopyLeftUp,
    e_Cmd_CopyLeftDown,
    e_Cmd_CopyRightUp,
    e_Cmd_CopyRightDown,
    e_Cmd_DeleteChange,
    e_Cmd_MergeAllLeft,
    e_Cmd_MergeAllRight,
    e_Cmd_MergeAll,
    e_Cmd_PrevPane,
    e_Cmd_NextPane,
    e_Cmd_SwapPanes,
    e_Cmd_EqualPaneWidths,
    e_Cmd_AddSyncPoint,
    e_Cmd_ClearSyncPoints,
    e_Cmd_CopyFullPath,
    e_Cmd_OpenFolder,

    /* Comparison */
    e_Cmd_Refresh,
    e_Cmd_Stop,
    e_Cmd_FolderCompare,
    e_Cmd_FolderMark,
    e_Cmd_FolderCompareMarked,
    e_Cmd_FolderCopyLeft,
    e_Cmd_FolderCopyRight,
    e_Cmd_FolderRename,
    e_Cmd_FolderDelete,
    e_Cmd_FolderExpandAll,
    e_Cmd_FolderCollapseAll,

    /* Version control */
    e_Cmd_VCCompare,
    e_Cmd_VCCommit,
    e_Cmd_VCUpdate,
    e_Cmd_VCPush,
    e_Cmd_VCAdd,
    e_Cmd_VCRemove,
    e_Cmd_VCRevert,
    e_Cmd_VCResolve,
    e_Cmd_VCUnstage,

    /* Tabs */
    e_Cmd_PrevTab,
    e_Cmd_NextTab,

    /* Help */
    e_Cmd_NewVersionCheck,
    e_Cmd_About,

    e_CmdMAX
} e_CmdType;

/* Menus that the program fills in at run time */
typedef enum
{
    e_DynMenu_TextFilters=0,
    e_DynMenu_FileFilters,
    e_DynMenuMAX
} e_DynMenuType;

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/

#endif   /* end of "#ifndef __UICOMMANDS_H_" */
