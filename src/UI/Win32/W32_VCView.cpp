/*******************************************************************************
 * FILENAME:
 *    W32_VCView.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Win32 version of the version control view.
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
#include "UI/Win32/W32_VCView.h"
#include "OS/Win/Win_Str.h"
#include "UI/Win32/W32_Colors.h"
#include "UI/Win32/W32_Icons.h"
#include <algorithm>
#include <limits.h>
#include <richedit.h>
#include <string.h>

/*** DEFINES                  ***/
#define VCVIEW_CLASS            L"WeldVCView"

#define ID_BROWSE               100
#define ID_VC                   101

/* Sizes (before scaling) */
#define GAP                     2
#define MARGIN                  6
#define CTRL_HEIGHT             24
#define TOOL_BUTTON_WIDTH       26
#define COMBO_WIDTH             150
#define COMBO_LIST_HEIGHT       300
#define DIVIDER_HEIGHT          6
#define MIN_PART_HEIGHT         50      // Of the tree and the console

#define CONSOLE_SHARE           0.25

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/
static struct W32TreeRow *TreeRow(t_UIVCVRow *Row);

/*** VARIABLE DEFINITIONS     ***/
static const struct W32TreeColumn m_Columns[]=
{
    {L"Name",300,false,false,true},
    {L"Location",200,false,false,true},
    {L"Status",150,false,false,true},
    {L"Extra",150,false,true,true},
};

/*******************************************************************************
 * NAME:
 *    TreeRow
 *
 * SYNOPSIS:
 *    static struct W32TreeRow *TreeRow(t_UIVCVRow *Row);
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
static struct W32TreeRow *TreeRow(t_UIVCVRow *Row)
{
    return reinterpret_cast<struct W32TreeRow *>(Row);
}

/*******************************************************************************
 * NAME:
 *    UIVCView::UIVCView
 *
 * SYNOPSIS:
 *    UIVCView::UIVCView(struct UIMainWindow *NewWin,uintptr_t NewID);
 *    UIVCView::~UIVCView();
 *    bool UIVCView::Create(void);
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
 *    UIVCV_Alloc()
 ******************************************************************************/
UIVCView::UIVCView(struct UIMainWindow *NewWin,uintptr_t NewID)
{
    Win=NULL;
    ID=NewID;
    MainWin=NewWin;
    LocationLabel=NULL;
    Location=NULL;
    Browse=NULL;
    VCLabel=NULL;
    VCCombo=NULL;
    Console=NULL;
    ToolTips=NULL;
    ConsoleVisible=true;
    ConsoleShare=CONSOLE_SHARE;
    DividerTop=0;
    DividerBottom=0;
    TreeTop=0;
    Dragging=false;
}

UIVCView::~UIVCView()
{
    /* Anything the windows send while they are being freed must not reach the
       doc (which is being deleted too) */
    ID=0;
    if(Win!=NULL)
        DestroyWindow(Win);
}

bool UIVCView::Create(void)
{
    HWND NewWin;

    if(!W32_RegisterClass(VCVIEW_CLASS,WindowProc,0,IDC_ARROW,
            (HBRUSH)(COLOR_BTNFACE+1)))
    {
        return false;
    }
    NewWin=W32_MakeWindow(MainWin->Win,VCVIEW_CLASS,L"",WS_CLIPCHILDREN,
            WS_EX_CONTROLPARENT,0,this);
    if(NewWin==NULL)
        return false;
    Win=NewWin;
    ToolTips=W32_MakeToolTips(Win);

    LocationLabel=W32_MakeWindow(Win,L"STATIC",L"Location:",WS_VISIBLE|
            SS_CENTERIMAGE,0,0);
    Location=W32_MakeWindow(Win,L"EDIT",L"",WS_VISIBLE|WS_TABSTOP|
            ES_AUTOHSCROLL|ES_READONLY,WS_EX_CLIENTEDGE,0);
    Browse=W32_MakeWindow(Win,L"BUTTON",L"Browse",WS_VISIBLE|WS_TABSTOP|
            BS_ICON,0,ID_BROWSE);
    VCLabel=W32_MakeWindow(Win,L"STATIC",L"Version control:",WS_VISIBLE|
            SS_CENTERIMAGE,0,0);
    VCCombo=W32_MakeWindow(Win,L"COMBOBOX",L"",WS_VISIBLE|WS_TABSTOP|
            WS_VSCROLL|CBS_DROPDOWNLIST,0,ID_VC);
    if(!MsgBar.Create(Win) || !Tree.Create(Win,1,this))
        return false;
    Console=W32_MakeWindow(Win,MSFTEDIT_CLASS,L"",WS_VISIBLE|WS_TABSTOP|
            WS_VSCROLL|WS_HSCROLL|ES_MULTILINE|ES_READONLY|ES_AUTOVSCROLL|
            ES_AUTOHSCROLL|ES_NOHIDESEL,WS_EX_CLIENTEDGE,0);
    if(LocationLabel==NULL || Location==NULL || Browse==NULL ||
            VCLabel==NULL || VCCombo==NULL || Console==NULL)
    {
        return false;
    }

    SendMessageW(Browse,BM_SETIMAGE,IMAGE_ICON,
            (LPARAM)W32Icon_Get(e_W32Icon_Folder));
    W32_SetToolTip(ToolTips,Browse,L"Pick a different folder");
    SendMessageW(Console,WM_SETFONT,(WPARAM)W32_GetFixedFont(),FALSE);
    SendMessageW(Console,EM_EXLIMITTEXT,0,INT_MAX);
    Tree.SetColumns(m_Columns,sizeof(m_Columns)/sizeof(m_Columns[0]));
    return true;
}

/*******************************************************************************
 * NAME:
 *    UIVCView::Layout
 *
 * SYNOPSIS:
 *    void UIVCView::Layout(void);
 *    void UIVCView::DragDivider(int y);
 *    void UIVCView::ShowConsole(bool Show);
 *
 * PARAMETERS:
 *    y [I] -- Where the mouse has dragged the divider to
 *    Show [I] -- Show the console
 *
 * FUNCTION:
 *    Layout() moves everything to where it goes.  DragDivider() changes how
 *    much room the tree and the console get.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIVCView::Layout(void)
{
    RECT Client;
    int Button;
    int Margin;
    int Space;
    int Ctrl;
    int Gap;
    int Bar;
    int w;
    int x;
    int y;

    GetClientRect(Win,&Client);
    if(Client.right<=0 || Client.bottom<=0)
        return;
    Gap=W32_Scale(GAP);
    Margin=W32_Scale(MARGIN);
    Ctrl=W32_Scale(CTRL_HEIGHT);
    Button=W32_Scale(TOOL_BUTTON_WIDTH);

    /* The location box gets what is left on the top row */
    x=Client.right-W32_Scale(COMBO_WIDTH);
    W32_MoveWindow(VCCombo,x,0,W32_Scale(COMBO_WIDTH),
            W32_Scale(COMBO_LIST_HEIGHT));
    w=W32_GetTextWidth(W32_GetUIFont(),L"Version control:");
    x-=w+Margin;
    W32_MoveWindow(VCLabel,x,0,w,Ctrl);
    x-=Button+Margin;
    W32_MoveWindow(Browse,x,0,Button,Ctrl);
    w=W32_GetTextWidth(W32_GetUIFont(),L"Location:");
    W32_MoveWindow(LocationLabel,Gap,0,w,Ctrl);
    W32_MoveWindow(Location,w+Margin,0,std::max(0,x-Gap-w-Margin),Ctrl);

    y=Ctrl+Gap;
    Bar=MsgBar.GetHeight(Client.right);
    W32_MoveWindow(MsgBar.Win,0,y,Client.right,Bar);
    if(Bar>0)
        y+=Bar+Gap;

    TreeTop=y;
    Space=std::max(0,(int)Client.bottom-y);
    if(!ConsoleVisible)
    {
        DividerTop=Client.bottom;
        DividerBottom=Client.bottom;
        W32_MoveWindow(Tree.Lists[0],0,y,Client.right,Space);
        return;
    }
    Space=std::max(0,Space-W32_Scale(DIVIDER_HEIGHT));
    DividerTop=y+Space-(int)(Space*ConsoleShare);
    DividerBottom=DividerTop+W32_Scale(DIVIDER_HEIGHT);
    W32_MoveWindow(Tree.Lists[0],0,y,Client.right,DividerTop-y);
    W32_MoveWindow(Console,0,DividerBottom,Client.right,
            std::max(0,(int)Client.bottom-DividerBottom));
}

void UIVCView::DragDivider(int y)
{
    RECT Client;
    double Min;
    int Space;

    GetClientRect(Win,&Client);
    Space=Client.bottom-TreeTop-W32_Scale(DIVIDER_HEIGHT);
    if(Space<=0)
        return;
    Min=std::min(0.5,(double)W32_Scale(MIN_PART_HEIGHT)/Space);
    ConsoleShare=(double)(Client.bottom-y-W32_Scale(DIVIDER_HEIGHT)/2)/Space;
    ConsoleShare=std::max(Min,std::min(ConsoleShare,1.0-Min));
    Layout();
}

void UIVCView::ShowConsole(bool Show)
{
    ConsoleVisible=Show;
    ShowWindow(Console,Show?SW_SHOWNA:SW_HIDE);
    Layout();
}

/*******************************************************************************
 * NAME:
 *    UIVCView::SetVCList
 *
 * SYNOPSIS:
 *    void UIVCView::SetVCList(const std::vector<std::string> &Names,
 *          int Current);
 *    void UIVCView::VCPicked(void);
 *
 * PARAMETERS:
 *    Names [I] -- The version control systems that can be used
 *    Current [I] -- The index of the one being used
 *
 * FUNCTION:
 *    SetVCList() fills in the list of version control systems.  VCPicked()
 *    tells the program that the user picked a different one.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIVCView::SetVCList(const std::vector<std::string> &Names,int Current)
{
    size_t r;

    SendMessageW(VCCombo,CB_RESETCONTENT,0,0);
    for(r=0;r<Names.size();r++)
    {
        SendMessageW(VCCombo,CB_ADDSTRING,0,
                (LPARAM)Win_UTF8ToWide(Names[r]).c_str());
    }
    SendMessageW(VCCombo,CB_SETCURSEL,Current,0);
    CurrentVC=W32_GetText(VCCombo);
}

void UIVCView::VCPicked(void)
{
    struct UIVCVEvent Event;
    std::string Name;

    Name=W32_GetText(VCCombo);
    if(Name.empty() || Name==CurrentVC)
        return;
    CurrentVC=Name;
    Event.EventType=e_UIVCVEvent_VCChanged;
    Event.Info.Text=Name.c_str();
    SendEvent(Event);
}

/*******************************************************************************
 * NAME:
 *    UIVCView::SendEvent
 *
 * SYNOPSIS:
 *    void UIVCView::SendEvent(struct UIVCVEvent &Event);
 *    void UIVCView::TreeActivated(int List,struct W32TreeRow *Row);
 *    void UIVCView::TreeSelectionChanged(int List);
 *    void UIVCView::TreeGotFocus(int List);
 *    void UIVCView::ShowContextMenu(int List,LPARAM Pos);
 *    void UIVCView::TreeDeletePressed(int List);
 *
 * PARAMETERS:
 *    Event [I/O] -- The event (ID and View are filled in)
 *    List [I] -- The list in the tree (there is only one)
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
void UIVCView::SendEvent(struct UIVCVEvent &Event)
{
    Event.ID=ID;
    Event.View=this;
    VCV_Event(&Event);
}

void UIVCView::TreeActivated(int List,struct W32TreeRow *Row)
{
    struct UIVCVEvent Event;

    (void)List;
    Event.EventType=e_UIVCVEvent_RowActivated;
    Event.Info.RowID=Row->ID;
    SendEvent(Event);
}

void UIVCView::TreeSelectionChanged(int List)
{
    struct UIVCVEvent Event;

    (void)List;
    Event.EventType=e_UIVCVEvent_SelectionChanged;
    SendEvent(Event);
}

void UIVCView::TreeGotFocus(int List)
{
    (void)List;
}

void UIVCView::ShowContextMenu(int List,LPARAM Pos)
{
    static const e_CmdType Cmds[]=
    {
        e_Cmd_VCCompare,e_CmdMAX,e_Cmd_VCCommit,e_Cmd_VCUpdate,
        e_Cmd_VCPush,e_CmdMAX,e_Cmd_VCAdd,e_Cmd_VCRemove,e_Cmd_VCRevert,
        e_Cmd_VCResolve,e_Cmd_VCUnstage,e_CmdMAX,e_Cmd_OpenExternal,
        e_Cmd_CopyFullPath,
    };

    SetFocus(Tree.Lists[List]);
    /* Make sure the commands are for what was just clicked on */
    TreeSelectionChanged(List);
    MainWin->RunContextMenu(Tree.Lists[List],Pos,Cmds,
            sizeof(Cmds)/sizeof(Cmds[0]));
}

void UIVCView::TreeDeletePressed(int List)
{
    (void)List;
}

/*******************************************************************************
 * NAME:
 *    UIVCView::WindowProc
 *
 * SYNOPSIS:
 *    static LRESULT CALLBACK UIVCView::WindowProc(HWND Win,UINT Msg,
 *          WPARAM wParam,LPARAM lParam);
 *    LRESULT UIVCView::HandleMessage(UINT Msg,WPARAM wParam,LPARAM lParam);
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
LRESULT CALLBACK UIVCView::WindowProc(HWND Win,UINT Msg,WPARAM wParam,
        LPARAM lParam)
{
    struct UIVCView *This;

    This=(struct UIVCView *)W32_GetWindowObject(Win,Msg,lParam);
    if(This==NULL || This->Win==NULL || This->ID==0)
        return DefWindowProcW(Win,Msg,wParam,lParam);
    return This->HandleMessage(Msg,wParam,lParam);
}

LRESULT UIVCView::HandleMessage(UINT Msg,WPARAM wParam,LPARAM lParam)
{
    struct UIVCVEvent Event;
    LRESULT Result;
    POINT Pos;

    switch(Msg)
    {
        case WM_SIZE:
            Layout();
        return 0;
        case WM_SETFOCUS:
            SetFocus(Tree.Lists[0]);
        return 0;
        case WM_NOTIFY:
            if(Tree.OnNotify((NMHDR *)lParam,Result))
                return Result;
        break;
        case WM_CONTEXTMENU:
            if((HWND)wParam==Tree.Lists[0])
            {
                ShowContextMenu(0,lParam);
                return 0;
            }
        break;
        case WM_COMMAND:
            if(LOWORD(wParam)==ID_BROWSE && HIWORD(wParam)==BN_CLICKED)
            {
                SetFocus(Tree.Lists[0]);
                Event.EventType=e_UIVCVEvent_BrowseClicked;
                SendEvent(Event);
            }
            else if(LOWORD(wParam)==ID_VC && HIWORD(wParam)==CBN_SELCHANGE)
            {
                VCPicked();
            }
        return 0;
        case WM_SETCURSOR:
            GetCursorPos(&Pos);
            ScreenToClient(Win,&Pos);
            if((HWND)wParam==Win && Pos.y>=DividerTop && Pos.y<DividerBottom)
            {
                SetCursor(LoadCursorW(NULL,IDC_SIZENS));
                return TRUE;
            }
        break;
        case WM_LBUTTONDOWN:
            if(GET_Y_LPARAM(lParam)>=DividerTop &&
                    GET_Y_LPARAM(lParam)<DividerBottom)
            {
                Dragging=true;
                SetCapture(Win);
            }
        return 0;
        case WM_MOUSEMOVE:
            if(Dragging)
                DragDivider(GET_Y_LPARAM(lParam));
        return 0;
        case WM_LBUTTONUP:
            if(Dragging)
                ReleaseCapture();
        return 0;
        case WM_CAPTURECHANGED:
            Dragging=false;
        return 0;
        case W32M_MSGBAR_RESIZE:
            Layout();
        return 0;
        case W32M_MSGBAR_BUTTON:
            SetFocus(Tree.Lists[0]);
            Event.EventType=e_UIVCVEvent_MessageButton;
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
 *    UIVCV_Alloc
 *
 * SYNOPSIS:
 *    t_UIVCView *UIVCV_Alloc(t_UIMainWindow *Win,uintptr_t ID);
 *    void UIVCV_Free(t_UIVCView *View);
 *    t_UITabContent *UIVCV_GetTabContent(t_UIVCView *View);
 *
 * PARAMETERS:
 *    Win [I] -- The main window
 *    ID [I] -- The ID to send back with events
 *    View [I] -- The view
 *
 * FUNCTION:
 *    Makes / frees a version control view and gets what to put in a tab.
 *
 * RETURNS:
 *    The new view (NULL on error) / the tab content.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
t_UIVCView *UIVCV_Alloc(t_UIMainWindow *Win,uintptr_t ID)
{
    struct UIVCView *View;

    View=new struct UIVCView(Win,ID);
    if(!View->Create())
    {
        delete View;
        return NULL;
    }
    return View;
}

void UIVCV_Free(t_UIVCView *View)
{
    delete View;
}

t_UITabContent *UIVCV_GetTabContent(t_UIVCView *View)
{
    return reinterpret_cast<t_UITabContent *>(View->Win);
}

/*******************************************************************************
 * NAME:
 *    UIVCV_SetLocation
 *
 * SYNOPSIS:
 *    void UIVCV_SetLocation(t_UIVCView *View,const char *Location);
 *    void UIVCV_SetVCList(t_UIVCView *View,
 *          const std::vector<std::string> &Names,int Current);
 *    void UIVCV_ShowConsole(t_UIVCView *View,bool Show);
 *    void UIVCV_AddConsoleText(t_UIVCView *View,e_UIVCVConsoleType Type,
 *          const std::string &Text);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Location [I] -- The folder being shown
 *    Names [I] -- The version control systems that can be used here
 *    Current [I] -- The one being used (-1 for none)
 *    Show [I] -- Show the console
 *    Type [I] -- The type of console text (changes the colour)
 *    Text [I] -- The text to add
 *
 * FUNCTION:
 *    Header / console functions.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIVCV_SetLocation(t_UIVCView *View,const char *Location)
{
    W32_SetText(View->Location,Location);
}

void UIVCV_SetVCList(t_UIVCView *View,const std::vector<std::string> &Names,
        int Current)
{
    View->SetVCList(Names,Current);
}

void UIVCV_ShowConsole(t_UIVCView *View,bool Show)
{
    View->ShowConsole(Show);
}

void UIVCV_AddConsoleText(t_UIVCView *View,e_UIVCVConsoleType Type,
        const std::string &Text)
{
    CHARFORMAT2W Format;
    CHARRANGE Range;

    memset(&Format,0,sizeof(Format));
    Format.cbSize=sizeof(Format);
    Format.dwMask=CFM_BOLD|CFM_COLOR;
    Format.crTextColor=GetSysColor(COLOR_WINDOWTEXT);
    switch(Type)
    {
        case e_UIVCVConsole_Command:
            Format.dwEffects=CFE_BOLD;
        break;
        case e_UIVCVConsole_Error:
            Format.crTextColor=W32COLOR_CONSOLE_ERROR;
        break;
        case e_UIVCVConsole_Output:
        case e_UIVCVConsoleMAX:
        default:
        break;
    }

    /* The format is used for text that is added at the cursor */
    Range.cpMin=INT_MAX;
    Range.cpMax=INT_MAX;
    SendMessageW(View->Console,EM_EXSETSEL,0,(LPARAM)&Range);
    SendMessageW(View->Console,EM_SETCHARFORMAT,SCF_SELECTION,
            (LPARAM)&Format);
    SendMessageW(View->Console,EM_REPLACESEL,FALSE,
            (LPARAM)Win_UTF8ToWide(Text).c_str());
    SendMessageW(View->Console,WM_VSCROLL,SB_BOTTOM,0);
}

/*******************************************************************************
 * NAME:
 *    UIVCV_AddRow
 *
 * SYNOPSIS:
 *    t_UIVCVRow *UIVCV_AddRow(t_UIVCView *View,t_UIVCVRow *Parent,
 *          uintptr_t RowID);
 *    void UIVCV_SetRow(t_UIVCView *View,t_UIVCVRow *Row,
 *          const struct UIVCVRowInfo &Info);
 *    void UIVCV_ClearRows(t_UIVCView *View);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Parent [I] -- The parent row (NULL for a top level row)
 *    RowID [I] -- An ID to send back with events about this row
 *    Row [I] -- The row
 *    Info [I] -- What to show
 *
 * FUNCTION:
 *    Row functions.
 *
 * RETURNS:
 *    The new row (UIVCV_AddRow()).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
t_UIVCVRow *UIVCV_AddRow(t_UIVCView *View,t_UIVCVRow *Parent,
        uintptr_t RowID)
{
    return reinterpret_cast<t_UIVCVRow *>(View->Tree.AddRow(TreeRow(Parent),
            INT_MAX,RowID));
}

void UIVCV_SetRow(t_UIVCView *View,t_UIVCVRow *Row,
        const struct UIVCVRowInfo &Info)
{
    struct W32TreeCells *Cells;

    Cells=&TreeRow(Row)->Cells[0];
    Cells->Text[0]=Win_UTF8ToWide(Info.Name);
    Cells->Text[1]=Win_UTF8ToWide(Info.Location);
    Cells->Text[2]=Win_UTF8ToWide(Info.Status);
    Cells->Text[3]=Win_UTF8ToWide(Info.Extra);
    if(Info.IsPlaceholder)
        Cells->Icon=W32TREE_NO_ICON;
    else if(Info.IsDir)
        Cells->Icon=e_W32Icon_Folder;
    else
        Cells->Icon=e_W32Icon_PageWhite;
    Cells->Color=W32Color_StateText(Info.State);
    Cells->Font=W32Color_StateFont(Info.State);
    View->Tree.RowChanged(TreeRow(Row));
}

void UIVCV_ClearRows(t_UIVCView *View)
{
    View->Tree.ClearRows();
}

/*******************************************************************************
 * NAME:
 *    UIVCV_ExpandRow
 *
 * SYNOPSIS:
 *    void UIVCV_ExpandRow(t_UIVCView *View,t_UIVCVRow *Row,bool Expand);
 *    void UIVCV_SetCurrentRow(t_UIVCView *View,t_UIVCVRow *Row);
 *    void UIVCV_GoToRow(t_UIVCView *View,t_UIVCVRow *Row);
 *    std::vector<uintptr_t> UIVCV_GetSelectedRows(t_UIVCView *View);
 *    uintptr_t UIVCV_GetCurrentRow(t_UIVCView *View);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Row [I] -- The row
 *    Expand [I] -- Expand (true) or collapse (false)
 *
 * FUNCTION:
 *    Tree navigation / selection functions.  UIVCV_GoToRow() makes a row
 *    the only selected row and makes sure the user can see it (expanding
 *    its parents and scrolling).
 *
 * RETURNS:
 *    The selected rows / current row (0 for none).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIVCV_ExpandRow(t_UIVCView *View,t_UIVCVRow *Row,bool Expand)
{
    struct W32TreeRow *Up;

    View->Tree.ExpandRow(TreeRow(Row),Expand);
    if(Expand)
        for(Up=TreeRow(Row)->Parent;Up!=NULL;Up=Up->Parent)
            View->Tree.ExpandRow(Up,true);
}

void UIVCV_SetCurrentRow(t_UIVCView *View,t_UIVCVRow *Row)
{
    View->Tree.GoToRow(TreeRow(Row));
}

void UIVCV_GoToRow(t_UIVCView *View,t_UIVCVRow *Row)
{
    View->Tree.GoToRow(TreeRow(Row));
}

std::vector<uintptr_t> UIVCV_GetSelectedRows(t_UIVCView *View)
{
    std::vector<struct W32TreeRow *> Rows;
    std::vector<uintptr_t> Ret;
    size_t r;

    Rows=View->Tree.GetSelectedRows();
    for(r=0;r<Rows.size();r++)
        Ret.push_back(Rows[r]->ID);
    return Ret;
}

uintptr_t UIVCV_GetCurrentRow(t_UIVCView *View)
{
    struct W32TreeRow *Row;

    Row=View->Tree.GetCurrentRow();
    return Row==NULL?0:Row->ID;
}

/*******************************************************************************
 * NAME:
 *    UIVCV_ShowMessage
 *
 * SYNOPSIS:
 *    void UIVCV_ShowMessage(t_UIVCView *View,const struct UIMessage &Msg);
 *    void UIVCV_ClearMessage(t_UIVCView *View,int MsgID);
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
void UIVCV_ShowMessage(t_UIVCView *View,const struct UIMessage &Msg)
{
    View->MsgBar.ShowMessage(Msg);
}

void UIVCV_ClearMessage(t_UIVCView *View,int MsgID)
{
    View->MsgBar.ClearMessage(MsgID);
}
