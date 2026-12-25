/*******************************************************************************
 * FILENAME:
 *    W32_Commands.cpp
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

/*** HEADER FILES TO INCLUDE  ***/
#include "UI/Win32/W32_Commands.h"
#include "UI/Win32/W32_Icons.h"

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/
static bool IsKey(int CmdKey,int CmdMods,int Key,int Mods);

/*** VARIABLE DEFINITIONS     ***/
/* Must be in the same order as e_CmdType */
static const struct W32CmdInfo m_Commands[e_CmdMAX]=
{
    {e_Cmd_NewComparison,L"&New Comparison...",L"Start a new comparison",
            L"Ctrl+N",'N',MOD_CONTROL,0,0,e_W32Icon_PageAdd,false},
    {e_Cmd_Save,L"&Save",L"Save the current file",L"Ctrl+S",'S',MOD_CONTROL,
            0,0,e_W32Icon_Disk,false},
    {e_Cmd_SaveAs,L"Save &As...",
            L"Save the current file with a different name",L"Ctrl+Shift+S",
            'S',MOD_CONTROL|MOD_SHIFT,0,0,e_W32Icon_PageSave,false},
    {e_Cmd_SaveAll,L"Save A&ll",L"Save all files in the current comparison",
            L"Ctrl+Shift+L",'L',MOD_CONTROL|MOD_SHIFT,0,0,
            e_W32Icon_DiskMultiple,false},
    {e_Cmd_Revert,L"&Revert Files...",L"Revert files to their saved versions",
            NULL,0,0,0,0,e_W32Icon_ArrowRotateAnticlockwise,false},
    {e_Cmd_OpenExternal,L"&Open Externally",
            L"Open the file in an external editor",L"Ctrl+Shift+O",
            'O',MOD_CONTROL|MOD_SHIFT,0,0,e_W32Icon_PageEdit,false},
    {e_Cmd_FormatAsPatch,L"Format as &Patch...",
            L"Create a patch from the differences",NULL,0,0,0,0,
            e_W32Icon_PageWhiteCode,false},
    {e_Cmd_CloseTab,L"&Close",L"Close the current comparison",L"Ctrl+W",
            'W',MOD_CONTROL,0,0,e_W32Icon_Cross,false},
    {e_Cmd_Quit,L"&Quit",L"Quit the program",L"Ctrl+Q",'Q',MOD_CONTROL,0,0,
            e_W32Icon_DoorOut,false},
    {e_Cmd_Undo,L"&Undo",L"Undo the last action",L"Ctrl+Z",'Z',MOD_CONTROL,
            0,0,e_W32Icon_ArrowUndo,false},
    {e_Cmd_Redo,L"&Redo",L"Redo the last undone action",L"Ctrl+Shift+Z",
            'Z',MOD_CONTROL|MOD_SHIFT,0,0,e_W32Icon_ArrowRedo,false},
    {e_Cmd_Cut,L"Cu&t",NULL,L"Ctrl+X",'X',MOD_CONTROL,0,0,e_W32Icon_Cut,
            false},
    {e_Cmd_Copy,L"&Copy",NULL,L"Ctrl+C",'C',MOD_CONTROL,0,0,
            e_W32Icon_PageCopy,false},
    {e_Cmd_Paste,L"&Paste",NULL,L"Ctrl+V",'V',MOD_CONTROL,0,0,
            e_W32Icon_PagePaste,false},
    {e_Cmd_SelectAll,L"Select &All",NULL,L"Ctrl+A",'A',MOD_CONTROL,0,0,
            W32CMD_NO_ICON,false},
    {e_Cmd_Find,L"&Find...",L"Search for text",L"Ctrl+F",'F',MOD_CONTROL,0,0,
            e_W32Icon_Find,false},
    {e_Cmd_FindNext,L"Find Ne&xt",L"Search forwards for the same text",
            L"Ctrl+G",'G',MOD_CONTROL,VK_F3,0,W32CMD_NO_ICON,false},
    {e_Cmd_FindPrevious,L"Find Pre&vious",
            L"Search backwards for the same text",L"Ctrl+Shift+G",
            'G',MOD_CONTROL|MOD_SHIFT,VK_F3,MOD_SHIFT,W32CMD_NO_ICON,false},
    {e_Cmd_Replace,L"&Replace...",L"Find and replace text",L"Ctrl+H",
            'H',MOD_CONTROL,0,0,e_W32Icon_TextReplace,false},
    {e_Cmd_GoToLine,L"&Go to Line...",L"Go to a specific line",L"Ctrl+I",
            'I',MOD_CONTROL,0,0,e_W32Icon_TextListNumbers,false},
    {e_Cmd_Preferences,L"Pr&eferences...",L"Configure the program",L"Ctrl+,",
            L',',MOD_CONTROL|W32CMD_KEY_IS_CHAR,0,0,e_W32Icon_Cog,false},
    {e_Cmd_ShowToolbar,L"&Toolbar",NULL,NULL,0,0,0,0,W32CMD_NO_ICON,true},
    {e_Cmd_ShowStatusbar,L"&Statusbar",NULL,NULL,0,0,0,0,W32CMD_NO_ICON,true},
    {e_Cmd_Fullscreen,L"&Fullscreen",NULL,L"F11",VK_F11,0,0,0,
            e_W32Icon_ArrowOut,true},
    {e_Cmd_ShowOverviewMap,L"&Overview Map",NULL,L"F9",VK_F9,0,0,0,
            W32CMD_NO_ICON,true},
    {e_Cmd_ShowLineNumbers,L"Show &Line Numbers",NULL,NULL,0,0,0,0,
            W32CMD_NO_ICON,true},
    {e_Cmd_ShowWhitespace,L"Show &Whitespace",NULL,NULL,0,0,0,0,
            W32CMD_NO_ICON,true},
    {e_Cmd_HighlightCurrentLine,L"&Highlight Current Line",NULL,NULL,0,0,0,0,
            W32CMD_NO_ICON,true},
    {e_Cmd_WrapLines,L"Text W&rapping",NULL,NULL,0,0,0,0,W32CMD_NO_ICON,true},
    {e_Cmd_LockScrolling,L"Lock S&crolling",NULL,NULL,0,0,0,0,W32CMD_NO_ICON,
            true},
    {e_Cmd_ZoomIn,L"Zoom &In",NULL,L"Ctrl++",
            L'+',MOD_CONTROL|W32CMD_KEY_IS_CHAR,
            L'=',MOD_CONTROL|W32CMD_KEY_IS_CHAR,e_W32Icon_ZoomIn,false},
    {e_Cmd_ZoomOut,L"Zoom &Out",NULL,L"Ctrl+-",
            L'-',MOD_CONTROL|W32CMD_KEY_IS_CHAR,0,0,e_W32Icon_ZoomOut,false},
    {e_Cmd_ZoomReset,L"&Reset Zoom",NULL,L"Ctrl+0",'0',MOD_CONTROL,0,0,
            e_W32Icon_Zoom,false},
    {e_Cmd_IgnoreBlankLines,L"Ignore &Blank Lines",NULL,NULL,0,0,0,0,
            W32CMD_NO_ICON,true},
    {e_Cmd_FolderShowSame,L"&Same",NULL,NULL,0,0,0,0,W32CMD_NO_ICON,true},
    {e_Cmd_FolderShowNew,L"&New",NULL,NULL,0,0,0,0,W32CMD_NO_ICON,true},
    {e_Cmd_FolderShowNewLeft,L"New on &Left",
            L"Show new files that are in the left folder",NULL,0,0,0,0,
            W32CMD_NO_ICON,true},
    {e_Cmd_FolderShowNewMiddle,L"New in M&iddle",
            L"Show new files that are in the middle folder",NULL,0,0,0,0,
            W32CMD_NO_ICON,true},
    {e_Cmd_FolderShowNewRight,L"New on &Right",
            L"Show new files that are in the right folder",NULL,0,0,0,0,
            W32CMD_NO_ICON,true},
    {e_Cmd_FolderShowModified,L"&Modified",NULL,NULL,0,0,0,0,W32CMD_NO_ICON,
            true},
    {e_Cmd_FolderIgnoreCase,L"Ignore Filename &Case",NULL,NULL,0,0,0,0,
            W32CMD_NO_ICON,true},
    {e_Cmd_VCShowModified,L"&Modified",NULL,NULL,0,0,0,0,W32CMD_NO_ICON,true},
    {e_Cmd_VCShowNormal,L"&Normal",NULL,NULL,0,0,0,0,W32CMD_NO_ICON,true},
    {e_Cmd_VCShowUnversioned,L"&Unversioned",NULL,NULL,0,0,0,0,W32CMD_NO_ICON,
            true},
    {e_Cmd_VCShowIgnored,L"&Ignored",NULL,NULL,0,0,0,0,W32CMD_NO_ICON,true},
    {e_Cmd_VCFlatten,L"&Flatten Folders",NULL,NULL,0,0,0,0,W32CMD_NO_ICON,
            true},
    {e_Cmd_VCConsole,L"Version Control &Console",NULL,NULL,0,0,0,0,
            W32CMD_NO_ICON,true},
    {e_Cmd_PrevChange,L"&Previous Change",L"Go to the previous change",
            L"Alt+Up",VK_UP,MOD_ALT,'E',MOD_CONTROL,e_W32Icon_ArrowUp,false},
    {e_Cmd_NextChange,L"&Next Change",L"Go to the next change",L"Alt+Down",
            VK_DOWN,MOD_ALT,'D',MOD_CONTROL,e_W32Icon_ArrowDown,false},
    {e_Cmd_PrevConflict,L"Previous Con&flict",L"Go to the previous conflict",
            L"Ctrl+J",'J',MOD_CONTROL,0,0,e_W32Icon_ErrorGo,false},
    {e_Cmd_NextConflict,L"Next Conf&lict",L"Go to the next conflict",
            L"Ctrl+K",'K',MOD_CONTROL,0,0,W32CMD_NO_ICON,false},
    {e_Cmd_PushLeft,L"Push to &Left",L"Push current change to the left",
            L"Alt+Left",VK_LEFT,MOD_ALT,0,0,e_W32Icon_ArrowLeft,false},
    {e_Cmd_PushRight,L"Push to &Right",L"Push current change to the right",
            L"Alt+Right",VK_RIGHT,MOD_ALT,0,0,e_W32Icon_ArrowRight,false},
    {e_Cmd_PullLeft,L"Pull from L&eft",L"Pull change from the left",
            L"Alt+Shift+Right",VK_RIGHT,MOD_ALT|MOD_SHIFT,0,0,W32CMD_NO_ICON,
            false},
    {e_Cmd_PullRight,L"Pull from Ri&ght",L"Pull change from the right",
            L"Alt+Shift+Left",VK_LEFT,MOD_ALT|MOD_SHIFT,0,0,W32CMD_NO_ICON,
            false},
    {e_Cmd_CopyLeftUp,L"Copy Above Left",L"Copy change above the left chunk",
            L"Alt+[",L'[',MOD_ALT|W32CMD_KEY_IS_CHAR,0,0,W32CMD_NO_ICON,
            false},
    {e_Cmd_CopyLeftDown,L"Copy Below Left",
            L"Copy change below the left chunk",L"Alt+;",
            L';',MOD_ALT|W32CMD_KEY_IS_CHAR,0,0,W32CMD_NO_ICON,false},
    {e_Cmd_CopyRightUp,L"Copy Above Right",
            L"Copy change above the right chunk",L"Alt+]",
            L']',MOD_ALT|W32CMD_KEY_IS_CHAR,0,0,W32CMD_NO_ICON,false},
    {e_Cmd_CopyRightDown,L"Copy Below Right",
            L"Copy change below the right chunk",L"Alt+'",
            L'\'',MOD_ALT|W32CMD_KEY_IS_CHAR,0,0,W32CMD_NO_ICON,false},
    {e_Cmd_DeleteChange,L"&Delete Change",L"Delete change",L"Alt+Del",
            VK_DELETE,MOD_ALT,0,0,e_W32Icon_Delete,false},
    {e_Cmd_MergeAllLeft,L"Merge All from Lef&t",
            L"Merge all non-conflicting changes from the left",NULL,0,0,0,0,
            W32CMD_NO_ICON,false},
    {e_Cmd_MergeAllRight,L"Merge All from Righ&t",
            L"Merge all non-conflicting changes from the right",NULL,0,0,0,0,
            W32CMD_NO_ICON,false},
    {e_Cmd_MergeAll,L"&Merge All",
            L"Merge all non-conflicting changes from left and right panes",
            NULL,0,0,0,0,e_W32Icon_ArrowJoin,false},
    {e_Cmd_PrevPane,L"Previous Pane",
            L"Move keyboard focus to the previous pane",L"Alt+PgUp",
            VK_PRIOR,MOD_ALT,0,0,W32CMD_NO_ICON,false},
    {e_Cmd_NextPane,L"Next Pane",L"Move keyboard focus to the next pane",
            L"Alt+PgDown",VK_NEXT,MOD_ALT,0,0,W32CMD_NO_ICON,false},
    {e_Cmd_SwapPanes,L"S&wap Panes",L"Swap the left and right panes",
            L"Alt+\\",L'\\',MOD_ALT|W32CMD_KEY_IS_CHAR,0,0,
            e_W32Icon_ArrowSwitch,false},
    {e_Cmd_EqualPaneWidths,L"&Equal Pane Widths",
            L"Move the dividers back so the panes are the same width "
                    L"(or double click a divider)",L"Ctrl+Shift+E",
            'E',MOD_CONTROL|MOD_SHIFT,0,0,e_W32Icon_ApplicationTileHorizontal,
            false},
    {e_Cmd_AddSyncPoint,L"Add S&ynchronization Point",
            L"Line up the cursor lines of all panes",NULL,0,0,0,0,
            e_W32Icon_LinkAdd,false},
    {e_Cmd_ClearSyncPoints,L"Clear Synchronization Points",NULL,NULL,0,0,0,0,
            e_W32Icon_LinkBreak,false},
    {e_Cmd_CopyFullPath,L"Copy Full Path",NULL,NULL,0,0,0,0,
            e_W32Icon_PageLink,false},
    {e_Cmd_OpenFolder,L"Open Containing Folder",NULL,NULL,0,0,0,0,
            e_W32Icon_FolderGo,false},
    {e_Cmd_Refresh,L"&Refresh",L"Refresh the comparison",L"Ctrl+R",
            'R',MOD_CONTROL,VK_F5,0,e_W32Icon_ArrowRefresh,false},
    {e_Cmd_Stop,L"&Stop",L"Stop the current action",L"Esc",VK_ESCAPE,0,0,0,
            e_W32Icon_Stop,false},
    {e_Cmd_FolderCompare,L"&Compare",L"Compare selected files",NULL,0,0,0,0,
            e_W32Icon_PageWhiteCopy,false},
    {e_Cmd_FolderMark,L"&Mark for Comparison",
            L"Mark the selected item to compare with another",NULL,0,0,0,0,
            e_W32Icon_TagBlueAdd,false},
    {e_Cmd_FolderCompareMarked,L"Compare with Mar&ked",
            L"Compare the selected item with the marked one",NULL,0,0,0,0,
            e_W32Icon_TagBlue,false},
    {e_Cmd_FolderCopyLeft,L"Copy to &Left",L"Copy to the left folder",NULL,
            0,0,0,0,e_W32Icon_ArrowLeft,false},
    {e_Cmd_FolderCopyRight,L"Copy to &Right",L"Copy to the right folder",NULL,
            0,0,0,0,e_W32Icon_ArrowRight,false},
    {e_Cmd_FolderRename,L"Re&name...",L"Rename the selected item",L"F2",
            VK_F2,0,0,0,e_W32Icon_PageEdit,false},
    {e_Cmd_FolderDelete,L"&Delete",L"Delete the selected items",NULL,0,0,0,0,
            e_W32Icon_Delete,false},
    {e_Cmd_FolderExpandAll,L"&Expand All",L"Expand all folders",NULL,0,0,0,0,
            e_W32Icon_BulletTogglePlus,false},
    {e_Cmd_FolderCollapseAll,L"C&ollapse All",L"Collapse all folders",NULL,
            0,0,0,0,e_W32Icon_BulletToggleMinus,false},
    {e_Cmd_VCCompare,L"&Compare",
            L"Compare selected files with the repository",NULL,0,0,0,0,
            e_W32Icon_PageWhiteCopy,false},
    {e_Cmd_VCCommit,L"Co&mmit...",L"Commit changes to version control",
            L"Ctrl+M",'M',MOD_CONTROL,0,0,e_W32Icon_DatabaseSave,false},
    {e_Cmd_VCUpdate,L"&Update",L"Update working copy from version control",
            NULL,0,0,0,0,e_W32Icon_DatabaseRefresh,false},
    {e_Cmd_VCPush,L"&Push",L"Push local changes to remote",NULL,0,0,0,0,
            e_W32Icon_DatabaseGo,false},
    {e_Cmd_VCAdd,L"&Add",L"Add to version control",NULL,0,0,0,0,e_W32Icon_Add,
            false},
    {e_Cmd_VCRemove,L"&Remove",L"Remove from version control",NULL,0,0,0,0,
            e_W32Icon_PageWhiteDelete,false},
    {e_Cmd_VCRevert,L"Re&vert",L"Revert working copy to original state",NULL,
            0,0,0,0,e_W32Icon_ArrowRotateAnticlockwise,false},
    {e_Cmd_VCResolve,L"Mark as Re&solved",
            L"Mark as resolved in version control",NULL,0,0,0,0,
            e_W32Icon_Tick,false},
    {e_Cmd_VCUnstage,L"U&nstage",L"Remove from the staging area",NULL,0,0,0,0,
            W32CMD_NO_ICON,false},
    {e_Cmd_PrevTab,L"&Previous Tab",NULL,L"Ctrl+PgUp",VK_PRIOR,MOD_CONTROL,
            0,0,e_W32Icon_ResultsetPrevious,false},
    {e_Cmd_NextTab,L"&Next Tab",NULL,L"Ctrl+PgDown",VK_NEXT,MOD_CONTROL,0,0,
            e_W32Icon_ResultsetNext,false},
    {e_Cmd_NewVersionCheck,L"&Check for New Version...",NULL,NULL,0,0,0,0,
            W32CMD_NO_ICON,false},
    {e_Cmd_About,L"&About Weld",NULL,NULL,0,0,0,0,e_W32Icon_Information,
            false},
};

static const struct W32MenuItem m_Items_File[]=
{
    {e_W32MenuItem_Cmd,e_Cmd_NewComparison},
    {e_W32MenuItem_Separator,0},
    {e_W32MenuItem_Cmd,e_Cmd_Save},
    {e_W32MenuItem_Cmd,e_Cmd_SaveAs},
    {e_W32MenuItem_Cmd,e_Cmd_SaveAll},
    {e_W32MenuItem_Separator,0},
    {e_W32MenuItem_Cmd,e_Cmd_Revert},
    {e_W32MenuItem_Cmd,e_Cmd_OpenExternal},
    {e_W32MenuItem_Cmd,e_Cmd_FormatAsPatch},
    {e_W32MenuItem_Separator,0},
    {e_W32MenuItem_Cmd,e_Cmd_CloseTab},
    {e_W32MenuItem_Cmd,e_Cmd_Quit},
    {e_W32MenuItem_End,0}
};

static const struct W32MenuItem m_Items_Edit[]=
{
    {e_W32MenuItem_Cmd,e_Cmd_Undo},
    {e_W32MenuItem_Cmd,e_Cmd_Redo},
    {e_W32MenuItem_Separator,0},
    {e_W32MenuItem_Cmd,e_Cmd_Cut},
    {e_W32MenuItem_Cmd,e_Cmd_Copy},
    {e_W32MenuItem_Cmd,e_Cmd_Paste},
    {e_W32MenuItem_Cmd,e_Cmd_SelectAll},
    {e_W32MenuItem_Separator,0},
    {e_W32MenuItem_Cmd,e_Cmd_Find},
    {e_W32MenuItem_Cmd,e_Cmd_FindNext},
    {e_W32MenuItem_Cmd,e_Cmd_FindPrevious},
    {e_W32MenuItem_Cmd,e_Cmd_Replace},
    {e_W32MenuItem_Cmd,e_Cmd_GoToLine},
    {e_W32MenuItem_Separator,0},
    {e_W32MenuItem_Cmd,e_Cmd_Preferences},
    {e_W32MenuItem_End,0}
};

static const struct W32MenuItem m_Items_View[]=
{
    {e_W32MenuItem_Cmd,e_Cmd_ShowToolbar},
    {e_W32MenuItem_Cmd,e_Cmd_ShowStatusbar},
    {e_W32MenuItem_Cmd,e_Cmd_Fullscreen},
    {e_W32MenuItem_Separator,0},
    {e_W32MenuItem_Cmd,e_Cmd_ShowOverviewMap},
    {e_W32MenuItem_Cmd,e_Cmd_ShowLineNumbers},
    {e_W32MenuItem_Cmd,e_Cmd_ShowWhitespace},
    {e_W32MenuItem_Cmd,e_Cmd_HighlightCurrentLine},
    {e_W32MenuItem_Cmd,e_Cmd_WrapLines},
    {e_W32MenuItem_Cmd,e_Cmd_LockScrolling},
    {e_W32MenuItem_Cmd,e_Cmd_EqualPaneWidths},
    {e_W32MenuItem_Separator,0},
    {e_W32MenuItem_Cmd,e_Cmd_ZoomIn},
    {e_W32MenuItem_Cmd,e_Cmd_ZoomOut},
    {e_W32MenuItem_Cmd,e_Cmd_ZoomReset},
    {e_W32MenuItem_Separator,0},
    {e_W32MenuItem_Cmd,e_Cmd_IgnoreBlankLines},
    {e_W32MenuItem_SubMenu,e_W32Menu_TextFilters},
    {e_W32MenuItem_SubMenu,e_W32Menu_FileFilters},
    {e_W32MenuItem_SubMenu,e_W32Menu_FileStatus},
    {e_W32MenuItem_Cmd,e_Cmd_FolderIgnoreCase},
    {e_W32MenuItem_Separator,0},
    {e_W32MenuItem_SubMenu,e_W32Menu_VCStatus},
    {e_W32MenuItem_Cmd,e_Cmd_VCFlatten},
    {e_W32MenuItem_Cmd,e_Cmd_VCConsole},
    {e_W32MenuItem_End,0}
};

static const struct W32MenuItem m_Items_Changes[]=
{
    {e_W32MenuItem_Cmd,e_Cmd_PrevChange},
    {e_W32MenuItem_Cmd,e_Cmd_NextChange},
    {e_W32MenuItem_Cmd,e_Cmd_PrevConflict},
    {e_W32MenuItem_Cmd,e_Cmd_NextConflict},
    {e_W32MenuItem_Separator,0},
    {e_W32MenuItem_Cmd,e_Cmd_PushLeft},
    {e_W32MenuItem_Cmd,e_Cmd_PushRight},
    {e_W32MenuItem_Cmd,e_Cmd_PullLeft},
    {e_W32MenuItem_Cmd,e_Cmd_PullRight},
    {e_W32MenuItem_Separator,0},
    {e_W32MenuItem_Cmd,e_Cmd_CopyLeftUp},
    {e_W32MenuItem_Cmd,e_Cmd_CopyLeftDown},
    {e_W32MenuItem_Cmd,e_Cmd_CopyRightUp},
    {e_W32MenuItem_Cmd,e_Cmd_CopyRightDown},
    {e_W32MenuItem_Cmd,e_Cmd_DeleteChange},
    {e_W32MenuItem_Separator,0},
    {e_W32MenuItem_Cmd,e_Cmd_MergeAllLeft},
    {e_W32MenuItem_Cmd,e_Cmd_MergeAllRight},
    {e_W32MenuItem_Cmd,e_Cmd_MergeAll},
    {e_W32MenuItem_Separator,0},
    {e_W32MenuItem_Cmd,e_Cmd_PrevPane},
    {e_W32MenuItem_Cmd,e_Cmd_NextPane},
    {e_W32MenuItem_Cmd,e_Cmd_SwapPanes},
    {e_W32MenuItem_Separator,0},
    {e_W32MenuItem_Cmd,e_Cmd_AddSyncPoint},
    {e_W32MenuItem_Cmd,e_Cmd_ClearSyncPoints},
    {e_W32MenuItem_Separator,0},
    {e_W32MenuItem_Cmd,e_Cmd_CopyFullPath},
    {e_W32MenuItem_Cmd,e_Cmd_OpenFolder},
    {e_W32MenuItem_End,0}
};

static const struct W32MenuItem m_Items_Comparison[]=
{
    {e_W32MenuItem_Cmd,e_Cmd_Refresh},
    {e_W32MenuItem_Cmd,e_Cmd_Stop},
    {e_W32MenuItem_Separator,0},
    {e_W32MenuItem_Cmd,e_Cmd_FolderCompare},
    {e_W32MenuItem_Cmd,e_Cmd_FolderMark},
    {e_W32MenuItem_Cmd,e_Cmd_FolderCompareMarked},
    {e_W32MenuItem_Separator,0},
    {e_W32MenuItem_Cmd,e_Cmd_FolderCopyLeft},
    {e_W32MenuItem_Cmd,e_Cmd_FolderCopyRight},
    {e_W32MenuItem_Cmd,e_Cmd_FolderRename},
    {e_W32MenuItem_Cmd,e_Cmd_FolderDelete},
    {e_W32MenuItem_Separator,0},
    {e_W32MenuItem_Cmd,e_Cmd_FolderExpandAll},
    {e_W32MenuItem_Cmd,e_Cmd_FolderCollapseAll},
    {e_W32MenuItem_End,0}
};

static const struct W32MenuItem m_Items_VersionControl[]=
{
    {e_W32MenuItem_Cmd,e_Cmd_VCCompare},
    {e_W32MenuItem_Separator,0},
    {e_W32MenuItem_Cmd,e_Cmd_VCCommit},
    {e_W32MenuItem_Cmd,e_Cmd_VCUpdate},
    {e_W32MenuItem_Cmd,e_Cmd_VCPush},
    {e_W32MenuItem_Separator,0},
    {e_W32MenuItem_Cmd,e_Cmd_VCAdd},
    {e_W32MenuItem_Cmd,e_Cmd_VCRemove},
    {e_W32MenuItem_Cmd,e_Cmd_VCRevert},
    {e_W32MenuItem_Cmd,e_Cmd_VCResolve},
    {e_W32MenuItem_Cmd,e_Cmd_VCUnstage},
    {e_W32MenuItem_End,0}
};

static const struct W32MenuItem m_Items_Tabs[]=
{
    {e_W32MenuItem_Cmd,e_Cmd_PrevTab},
    {e_W32MenuItem_Cmd,e_Cmd_NextTab},
    {e_W32MenuItem_Separator,0},
    {e_W32MenuItem_Cmd,e_Cmd_CloseTab},
    {e_W32MenuItem_End,0}
};

static const struct W32MenuItem m_Items_Help[]=
{
    {e_W32MenuItem_Cmd,e_Cmd_NewVersionCheck},
    {e_W32MenuItem_Separator,0},
    {e_W32MenuItem_Cmd,e_Cmd_About},
    {e_W32MenuItem_End,0}
};

static const struct W32MenuItem m_Items_FileStatus[]=
{
    {e_W32MenuItem_Cmd,e_Cmd_FolderShowSame},
    {e_W32MenuItem_Cmd,e_Cmd_FolderShowNew},
    {e_W32MenuItem_Cmd,e_Cmd_FolderShowModified},
    {e_W32MenuItem_Separator,0},
    {e_W32MenuItem_Cmd,e_Cmd_FolderShowNewLeft},
    {e_W32MenuItem_Cmd,e_Cmd_FolderShowNewMiddle},
    {e_W32MenuItem_Cmd,e_Cmd_FolderShowNewRight},
    {e_W32MenuItem_End,0}
};

static const struct W32MenuItem m_Items_VCStatus[]=
{
    {e_W32MenuItem_Cmd,e_Cmd_VCShowModified},
    {e_W32MenuItem_Cmd,e_Cmd_VCShowNormal},
    {e_W32MenuItem_Cmd,e_Cmd_VCShowUnversioned},
    {e_W32MenuItem_Cmd,e_Cmd_VCShowIgnored},
    {e_W32MenuItem_End,0}
};

/* Must be in the same order as e_W32MenuType */
const struct W32Menu g_W32CmdMenus[e_W32MenuMAX]=
{
    {L"&File",m_Items_File},
    {L"&Edit",m_Items_Edit},
    {L"&View",m_Items_View},
    {L"&Changes",m_Items_Changes},
    {L"C&omparison",m_Items_Comparison},
    {L"Version Con&trol",m_Items_VersionControl},
    {L"T&abs",m_Items_Tabs},
    {L"&Help",m_Items_Help},
    {L"&Text Filters",NULL},
    {L"File Fi&lters",NULL},
    {L"File &Status",m_Items_FileStatus},
    {L"&Version Status",m_Items_VCStatus},
};

const struct W32MenuItem g_W32CmdToolbar[]=
{
    {e_W32MenuItem_Cmd,e_Cmd_NewComparison},
    {e_W32MenuItem_Cmd,e_Cmd_Save},
    {e_W32MenuItem_Cmd,e_Cmd_SaveAll},
    {e_W32MenuItem_Separator,0},
    {e_W32MenuItem_Cmd,e_Cmd_Undo},
    {e_W32MenuItem_Cmd,e_Cmd_Redo},
    {e_W32MenuItem_Separator,0},
    {e_W32MenuItem_Cmd,e_Cmd_PrevChange},
    {e_W32MenuItem_Cmd,e_Cmd_NextChange},
    {e_W32MenuItem_Separator,0},
    {e_W32MenuItem_Cmd,e_Cmd_PushLeft},
    {e_W32MenuItem_Cmd,e_Cmd_PushRight},
    {e_W32MenuItem_Cmd,e_Cmd_MergeAll},
    {e_W32MenuItem_Separator,0},
    {e_W32MenuItem_Cmd,e_Cmd_Refresh},
    {e_W32MenuItem_Cmd,e_Cmd_Stop},
    {e_W32MenuItem_Separator,0},
    {e_W32MenuItem_Cmd,e_Cmd_FolderCompare},
    {e_W32MenuItem_Cmd,e_Cmd_FolderCopyLeft},
    {e_W32MenuItem_Cmd,e_Cmd_FolderCopyRight},
    {e_W32MenuItem_Cmd,e_Cmd_FolderDelete},
    {e_W32MenuItem_Separator,0},
    {e_W32MenuItem_Cmd,e_Cmd_VCCompare},
    {e_W32MenuItem_Cmd,e_Cmd_VCCommit},
    {e_W32MenuItem_Cmd,e_Cmd_VCUpdate},
    {e_W32MenuItem_Cmd,e_Cmd_VCPush},
    {e_W32MenuItem_Cmd,e_Cmd_VCAdd},
    {e_W32MenuItem_Cmd,e_Cmd_VCRemove},
    {e_W32MenuItem_Cmd,e_Cmd_VCRevert},
    {e_W32MenuItem_End,0}
};

/*******************************************************************************
 * NAME:
 *    W32Cmd_GetInfo
 *
 * SYNOPSIS:
 *    const struct W32CmdInfo &W32Cmd_GetInfo(e_CmdType Cmd);
 *
 * PARAMETERS:
 *    Cmd [I] -- The command
 *
 * FUNCTION:
 *    Gets what a command looks like.
 *
 * RETURNS:
 *    The info for the command.
 *
 * SEE ALSO:
 *    W32Cmd_FindKey()
 ******************************************************************************/
const struct W32CmdInfo &W32Cmd_GetInfo(e_CmdType Cmd)
{
    return m_Commands[Cmd];
}

/*******************************************************************************
 * NAME:
 *    IsKey
 *
 * SYNOPSIS:
 *    static bool IsKey(int CmdKey,int CmdMods,int Key,int Mods);
 *
 * PARAMETERS:
 *    CmdKey [I] -- The command's key (0 for none)
 *    CmdMods [I] -- The command's MOD_xxx flags
 *    Key [I] -- The virtual key that was pressed
 *    Mods [I] -- The MOD_xxx flags for the keys that were held down
 *
 * FUNCTION:
 *    Checks if a key press is the shortcut for a command.
 *
 * RETURNS:
 *    true -- It is
 *    false -- It's not
 *
 * SEE ALSO:
 *    W32Cmd_FindKey()
 ******************************************************************************/
static bool IsKey(int CmdKey,int CmdMods,int Key,int Mods)
{
    SHORT Scan;

    if(CmdKey==0)
        return false;
    if(!(CmdMods&W32CMD_KEY_IS_CHAR))
    {
        /* The number pad keys work too */
        if(CmdKey=='0' && Key==VK_NUMPAD0)
            Key='0';
        return CmdKey==Key && CmdMods==Mods;
    }

    /* Needing shift to type the character doesn't count */
    CmdMods&=~W32CMD_KEY_IS_CHAR;
    if((CmdMods|MOD_SHIFT)!=(Mods|MOD_SHIFT))
        return false;
    if((CmdKey==L'+' && Key==VK_ADD) || (CmdKey==L'-' && Key==VK_SUBTRACT))
        return true;
    Scan=VkKeyScanW((WCHAR)CmdKey);
    return Scan!=-1 && LOBYTE(Scan)==Key;
}

/*******************************************************************************
 * NAME:
 *    W32Cmd_FindKey
 *
 * SYNOPSIS:
 *    bool W32Cmd_FindKey(int Key,int Mods,e_CmdType &Cmd);
 *
 * PARAMETERS:
 *    Key [I] -- The virtual key that was pressed
 *    Mods [I] -- The MOD_xxx flags for the keys that were held down
 *    Cmd [O] -- The command that goes with this key
 *
 * FUNCTION:
 *    Finds the command for a keyboard shortcut.
 *
 * RETURNS:
 *    true -- It's a shortcut ('Cmd' is filled in)
 *    false -- It's not a shortcut
 *
 * SEE ALSO:
 *    W32Cmd_GetInfo()
 ******************************************************************************/
bool W32Cmd_FindKey(int Key,int Mods,e_CmdType &Cmd)
{
    int r;

    for(r=0;r<e_CmdMAX;r++)
    {
        const struct W32CmdInfo &Info=m_Commands[r];
        if(IsKey(Info.Key,Info.KeyMods,Key,Mods) ||
                IsKey(Info.ExtraKey,Info.ExtraKeyMods,Key,Mods))
        {
            Cmd=Info.Cmd;
            return true;
        }
    }
    return false;
}
