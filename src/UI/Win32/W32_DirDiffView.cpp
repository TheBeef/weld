/*******************************************************************************
 * FILENAME:
 *    W32_DirDiffView.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Win32 version of the view for comparing folders.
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
#include "UI/Win32/W32_DirDiffView.h"
#include "OS/Win/Win_Str.h"
#include "UI/Win32/W32_Colors.h"
#include "UI/Win32/W32_Icons.h"
#include <algorithm>
#include <stdio.h>

/*** DEFINES                  ***/
#define DIRDIFFVIEW_CLASS       L"WeldDirDiffView"

/* Control ID's (these have the pane number added) */
#define ID_BROWSE               100

/* The columns */
#define COL_NAME                0
#define COL_SIZE                1
#define COL_MTIME               2
#define COL_PERMS               3
#define COL_COUNT               4

/* Sizes (before scaling) */
#define GAP                     2
#define PANE_GAP                6
#define CTRL_HEIGHT             24
#define TOOL_BUTTON_WIDTH       26

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/
static struct W32TreeRow *TreeRow(t_UIDDVRow *Row);
static std::wstring FormatSize(int64_t Size);
static std::wstring FormatTime(double Time);
static std::wstring FormatPerms(uint32_t Perms);

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    TreeRow
 *
 * SYNOPSIS:
 *    static struct W32TreeRow *TreeRow(t_UIDDVRow *Row);
 *
 * PARAMETERS:
 *    Row [I] -- The UI handle for a row
 *
 * FUNCTION:
 *    Converts a UI handle into the row in the tree.
 *
 * RETURNS:
 *    The row.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static struct W32TreeRow *TreeRow(t_UIDDVRow *Row)
{
    return reinterpret_cast<struct W32TreeRow *>(Row);
}

/*******************************************************************************
 * NAME:
 *    UIDirDiffView::UIDirDiffView
 *
 * SYNOPSIS:
 *    UIDirDiffView::UIDirDiffView(struct UIMainWindow *NewWin,
 *          uintptr_t NewID);
 *    UIDirDiffView::~UIDirDiffView();
 *    bool UIDirDiffView::Create(void);
 *
 * PARAMETERS:
 *    NewWin [I] -- The main window
 *    NewID [I] -- The ID to send back with events
 *
 * FUNCTION:
 *    Sets up / frees / makes the view.
 *
 * RETURNS:
 *    true -- Things worked out
 *    false -- There was an error
 *
 * SEE ALSO:
 *    UIDDV_Alloc()
 ******************************************************************************/
UIDirDiffView::UIDirDiffView(struct UIMainWindow *NewWin,uintptr_t NewID)
{
    int p;

    Win=NULL;
    ID=NewID;
    MainWin=NewWin;
    NumPanes=2;
    ToolTips=NULL;
    LastFocus=0;
    for(p=0;p<UIDDV_MAX_PANES;p++)
    {
        Path[p]=NULL;
        Browse[p]=NULL;
    }
}

UIDirDiffView::~UIDirDiffView()
{
    /* Anything the windows send while they are being freed must not reach the
       doc (which is being deleted too) */
    ID=0;
    if(Win!=NULL)
        DestroyWindow(Win);
}

bool UIDirDiffView::Create(void)
{
    HWND NewWin;
    int p;

    if(!W32_RegisterClass(DIRDIFFVIEW_CLASS,WindowProc,0,IDC_ARROW,
            (HBRUSH)(COLOR_BTNFACE+1)))
    {
        return false;
    }
    NewWin=W32_MakeWindow(MainWin->Win,DIRDIFFVIEW_CLASS,L"",WS_CLIPCHILDREN,
            WS_EX_CONTROLPARENT,0,this);
    if(NewWin==NULL)
        return false;
    Win=NewWin;
    ToolTips=W32_MakeToolTips(Win);
    if(!MsgBar.Create(Win))
        return false;
    for(p=0;p<UIDDV_MAX_PANES;p++)
    {
        Path[p]=W32_MakeWindow(Win,L"EDIT",L"",ES_AUTOHSCROLL|ES_READONLY|
                WS_TABSTOP,WS_EX_CLIENTEDGE,0);
        Browse[p]=W32_MakeWindow(Win,L"BUTTON",L"Browse",WS_TABSTOP|BS_ICON,
                0,ID_BROWSE+p);
        if(Path[p]==NULL || Browse[p]==NULL)
            return false;
        SendMessageW(Browse[p],BM_SETIMAGE,IMAGE_ICON,
                (LPARAM)W32Icon_Get(e_W32Icon_Folder));
        W32_SetToolTip(ToolTips,Browse[p],L"Pick a different folder");
    }
    if(!Tree.Create(Win,UIDDV_MAX_PANES,this))
        return false;
    UIDDV_SetColumns(this,true,true,true);
    SetNumPanes(2);
    return true;
}

/*******************************************************************************
 * NAME:
 *    UIDirDiffView::SetNumPanes
 *
 * SYNOPSIS:
 *    void UIDirDiffView::SetNumPanes(int Panes);
 *    void UIDirDiffView::Layout(void);
 *    int UIDirDiffView::FocusedPane(void);
 *
 * PARAMETERS:
 *    Panes [I] -- The number of panes to show (1-3)
 *
 * FUNCTION:
 *    SetNumPanes() shows the right number of panes.  Layout() moves everything
 *    to where it goes.  FocusedPane() gets the pane with the keyboard focus (or
 *    the last one that had it).
 *
 * RETURNS:
 *    The pane (FocusedPane()).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIDirDiffView::SetNumPanes(int Panes)
{
    int Show;
    int p;

    NumPanes=std::max(1,std::min(Panes,UIDDV_MAX_PANES));
    for(p=0;p<UIDDV_MAX_PANES;p++)
    {
        Show=(p<NumPanes)?SW_SHOWNA:SW_HIDE;
        ShowWindow(Path[p],Show);
        ShowWindow(Browse[p],Show);
        ShowWindow(Tree.Lists[p],Show);
    }
    Layout();
}

void UIDirDiffView::Layout(void)
{
    RECT Client;
    int Button;
    int Width;
    int Next;
    int Ctrl;
    int Top;
    int Gap;
    int p;
    int x;

    GetClientRect(Win,&Client);
    if(Client.right<=0 || Client.bottom<=0)
        return;
    Gap=W32_Scale(GAP);
    Ctrl=W32_Scale(CTRL_HEIGHT);
    Button=W32_Scale(TOOL_BUTTON_WIDTH);

    Top=MsgBar.GetHeight(Client.right);
    W32_MoveWindow(MsgBar.Win,0,0,Client.right,Top);
    if(Top>0)
        Top+=Gap;

    for(p=0;p<UIDDV_MAX_PANES;p++)
    {
        /* The lists that aren't being shown are the same size as the others so
           they scroll the same way */
        x=std::min(p,NumPanes-1)*(Client.right+W32_Scale(PANE_GAP))/NumPanes;
        Next=(std::min(p,NumPanes-1)+1)*(Client.right+W32_Scale(PANE_GAP))/
                NumPanes;
        Width=std::max(0,Next-x-W32_Scale(PANE_GAP));
        W32_MoveWindow(Path[p],x,Top,std::max(0,Width-Button-Gap),Ctrl);
        W32_MoveWindow(Browse[p],x+Width-Button,Top,Button,Ctrl);
        W32_MoveWindow(Tree.Lists[p],x,Top+Ctrl+Gap,Width,
                std::max(0,(int)Client.bottom-Top-Ctrl-Gap));
    }
}

int UIDirDiffView::FocusedPane(void)
{
    HWND Focus;
    int p;

    Focus=GetFocus();
    for(p=0;p<NumPanes;p++)
        if(Focus!=NULL && Focus==Tree.Lists[p])
            return p;
    if(LastFocus>=NumPanes)
        return 0;
    return LastFocus;
}

/*******************************************************************************
 * NAME:
 *    UIDirDiffView::SendEvent
 *
 * SYNOPSIS:
 *    void UIDirDiffView::SendEvent(struct UIDDVEvent &Event);
 *    void UIDirDiffView::TreeActivated(int List,struct W32TreeRow *Row);
 *    void UIDirDiffView::TreeSelectionChanged(int List);
 *    void UIDirDiffView::TreeGotFocus(int List);
 *    void UIDirDiffView::ShowContextMenu(int List,LPARAM Pos);
 *    void UIDirDiffView::TreeDeletePressed(int List);
 *
 * PARAMETERS:
 *    Event [I/O] -- The event (ID and View are filled in)
 *    List [I] -- The pane
 *    Row [I] -- The row that was double clicked
 *    Pos [I] -- The lParam from the WM_CONTEXTMENU message
 *
 * FUNCTION:
 *    SendEvent() sends an event to the program.  ShowContextMenu() shows
 *    the right click menu.  The tree calls the others when the user does
 *    something.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIDirDiffView::SendEvent(struct UIDDVEvent &Event)
{
    Event.ID=ID;
    Event.View=this;
    DDV_Event(&Event);
}

void UIDirDiffView::TreeActivated(int List,struct W32TreeRow *Row)
{
    struct UIDDVEvent Event;

    Event.EventType=e_UIDDVEvent_RowActivated;
    Event.Pane=List;
    Event.Info.RowID=Row->ID;
    SendEvent(Event);
}

void UIDirDiffView::TreeSelectionChanged(int List)
{
    struct UIDDVEvent Event;

    (void)List;
    Event.EventType=e_UIDDVEvent_SelectionChanged;
    Event.Pane=FocusedPane();
    SendEvent(Event);
}

void UIDirDiffView::TreeGotFocus(int List)
{
    struct UIDDVEvent Event;

    LastFocus=List;
    Event.EventType=e_UIDDVEvent_FocusChanged;
    Event.Pane=List;
    SendEvent(Event);
}

void UIDirDiffView::ShowContextMenu(int List,LPARAM Pos)
{
    static const e_CmdType Cmds[]=
    {
        e_Cmd_FolderCompare,e_Cmd_FolderMark,e_Cmd_FolderCompareMarked,
        e_CmdMAX,
        e_Cmd_FolderCopyLeft,e_Cmd_FolderCopyRight,e_Cmd_FolderRename,
        e_Cmd_FolderDelete,
        e_CmdMAX,
        e_Cmd_OpenExternal,e_Cmd_CopyFullPath,
        e_CmdMAX,
        e_Cmd_FolderExpandAll,e_Cmd_FolderCollapseAll,
    };

    LastFocus=List;
    SetFocus(Tree.Lists[List]);
    /* Make sure the commands are for what was just clicked on */
    TreeSelectionChanged(List);
    MainWin->RunContextMenu(Tree.Lists[List],Pos,Cmds,
            sizeof(Cmds)/sizeof(Cmds[0]));
}

void UIDirDiffView::TreeDeletePressed(int List)
{
    struct UIDDVEvent Event;

    Event.EventType=e_UIDDVEvent_Command;
    Event.Pane=List;
    Event.Info.Cmd=e_Cmd_FolderDelete;
    SendEvent(Event);
}

/*******************************************************************************
 * NAME:
 *    UIDirDiffView::WindowProc
 *
 * SYNOPSIS:
 *    static LRESULT CALLBACK UIDirDiffView::WindowProc(HWND Win,UINT Msg,
 *          WPARAM wParam,LPARAM lParam);
 *    LRESULT UIDirDiffView::HandleMessage(UINT Msg,WPARAM wParam,
 *          LPARAM lParam);
 *
 * PARAMETERS:
 *    Win [I] -- The window
 *    Msg [I] -- The message
 *    wParam [I] -- The first message argument
 *    lParam [I] -- The second message argument
 *
 * FUNCTION:
 *    Handles the messages for the view.
 *
 * RETURNS:
 *    Depends on the message.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
LRESULT CALLBACK UIDirDiffView::WindowProc(HWND Win,UINT Msg,WPARAM wParam,
        LPARAM lParam)
{
    struct UIDirDiffView *This;

    This=(struct UIDirDiffView *)W32_GetWindowObject(Win,Msg,lParam);
    if(This==NULL || This->Win==NULL || This->ID==0)
        return DefWindowProcW(Win,Msg,wParam,lParam);
    return This->HandleMessage(Msg,wParam,lParam);
}

LRESULT UIDirDiffView::HandleMessage(UINT Msg,WPARAM wParam,LPARAM lParam)
{
    struct UIDDVEvent Event;
    LRESULT Result;
    int p;

    switch(Msg)
    {
        case WM_SIZE:
            Layout();
        return 0;
        case WM_SETFOCUS:
            SetFocus(Tree.Lists[FocusedPane()]);
        return 0;
        case WM_NOTIFY:
            if(Tree.OnNotify((NMHDR *)lParam,Result))
                return Result;
        break;
        case WM_CONTEXTMENU:
            for(p=0;p<UIDDV_MAX_PANES;p++)
            {
                if((HWND)wParam==Tree.Lists[p])
                {
                    ShowContextMenu(p,lParam);
                    return 0;
                }
            }
        break;
        case WM_COMMAND:
            p=LOWORD(wParam)-ID_BROWSE;
            if(HIWORD(wParam)==BN_CLICKED && p>=0 && p<UIDDV_MAX_PANES)
            {
                SetFocus(Tree.Lists[p]);
                Event.EventType=e_UIDDVEvent_BrowseClicked;
                Event.Pane=p;
                SendEvent(Event);
            }
        return 0;
        case W32M_MSGBAR_RESIZE:
            Layout();
        return 0;
        case W32M_MSGBAR_BUTTON:
            SetFocus(Tree.Lists[FocusedPane()]);
            Event.EventType=e_UIDDVEvent_MessageButton;
            Event.Pane=-1;
            Event.Info.Msg.MsgID=(int)wParam;
            Event.Info.Msg.Button=(int)lParam;
            SendEvent(Event);
        return 0;
        default:
        break;
    }
    return DefWindowProcW(Win,Msg,wParam,lParam);
}

/*******************************************************************************
 * NAME:
 *    UIDDV_Alloc
 *
 * SYNOPSIS:
 *    t_UIDirDiffView *UIDDV_Alloc(t_UIMainWindow *Win,uintptr_t ID);
 *    void UIDDV_Free(t_UIDirDiffView *View);
 *    t_UITabContent *UIDDV_GetTabContent(t_UIDirDiffView *View);
 *
 * PARAMETERS:
 *    Win [I] -- The main window
 *    ID [I] -- The ID to send back with events
 *    View [I] -- The view
 *
 * FUNCTION:
 *    Makes / frees a folder comparison view and gets what to put in a tab.
 *
 * RETURNS:
 *    The new view (NULL on error) / the tab content.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
t_UIDirDiffView *UIDDV_Alloc(t_UIMainWindow *Win,uintptr_t ID)
{
    struct UIDirDiffView *View;

    View=new struct UIDirDiffView(Win,ID);
    if(!View->Create())
    {
        delete View;
        return NULL;
    }
    return View;
}

void UIDDV_Free(t_UIDirDiffView *View)
{
    delete View;
}

t_UITabContent *UIDDV_GetTabContent(t_UIDirDiffView *View)
{
    return reinterpret_cast<t_UITabContent *>(View->Win);
}

/*******************************************************************************
 * NAME:
 *    UIDDV_SetNumPanes
 *
 * SYNOPSIS:
 *    void UIDDV_SetNumPanes(t_UIDirDiffView *View,int Panes);
 *    void UIDDV_SetPaneLabel(t_UIDirDiffView *View,int Pane,
 *          const char *Label);
 *    void UIDDV_SetColumns(t_UIDirDiffView *View,bool Size,bool ModTime,
 *          bool Perms);
 *    void UIDDV_ApplySettings(t_UIDirDiffView *View);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Panes [I] -- The number of folders
 *    Pane [I] -- The pane
 *    Label [I] -- The folder path to show
 *    Size [I] -- Show the size column
 *    ModTime [I] -- Show the modification time column
 *    Perms [I] -- Show the permissions column
 *
 * FUNCTION:
 *    View wide settings.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIDDV_SetNumPanes(t_UIDirDiffView *View,int Panes)
{
    View->SetNumPanes(Panes);
}

void UIDDV_SetPaneLabel(t_UIDirDiffView *View,int Pane,const char *Label)
{
    if(Pane<0 || Pane>=UIDDV_MAX_PANES)
        return;
    W32_SetText(View->Path[Pane],Label);
    W32_SetToolTip(View->ToolTips,View->Path[Pane],Win_UTF8ToWide(Label));
}

void UIDDV_SetColumns(t_UIDirDiffView *View,bool Size,bool ModTime,
        bool Perms)
{
    static const struct W32TreeColumn Defaults[COL_COUNT]=
    {
        {L"Name",300,false,true,true},
        {L"Size",80,true,false,true},
        {L"Modification time",140,false,false,true},
        {L"Permissions",85,false,false,true},
    };
    struct W32TreeColumn Columns[COL_COUNT];

    std::copy(Defaults,Defaults+COL_COUNT,Columns);
    Columns[COL_SIZE].Shown=Size;
    Columns[COL_MTIME].Shown=ModTime;
    Columns[COL_PERMS].Shown=Perms;
    View->Tree.SetColumns(Columns,COL_COUNT);
}

void UIDDV_ApplySettings(t_UIDirDiffView *View)
{
    (void)View;
}

/*******************************************************************************
 * NAME:
 *    UIDDV_AddRow
 *
 * SYNOPSIS:
 *    t_UIDDVRow *UIDDV_AddRow(t_UIDirDiffView *View,t_UIDDVRow *Parent,
 *          int Index,uintptr_t RowID);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Parent [I] -- The parent row (NULL for a top level row)
 *    Index [I] -- Where to put the row among its siblings
 *    RowID [I] -- An ID to send back with events about this row
 *
 * FUNCTION:
 *    Adds a row (an item in each tree).
 *
 * RETURNS:
 *    The new row.
 *
 * SEE ALSO:
 *    UIDDV_SetRowCell(), UIDDV_RemoveRow()
 ******************************************************************************/
t_UIDDVRow *UIDDV_AddRow(t_UIDirDiffView *View,t_UIDDVRow *Parent,
        int Index,uintptr_t RowID)
{
    return reinterpret_cast<t_UIDDVRow *>(View->Tree.AddRow(TreeRow(Parent),
            Index,RowID));
}

/*******************************************************************************
 * NAME:
 *    UIDDV_RemoveRow
 *
 * SYNOPSIS:
 *    void UIDDV_RemoveRow(t_UIDirDiffView *View,t_UIDDVRow *Row);
 *    void UIDDV_ClearRows(t_UIDirDiffView *View);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Row [I] -- The row to remove (along with its children)
 *
 * FUNCTION:
 *    Removes rows.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    UIDDV_AddRow()
 ******************************************************************************/
void UIDDV_RemoveRow(t_UIDirDiffView *View,t_UIDDVRow *Row)
{
    View->Tree.RemoveRow(TreeRow(Row));
}

void UIDDV_ClearRows(t_UIDirDiffView *View)
{
    View->Tree.ClearRows();
}

/*******************************************************************************
 * NAME:
 *    UIDDV_SetRowCell
 *
 * SYNOPSIS:
 *    void UIDDV_SetRowCell(t_UIDirDiffView *View,t_UIDDVRow *Row,int Pane,
 *          const struct UIDDVCell &Cell);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Row [I] -- The row
 *    Pane [I] -- The pane
 *    Cell [I] -- What to show
 *
 * FUNCTION:
 *    Sets what a row shows in one pane.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIDDV_SetRowCell(t_UIDirDiffView *View,t_UIDDVRow *Row,int Pane,
        const struct UIDDVCell &Cell)
{
    struct W32TreeCells *Cells;
    bool HaveInfo;

    if(Pane<0 || Pane>=UIDDV_MAX_PANES)
        return;
    Cells=&TreeRow(Row)->Cells[Pane];
    Cells->Text[COL_NAME]=Win_UTF8ToWide(Cell.Text);

    Cells->Icon=W32TREE_NO_ICON;
    if(Cell.Kind==e_UIDDVRowKind_Error && !Cell.Text.empty())
        Cells->Icon=e_W32Icon_Error;
    else if(Cell.Kind!=e_UIDDVRowKind_Entry)
        Cells->Icon=W32TREE_NO_ICON;
    else if(Cell.Marked)
        Cells->Icon=e_W32Icon_TagBlue;
    else if(Cell.IsLink)
        Cells->Icon=e_W32Icon_Link;
    else if(Cell.IsDir)
        Cells->Icon=e_W32Icon_Folder;
    else if(Cell.State!=e_FileState_NonExist)
        Cells->Icon=e_W32Icon_PageWhite;

    HaveInfo=(Cell.Kind==e_UIDDVRowKind_Entry &&
            Cell.State!=e_FileState_NonExist);
    Cells->Text[COL_SIZE]=L"";
    Cells->Text[COL_MTIME]=L"";
    Cells->Text[COL_PERMS]=L"";
    if(HaveInfo)
    {
        if(Cell.Size>=0 && !Cell.IsDir)
            Cells->Text[COL_SIZE]=FormatSize(Cell.Size);
        if(Cell.MTime>0)
            Cells->Text[COL_MTIME]=FormatTime(Cell.MTime);
        Cells->Text[COL_PERMS]=FormatPerms(Cell.Perms);
    }

    Cells->Color=W32Color_StateText(Cell.State);
    Cells->Font=W32Color_StateFont(Cell.State);
    View->Tree.RowChanged(TreeRow(Row));
}

/*******************************************************************************
 * NAME:
 *    UIDDV_ExpandRow
 *
 * SYNOPSIS:
 *    void UIDDV_ExpandRow(t_UIDirDiffView *View,t_UIDDVRow *Row,
 *          bool Expand);
 *    void UIDDV_ExpandAll(t_UIDirDiffView *View,bool Expand);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Row [I] -- The row
 *    Expand [I] -- Expand (true) or collapse (false)
 *
 * FUNCTION:
 *    Expands / collapses rows in all trees.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIDDV_ExpandRow(t_UIDirDiffView *View,t_UIDDVRow *Row,bool Expand)
{
    View->Tree.ExpandRow(TreeRow(Row),Expand);
}

void UIDDV_ExpandAll(t_UIDirDiffView *View,bool Expand)
{
    View->Tree.ExpandAll(Expand);
}

/*******************************************************************************
 * NAME:
 *    UIDDV_SetCurrentRow
 *
 * SYNOPSIS:
 *    void UIDDV_SetCurrentRow(t_UIDirDiffView *View,t_UIDDVRow *Row);
 *    void UIDDV_GoToRow(t_UIDirDiffView *View,t_UIDDVRow *Row);
 *    std::vector<uintptr_t> UIDDV_GetSelectedRows(t_UIDirDiffView *View);
 *    uintptr_t UIDDV_GetCurrentRow(t_UIDirDiffView *View);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Row [I] -- The row to make current
 *
 * FUNCTION:
 *    Selection functions.  Rows are given by their RowID.  UIDDV_GoToRow()
 *    makes a row the only selected row and makes sure the user can see it
 *    (expanding its parents and scrolling).
 *
 * RETURNS:
 *    The selected rows / the current row (0 for none).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIDDV_SetCurrentRow(t_UIDirDiffView *View,t_UIDDVRow *Row)
{
    View->Tree.GoToRow(TreeRow(Row));
}

void UIDDV_GoToRow(t_UIDirDiffView *View,t_UIDDVRow *Row)
{
    View->Tree.GoToRow(TreeRow(Row));
}

std::vector<uintptr_t> UIDDV_GetSelectedRows(t_UIDirDiffView *View)
{
    std::vector<struct W32TreeRow *> Rows;
    std::vector<uintptr_t> Ret;
    size_t r;

    Rows=View->Tree.GetSelectedRows();
    for(r=0;r<Rows.size();r++)
        Ret.push_back(Rows[r]->ID);
    return Ret;
}

uintptr_t UIDDV_GetCurrentRow(t_UIDirDiffView *View)
{
    struct W32TreeRow *Row;

    Row=View->Tree.GetCurrentRow();
    return Row==NULL?0:Row->ID;
}

/*******************************************************************************
 * NAME:
 *    UIDDV_GetFocusedPane
 *
 * SYNOPSIS:
 *    int UIDDV_GetFocusedPane(t_UIDirDiffView *View);
 *    void UIDDV_FocusPane(t_UIDirDiffView *View,int Pane);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Pane [I] -- The pane to focus
 *
 * FUNCTION:
 *    Focus functions.
 *
 * RETURNS:
 *    The focused pane.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
int UIDDV_GetFocusedPane(t_UIDirDiffView *View)
{
    return View->FocusedPane();
}

void UIDDV_FocusPane(t_UIDirDiffView *View,int Pane)
{
    if(Pane<0 || Pane>=View->NumPanes)
        return;
    SetFocus(View->Tree.Lists[Pane]);
}

/*******************************************************************************
 * NAME:
 *    UIDDV_ShowMessage
 *
 * SYNOPSIS:
 *    void UIDDV_ShowMessage(t_UIDirDiffView *View,
 *          const struct UIMessage &Msg);
 *    void UIDDV_ClearMessage(t_UIDirDiffView *View,int MsgID);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Msg [I] -- The message to show
 *    MsgID [I] -- The message to remove
 *
 * FUNCTION:
 *    Message bar functions.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIDDV_ShowMessage(t_UIDirDiffView *View,const struct UIMessage &Msg)
{
    View->MsgBar.ShowMessage(Msg);
}

void UIDDV_ClearMessage(t_UIDirDiffView *View,int MsgID)
{
    View->MsgBar.ClearMessage(MsgID);
}

/*******************************************************************************
 * NAME:
 *    FormatSize
 *
 * SYNOPSIS:
 *    static std::wstring FormatSize(int64_t Size);
 *
 * PARAMETERS:
 *    Size [I] -- A file size in bytes
 *
 * FUNCTION:
 *    Formats a size for people to read (1.2 kB, 3.4 MB...).
 *
 * RETURNS:
 *    The formatted size.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static std::wstring FormatSize(int64_t Size)
{
    static const wchar_t *Units[]={L"B",L"kB",L"MB",L"GB",L"TB"};
    wchar_t Buff[64];
    double Val;
    int u;

    if(Size<1000)
        return std::to_wstring(Size)+L" B";
    Val=(double)Size;
    u=0;
    while(Val>=1000 && u<4)
    {
        Val/=1000;
        u++;
    }
    swprintf(Buff,sizeof(Buff)/sizeof(Buff[0]),L"%.1f %ls",Val,Units[u]);
    return Buff;
}

/*******************************************************************************
 * NAME:
 *    FormatTime
 *
 * SYNOPSIS:
 *    static std::wstring FormatTime(double Time);
 *
 * PARAMETERS:
 *    Time [I] -- The time (seconds since the epoch)
 *
 * FUNCTION:
 *    Makes a readable date and time in the user's time zone.
 *
 * RETURNS:
 *    The text ("2026-12-24 19:30:00"), or "" if it isn't a valid time.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static std::wstring FormatTime(double Time)
{
    ULARGE_INTEGER Ticks;
    SYSTEMTIME Local;
    SYSTEMTIME UTC;
    FILETIME File;
    wchar_t Buff[64];

    /* Windows counts in 100ns steps from 1601.  This doesn't use
       FileTimeToLocalFileTime() because that uses today's daylight savings
       instead of what it was on that day. */
    Ticks.QuadPart=(ULONGLONG)((Time+11644473600.0)*10000000.0);
    File.dwLowDateTime=Ticks.LowPart;
    File.dwHighDateTime=Ticks.HighPart;
    if(!FileTimeToSystemTime(&File,&UTC) ||
            !SystemTimeToTzSpecificLocalTime(NULL,&UTC,&Local))
    {
        return L"";
    }
    swprintf(Buff,sizeof(Buff)/sizeof(Buff[0]),
            L"%04d-%02d-%02d %02d:%02d:%02d",Local.wYear,Local.wMonth,
            Local.wDay,Local.wHour,Local.wMinute,Local.wSecond);
    return Buff;
}

/*******************************************************************************
 * NAME:
 *    FormatPerms
 *
 * SYNOPSIS:
 *    static std::wstring FormatPerms(uint32_t Perms);
 *
 * PARAMETERS:
 *    Perms [I] -- Unix permission bits
 *
 * FUNCTION:
 *    Formats permissions as "rwxr-xr-x".
 *
 * RETURNS:
 *    The formatted permissions.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static std::wstring FormatPerms(uint32_t Perms)
{
    static const wchar_t Chars[]=L"rwxrwxrwx";
    std::wstring Ret;
    int b;

    for(b=0;b<9;b++)
        Ret+=(Perms&(1<<(8-b)))?Chars[b]:L'-';
    return Ret;
}
