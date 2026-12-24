/*******************************************************************************
 * FILENAME:
 *    UIFileDiffView.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the API for the file comparison view.  The view has 1 to
 *    3 text editor panes, the link maps between them (the curved bands
 *    that join matching chunks, with buttons to push changes), an overview
 *    map beside each pane and a find bar.
 *
 *    The UI owns the text.  The program reads and changes the text through
 *    this API and tells the UI what to highlight.  Lines are numbered from
 *    0.  Columns are in Unicode code points.  All text is UTF-8 with "\n"
 *    line endings.
 *
 *    The UI sends events to the program by calling FDV_Event().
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
#ifndef __UIFILEDIFFVIEW_H_
#define __UIFILEDIFFVIEW_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "Diff/DiffChunk.h"
#include "UI/UICommands.h"
#include "UI/UIMainWindow.h"
#include "UI/UIMessageBar.h"
#include <stdint.h>
#include <string>
#include <vector>

/***  DEFINES                          ***/
#define UIFDV_MAX_PANES             3

/* Keys that were held down when the mouse was clicked */
#define UIFDV_MOD_SHIFT             0x0001
#define UIFDV_MOD_CONTROL           0x0002

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
struct UIFileDiffView;
typedef struct UIFileDiffView t_UIFileDiffView;

typedef enum
{
    e_UIEditCmd_Undo=0,
    e_UIEditCmd_Redo,
    e_UIEditCmd_Cut,
    e_UIEditCmd_Copy,
    e_UIEditCmd_Paste,
    e_UIEditCmd_SelectAll,
    e_UIEditCmdMAX
} e_UIEditCmdType;

typedef enum
{
    e_UIChunkAction_Replace=0,      // Replace the other side with this one
    e_UIChunkAction_Delete,         // Delete this chunk
    e_UIChunkAction_CopyUp,         // Insert above the other side's chunk
    e_UIChunkAction_CopyDown,       // Insert below the other side's chunk
    e_UIChunkActionMAX
} e_UIChunkActionType;

/* How the editors look and work */
struct UIFDVSettings
{
    bool UseSystemFont;         // Use the system's fixed width font
    std::string FontFamily;     // The font if not using the system font
    int FontSize;               // 0 for the default size
    int IndentWidth;
    bool InsertSpaces;          // Insert spaces when tab is pressed
    bool ShowLineNumbers;
    bool ShowWhitespace;
    bool HighlightCurrentLine;
    bool WrapLines;
    bool ShowOverviewMap;
};

/* A block of lines to highlight in a pane */
struct UIFDVLineHighlight
{
    int StartLine;
    int EndLine;            // One past the last line (Start==End: a gap)
    e_ChunkTagType Tag;
    bool Current;           // This is the chunk the cursor is in
};

/* A range of characters on one line */
struct UIFDVCharRange
{
    int Line;
    int StartCol;
    int EndCol;
};

/* A chunk drawn in a link map.  A is the left pane, B the right pane. */
struct UIFDVLink
{
    e_ChunkTagType Tag;
    int StartA;
    int EndA;
    int StartB;
    int EndB;
    bool Current;
};

/* What the user did on the find bar */
typedef enum
{
    e_UIFDVFindBar_Next=0,          // Find next (or enter was pressed)
    e_UIFDVFindBar_Previous,
    e_UIFDVFindBar_Replace,
    e_UIFDVFindBar_ReplaceAll,
    e_UIFDVFindBar_Close,           // The close button
    e_UIFDVFindBar_Escape,          // The escape key
    e_UIFDVFindBarMAX
} e_UIFDVFindBarType;

/* What is filled in on the find bar */
struct UIFDVFindOptions
{
    std::string FindText;
    std::string ReplaceText;
    bool MatchCase;
    bool WholeWord;
    bool RegEx;
    bool WrapAround;
};

typedef enum
{
    e_UIFDVFindResult_Found=0,
    e_UIFDVFindResult_NotFound,
    e_UIFDVFindResult_BadRegEx,     // The regular expression isn't valid
    e_UIFDVFindResultMAX
} e_UIFDVFindResultType;

typedef enum
{
    e_UIFDVEvent_TextChanged=0,     // Text in a pane was edited
    e_UIFDVEvent_CursorMoved,       // The cursor moved in a pane
    e_UIFDVEvent_FocusChanged,      // A pane got the keyboard focus
    e_UIFDVEvent_Scrolled,          // A pane was scrolled vertically
    e_UIFDVEvent_ChunkClicked,      // A link map button was clicked
    e_UIFDVEvent_ChunkAction,       // Picked from a link map button's menu
    e_UIFDVEvent_SaveClicked,       // A pane's save button was clicked
    e_UIFDVEvent_OpenClicked,       // A pane's open button was clicked
    e_UIFDVEvent_PathEntered,       // Enter was pressed in a pane's path box
    e_UIFDVEvent_ModifiedChanged,   // A pane's modified flag changed
    e_UIFDVEvent_MessageButton,     // A button on the message bar
    e_UIFDVEvent_LinkMapWheel,      // The mouse wheel was used on a link map
    e_UIFDVEvent_LinkMapDblClick,   // A link map was double clicked
    e_UIFDVEvent_FindBar,           // Something on the find bar was used
    e_UIFDVEvent_FileDropped,       // A file was dropped on a pane
    e_UIFDVEvent_Command,           // A command from a context menu
    e_UIFDVEventMAX
} e_UIFDVEventType;

struct UIFDVEventText
{
    int StartLine;          // The first line changed
    int LinesAdded;         // New line breaks
    int LinesRemoved;       // Removed line breaks
};

struct UIFDVEventChunk
{
    int FromPane;
    int ToPane;
    int StartA;             // The chunk (A = FromPane, B = ToPane)
    int EndA;
    int StartB;
    int EndB;
    e_UIChunkActionType Action;
};

struct UIFDVEventChunkClick
{
    struct UIFDVEventChunk Chunk;   // 'Action' is not filled in
    bool IsDelete;          // It's a delete button (it can only delete)
    unsigned int Mods;      // UIFDV_MOD_xxx bits
};

struct UIFDVEventMsg
{
    int MsgID;
    int Button;
};

union UIFDVEventData
{
    struct UIFDVEventText Text;
    struct UIFDVEventChunk Chunk;
    struct UIFDVEventChunkClick ChunkClick;
    struct UIFDVEventMsg Msg;
    e_UIFDVFindBarType FindBar;
    bool Modified;
    int Direction;          // -1 = up, 1 = down
    const char *Path;
    e_CmdType Cmd;
};

struct UIFDVEvent
{
    e_UIFDVEventType EventType;
    uintptr_t ID;           // The ID given to UIFDV_Alloc()
    t_UIFileDiffView *View;
    int Pane;
    union UIFDVEventData Info;
};

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
t_UIFileDiffView *UIFDV_Alloc(t_UIMainWindow *Win,uintptr_t ID);
void UIFDV_Free(t_UIFileDiffView *View);
t_UITabContent *UIFDV_GetTabContent(t_UIFileDiffView *View);
void UIFDV_SetNumPanes(t_UIFileDiffView *View,int Panes);
void UIFDV_EqualPaneWidths(t_UIFileDiffView *View);
void UIFDV_ApplySettings(t_UIFileDiffView *View,
        const struct UIFDVSettings &NewSettings);
void UIFDV_Zoom(t_UIFileDiffView *View,int Delta);

/* Pane decorations */
void UIFDV_SetPaneLabel(t_UIFileDiffView *View,int Pane,const char *Label,
        const char *ToolTip);
void UIFDV_SetPaneInfo(t_UIFileDiffView *View,int Pane,const char *Info);
void UIFDV_SetPaneReadOnly(t_UIFileDiffView *View,int Pane,bool ReadOnly);
bool UIFDV_GetPaneReadOnly(t_UIFileDiffView *View,int Pane);
void UIFDV_SetPaneModified(t_UIFileDiffView *View,int Pane,bool Modified);
bool UIFDV_GetPaneModified(t_UIFileDiffView *View,int Pane);

/* Text access */
void UIFDV_SetText(t_UIFileDiffView *View,int Pane,const std::string &Text);
void UIFDV_ReplaceAllText(t_UIFileDiffView *View,int Pane,
        const std::string &Text);
std::string UIFDV_GetText(t_UIFileDiffView *View,int Pane);
int UIFDV_GetLineCount(t_UIFileDiffView *View,int Pane);
std::string UIFDV_GetLineText(t_UIFileDiffView *View,int Pane,int Line);
std::string UIFDV_GetLinesText(t_UIFileDiffView *View,int Pane,
        int StartLine,int EndLine);
void UIFDV_InsertAtLine(t_UIFileDiffView *View,int Pane,int Line,
        const std::string &Text);
void UIFDV_DeleteLines(t_UIFileDiffView *View,int Pane,int StartLine,
        int EndLine,bool EatPrevNewline);
void UIFDV_BeginUserAction(t_UIFileDiffView *View,int Pane);
void UIFDV_EndUserAction(t_UIFileDiffView *View,int Pane);
void UIFDV_DoEditCmd(t_UIFileDiffView *View,int Pane,e_UIEditCmdType Cmd);
bool UIFDV_CanUndo(t_UIFileDiffView *View,int Pane);
bool UIFDV_CanRedo(t_UIFileDiffView *View,int Pane);

/* Cursor / focus / scrolling */
int UIFDV_GetFocusedPane(t_UIFileDiffView *View);
void UIFDV_FocusPane(t_UIFileDiffView *View,int Pane);
int UIFDV_GetCursorLine(t_UIFileDiffView *View,int Pane);
int UIFDV_GetCursorColumn(t_UIFileDiffView *View,int Pane);
void UIFDV_SetCursorLine(t_UIFileDiffView *View,int Pane,int Line);
std::string UIFDV_GetSelectedText(t_UIFileDiffView *View,int Pane);
void UIFDV_GetScroll(t_UIFileDiffView *View,int Pane,double &TopLine,
        double &PageLines,double &MaxTopLine);
void UIFDV_SetScroll(t_UIFileDiffView *View,int Pane,double TopLine);
void UIFDV_ScrollToLine(t_UIFileDiffView *View,int Pane,int Line,
        bool Center);

/* Highlighting */
void UIFDV_SetLineHighlights(t_UIFileDiffView *View,int Pane,
        const std::vector<struct UIFDVLineHighlight> &Highlights);
void UIFDV_SetInlineHighlights(t_UIFileDiffView *View,int Pane,
        const std::vector<struct UIFDVCharRange> &Ranges);
void UIFDV_SetDimmedRanges(t_UIFileDiffView *View,int Pane,
        const std::vector<struct UIFDVCharRange> &Ranges);
void UIFDV_SetLinks(t_UIFileDiffView *View,int LinkMap,
        const std::vector<struct UIFDVLink> &Links);
void UIFDV_SetSyncPoints(t_UIFileDiffView *View,int Pane,
        const std::vector<int> &Lines);
void UIFDV_Redraw(t_UIFileDiffView *View);

/* Message bar */
void UIFDV_ShowMessage(t_UIFileDiffView *View,const struct UIMessage &Msg);
void UIFDV_ClearMessage(t_UIFileDiffView *View,int MsgID);

/* Find */
void UIFDV_ShowFindBar(t_UIFileDiffView *View,bool Replace,
        const std::string &Initial);
void UIFDV_HideFindBar(t_UIFileDiffView *View);
bool UIFDV_IsFindBarVisible(t_UIFileDiffView *View);
void UIFDV_GetFindOptions(t_UIFileDiffView *View,
        struct UIFDVFindOptions &Opts);
void UIFDV_SetFindStatus(t_UIFileDiffView *View,const char *Text);
e_UIFDVFindResultType UIFDV_FindText(t_UIFileDiffView *View,int Pane,
        const struct UIFDVFindOptions &Opts,bool Backwards,bool Restart);
void UIFDV_ReplaceSelection(t_UIFileDiffView *View,int Pane,
        const std::string &Text);
bool UIFDV_MoveCursorForward(t_UIFileDiffView *View,int Pane);

/* Provided by the program (not the UI) */
bool FDV_Event(const struct UIFDVEvent *Event);

#endif   /* end of "#ifndef __UIFILEDIFFVIEW_H_" */
