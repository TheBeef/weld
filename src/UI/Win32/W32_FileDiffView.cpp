/*******************************************************************************
 * FILENAME:
 *    W32_FileDiffView.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Win32 version of the view for comparing files.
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
#include "UI/Win32/W32_FileDiffView.h"
#include "OS/Win/Win_Str.h"
#include "UI/Win32/W32_Icons.h"
#include <algorithm>
#include <regex>

/*** DEFINES                  ***/
#define FILEDIFFVIEW_CLASS      L"WeldFileDiffView"

/* Control ID's (the ones for each pane have the pane number added) */
#define ID_PATH                 100
#define ID_OPEN                 110
#define ID_SAVE                 120
#define ID_FIND                 200     // + e_W32FindCtrlType

/* Sizes (before scaling) */
#define GAP                     2
#define CTRL_HEIGHT             24
#define TOOL_BUTTON_WIDTH       26
#define FIND_MARGIN             4
#define FIND_TEXT_MIN           120
#define BUTTON_PADDING          10
#define CHECKBOX_PADDING        24      // The box and the space around it
#define MIN_PANE_WIDTH          60

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/
struct FindCtrlInfo
{
    const wchar_t *Class;
    const wchar_t *Text;
    DWORD Style;
    int Icon;               // e_W32IconType or -1 for none
};

/*** FUNCTION PROTOTYPES      ***/
static bool PaneOK(t_UIFileDiffView *View,int Pane);
static bool IsWholeWord(const std::wstring &Text,int Start,int End);
static bool FindInLine(const std::wstring &Text,const std::wstring &Needle,
        const struct UIFDVFindOptions &Opts,int From,int Limit,
        bool Backwards,int &Start,int &End);
static bool FindRegExInLine(const std::wstring &Text,const std::wregex &RE,
        const struct UIFDVFindOptions &Opts,int From,int Limit,
        bool Backwards,int &Start,int &End);

/*** VARIABLE DEFINITIONS     ***/
/* In the same order as e_W32FindCtrlType */
static const struct FindCtrlInfo m_FindCtrls[e_W32FindCtrlMAX]=
{
    {L"STATIC",L"Find:",SS_CENTERIMAGE,-1},
    {L"EDIT",L"",WS_TABSTOP|ES_AUTOHSCROLL,-1},
    {L"BUTTON",L"Previous",WS_TABSTOP,e_W32Icon_ArrowUp},
    {L"BUTTON",L"Next",WS_TABSTOP,e_W32Icon_ArrowDown},
    {L"BUTTON",L"Match case",WS_TABSTOP|BS_AUTOCHECKBOX,-1},
    {L"BUTTON",L"Whole word",WS_TABSTOP|BS_AUTOCHECKBOX,-1},
    {L"BUTTON",L"Regular expression",WS_TABSTOP|BS_AUTOCHECKBOX,-1},
    {L"BUTTON",L"Wrap around",WS_TABSTOP|BS_AUTOCHECKBOX,-1},
    {L"BUTTON",L"Close",WS_TABSTOP|BS_ICON,e_W32Icon_Cross},
    {L"STATIC",L"Replace with:",SS_CENTERIMAGE,-1},
    {L"EDIT",L"",WS_TABSTOP|ES_AUTOHSCROLL,-1},
    {L"BUTTON",L"Replace",WS_TABSTOP,-1},
    {L"BUTTON",L"Replace All",WS_TABSTOP,-1},
    {L"STATIC",L"",SS_CENTERIMAGE|SS_NOPREFIX,-1},
};

/*******************************************************************************
 * NAME:
 *    PaneOK
 *
 * SYNOPSIS:
 *    static bool PaneOK(t_UIFileDiffView *View,int Pane);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Pane [I] -- A pane number
 *
 * FUNCTION:
 *    Checks a pane number is valid.
 *
 * RETURNS:
 *    true -- It's valid
 *    false -- It's not
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static bool PaneOK(t_UIFileDiffView *View,int Pane)
{
    return View!=NULL && Pane>=0 && Pane<View->NumPanes;
}

/*******************************************************************************
 * NAME:
 *    UIFileDiffView::UIFileDiffView
 *
 * SYNOPSIS:
 *    UIFileDiffView::UIFileDiffView(struct UIMainWindow *NewWin,
 *          uintptr_t NewID);
 *    UIFileDiffView::~UIFileDiffView();
 *
 * PARAMETERS:
 *    NewWin [I] -- The main window
 *    NewID [I] -- The ID to send back with events
 *
 * FUNCTION:
 *    Sets up / frees the view.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    UIFDV_Alloc()
 ******************************************************************************/
UIFileDiffView::UIFileDiffView(struct UIMainWindow *NewWin,uintptr_t NewID)
{
    int r;

    Win=NULL;
    ID=NewID;
    MainWin=NewWin;
    NumPanes=2;
    Zoom=0;
    InScroll=false;
    ToolTips=NULL;
    FindVisible=false;
    ReplaceVisible=false;
    LastFocus=0;
    Settings.UseSystemFont=true;
    Settings.FontSize=0;
    Settings.IndentWidth=8;
    Settings.InsertSpaces=false;
    Settings.ShowLineNumbers=true;
    Settings.ShowWhitespace=false;
    Settings.HighlightCurrentLine=false;
    Settings.WrapLines=false;
    Settings.ShowOverviewMap=true;
    for(r=0;r<UIFDV_MAX_PANES;r++)
    {
        Path[r]=NULL;
        OpenBtn[r]=NULL;
        SaveBtn[r]=NULL;
        Status[r]=NULL;
        PaneShare[r]=0;
    }
    for(r=0;r<e_W32FindCtrlMAX;r++)
        Find[r]=NULL;
}

UIFileDiffView::~UIFileDiffView()
{
    /* Anything the windows send while they are being freed must not reach the
       doc (which is being deleted too) */
    ID=0;
    if(Win!=NULL)
        DestroyWindow(Win);
}

/*******************************************************************************
 * NAME:
 *    UIFileDiffView::Create
 *
 * SYNOPSIS:
 *    bool UIFileDiffView::Create(void);
 *    bool UIFileDiffView::CreatePane(int Pane);
 *    bool UIFileDiffView::CreateFindBar(void);
 *
 * PARAMETERS:
 *    Pane [I] -- The pane to make
 *
 * FUNCTION:
 *    Makes the view, one of the panes, or the find bar.
 *
 * RETURNS:
 *    true -- Things worked out
 *    false -- There was an error
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool UIFileDiffView::Create(void)
{
    HWND NewWin;
    int p;

    if(!W32_RegisterClass(FILEDIFFVIEW_CLASS,WindowProc,0,IDC_ARROW,
            (HBRUSH)(COLOR_BTNFACE+1)))
    {
        return false;
    }
    NewWin=W32_MakeWindow(MainWin->Win,FILEDIFFVIEW_CLASS,L"",WS_CLIPCHILDREN,
            WS_EX_CONTROLPARENT,0,this);
    if(NewWin==NULL)
        return false;
    Win=NewWin;
    ToolTips=W32_MakeToolTips(Win);
    if(!MsgBar.Create(Win))
        return false;
    for(p=0;p<UIFDV_MAX_PANES;p++)
        if(!CreatePane(p))
            return false;
    for(p=0;p<UIFDV_MAX_PANES-1;p++)
        if(!Link[p].Create(Win,this,&Text[p],&Text[p+1],p))
            return false;
    if(!CreateFindBar())
        return false;
    ApplySettings();
    SetNumPanes(2);
    return true;
}

bool UIFileDiffView::CreatePane(int Pane)
{
    static const e_CmdType ContextCmds[]=
    {
        e_Cmd_PushLeft,e_Cmd_PushRight,e_Cmd_PullLeft,e_Cmd_PullRight,
        e_CmdMAX,
        e_Cmd_CopyLeftUp,e_Cmd_CopyLeftDown,e_Cmd_CopyRightUp,
        e_Cmd_CopyRightDown,e_Cmd_DeleteChange,
        e_CmdMAX,
        e_Cmd_AddSyncPoint,e_Cmd_ClearSyncPoints,
        e_CmdMAX,
        e_Cmd_CopyFullPath,e_Cmd_OpenFolder,
    };

    Path[Pane]=W32_MakeWindow(Win,L"EDIT",L"",WS_TABSTOP|ES_AUTOHSCROLL,
            WS_EX_CLIENTEDGE,ID_PATH+Pane);
    OpenBtn[Pane]=W32_MakeWindow(Win,L"BUTTON",L"Open",WS_TABSTOP|BS_ICON,0,
            ID_OPEN+Pane);
    SaveBtn[Pane]=W32_MakeWindow(Win,L"BUTTON",L"Save",WS_TABSTOP|BS_ICON|
            WS_DISABLED,0,ID_SAVE+Pane);
    if(!Text[Pane].Create(Win,MainWin,this,Pane) ||
            !Map[Pane].Create(Win,&Text[Pane]))
    {
        return false;
    }
    Status[Pane]=W32_MakeWindow(Win,L"STATIC",L"",SS_LEFTNOWORDWRAP|
            SS_NOPREFIX|SS_CENTERIMAGE,0,0);
    if(Path[Pane]==NULL || OpenBtn[Pane]==NULL || SaveBtn[Pane]==NULL ||
            Status[Pane]==NULL)
    {
        return false;
    }

    SendMessageW(Path[Pane],EM_SETCUEBANNER,TRUE,(LPARAM)L"<unnamed>");
    SendMessageW(OpenBtn[Pane],BM_SETIMAGE,IMAGE_ICON,
            (LPARAM)W32Icon_Get(e_W32Icon_FolderPage));
    SendMessageW(SaveBtn[Pane],BM_SETIMAGE,IMAGE_ICON,
            (LPARAM)W32Icon_Get(e_W32Icon_Disk));
    W32_SetToolTip(ToolTips,OpenBtn[Pane],L"Open another file in this pane");
    W32_SetToolTip(ToolTips,SaveBtn[Pane],L"Save this file");
    Text[Pane].SetContextCmds(ContextCmds,
            sizeof(ContextCmds)/sizeof(ContextCmds[0]));
    return true;
}

bool UIFileDiffView::CreateFindBar(void)
{
    int c;

    for(c=0;c<e_W32FindCtrlMAX;c++)
    {
        const struct FindCtrlInfo &Ctrl=m_FindCtrls[c];
        Find[c]=W32_MakeWindow(Win,Ctrl.Class,Ctrl.Text,Ctrl.Style,
                (c==e_W32FindCtrl_FindText || c==e_W32FindCtrl_ReplaceText)?
                WS_EX_CLIENTEDGE:0,ID_FIND+c);
        if(Find[c]==NULL)
            return false;
        if(Ctrl.Icon>=0)
        {
            SendMessageW(Find[c],BM_SETIMAGE,IMAGE_ICON,
                    (LPARAM)W32Icon_Get((e_W32IconType)Ctrl.Icon));
        }
    }
    SendMessageW(Find[e_W32FindCtrl_WrapAround],BM_SETCHECK,BST_CHECKED,0);
    W32_SetToolTip(ToolTips,Find[e_W32FindCtrl_Close],L"Close");
    return true;
}

/*******************************************************************************
 * NAME:
 *    UIFileDiffView::Layout
 *
 * SYNOPSIS:
 *    void UIFileDiffView::Layout(void);
 *    void UIFileDiffView::LayoutPane(int Pane,int x,int y,int Width,
 *          int Height);
 *    int UIFileDiffView::LayoutFindBar(int Width,int Bottom);
 *    int UIFileDiffView::PanesWidth(void);
 *
 * PARAMETERS:
 *    Pane [I] -- The pane to move
 *    x [I] -- The left edge of the pane
 *    y [I] -- The top of the pane
 *    Width [I] -- The width of the pane / the view
 *    Height [I] -- The height of the pane
 *    Bottom [I] -- The bottom of the view
 *
 * FUNCTION:
 *    Moves everything to where it goes.  PanesWidth() gets the room there is
 *    for the panes after the link maps have been taken off.
 *
 * RETURNS:
 *    The top of the find bar (LayoutFindBar()) / the width (PanesWidth()).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIFileDiffView::Layout(void)
{
    RECT Client;
    int Top;
    int Bottom;
    int Width;
    int Space;
    int p;
    int x;

    GetClientRect(Win,&Client);
    if(Client.right<=0 || Client.bottom<=0)
        return;

    Top=MsgBar.GetHeight(Client.right);
    W32_MoveWindow(MsgBar.Win,0,0,Client.right,Top);
    if(Top>0)
        Top+=W32_Scale(GAP);
    Bottom=LayoutFindBar(Client.right,Client.bottom);
    if(Bottom<Top)
        Bottom=Top;

    Space=PanesWidth();
    x=0;
    for(p=0;p<NumPanes;p++)
    {
        /* The last one gets what is left so there isn't a gap */
        Width=(int)(PaneShare[p]*Space+0.5);
        if(p==NumPanes-1)
            Width=Client.right-x;
        LayoutPane(p,x,Top,std::max(0,Width),Bottom-Top);
        x+=Width;
        if(p<NumPanes-1)
        {
            W32_MoveWindow(Link[p].Win,x,Top,W32_Scale(W32LINKMAP_WIDTH),
                    Bottom-Top);
            x+=W32_Scale(W32LINKMAP_WIDTH);
        }
    }
    for(p=0;p<UIFDV_MAX_PANES-1;p++)
        Link[p].Redraw();
}

void UIFileDiffView::LayoutPane(int Pane,int x,int y,int Width,int Height)
{
    int StatusHeight;
    int MapWidth;
    int Button;
    int Ctrl;
    int Body;
    int Gap;

    Gap=W32_Scale(GAP);
    Ctrl=W32_Scale(CTRL_HEIGHT);
    Button=W32_Scale(TOOL_BUTTON_WIDTH);
    StatusHeight=W32_GetFontHeight(W32_GetUIFont())+Gap;
    MapWidth=Settings.ShowOverviewMap?W32_Scale(W32CHUNKMAP_WIDTH):0;
    Body=std::max(0,Height-Ctrl-StatusHeight-Gap*2);

    W32_MoveWindow(Path[Pane],x,y,std::max(0,Width-Button*2-Gap),Ctrl);
    W32_MoveWindow(OpenBtn[Pane],x+Width-Button*2,y,Button,Ctrl);
    W32_MoveWindow(SaveBtn[Pane],x+Width-Button,y,Button,Ctrl);
    y+=Ctrl+Gap;
    W32_MoveWindow(Text[Pane].Win,x,y,std::max(0,Width-MapWidth),Body);
    W32_MoveWindow(Map[Pane].Win,x+Width-MapWidth,y,MapWidth,Body);
    y+=Body+Gap;
    W32_MoveWindow(Status[Pane],x+Gap,y,std::max(0,Width-Gap),StatusHeight);
}

int UIFileDiffView::LayoutFindBar(int Width,int Bottom)
{
    static const e_W32FindCtrlType Row1[]=
    {
        e_W32FindCtrl_Previous,e_W32FindCtrl_Next,e_W32FindCtrl_MatchCase,
        e_W32FindCtrl_WholeWord,e_W32FindCtrl_RegEx,
        e_W32FindCtrl_WrapAround,
    };
    static const e_W32FindCtrlType Row2[]=
    {
        e_W32FindCtrl_Replace,e_W32FindCtrl_ReplaceAll,
    };
    int Widths[e_W32FindCtrlMAX];
    int LabelWidth;
    int TextWidth;
    int Row2Height;
    int Margin;
    int Ctrl;
    int Used;
    size_t r;
    int c;
    int x;
    int y;

    if(!FindVisible)
        return Bottom;

    Margin=W32_Scale(FIND_MARGIN);
    Ctrl=W32_Scale(CTRL_HEIGHT);
    for(c=0;c<e_W32FindCtrlMAX;c++)
    {
        Widths[c]=W32_GetTextWidth(W32_GetUIFont(),m_FindCtrls[c].Text)+
                W32_Scale(BUTTON_PADDING)*2;
        if((m_FindCtrls[c].Style&BS_TYPEMASK)==BS_AUTOCHECKBOX)
            Widths[c]+=W32_Scale(CHECKBOX_PADDING-BUTTON_PADDING*2);
        else if(m_FindCtrls[c].Icon>=0)
            Widths[c]+=W32_Scale(W32ICON_SIZE);
    }
    LabelWidth=W32_GetTextWidth(W32_GetUIFont(),L"Find:")+Margin;
    if(ReplaceVisible)
    {
        LabelWidth=W32_GetTextWidth(W32_GetUIFont(),L"Replace with:")+
                Margin;
    }

    /* The text box gets what is left on the first row */
    Used=Margin*3+LabelWidth+W32_Scale(TOOL_BUTTON_WIDTH);
    for(r=0;r<sizeof(Row1)/sizeof(Row1[0]);r++)
        Used+=Widths[Row1[r]]+Margin;
    TextWidth=std::max(W32_Scale(FIND_TEXT_MIN),Width-Used);

    /* Without the replace controls the second row is just the status text */
    Row2Height=ReplaceVisible?Ctrl:W32_GetFontHeight(W32_GetUIFont());
    y=Bottom-Ctrl-Row2Height-Margin*2;
    Bottom=y-Margin;

    x=Margin;
    W32_MoveWindow(Find[e_W32FindCtrl_FindLabel],x,y,LabelWidth,Ctrl);
    x+=LabelWidth;
    W32_MoveWindow(Find[e_W32FindCtrl_FindText],x,y,TextWidth,Ctrl);
    x+=TextWidth+Margin;
    for(r=0;r<sizeof(Row1)/sizeof(Row1[0]);r++)
    {
        W32_MoveWindow(Find[Row1[r]],x,y,Widths[Row1[r]],Ctrl);
        x+=Widths[Row1[r]]+Margin;
    }
    W32_MoveWindow(Find[e_W32FindCtrl_Close],Width-Margin-
            W32_Scale(TOOL_BUTTON_WIDTH),y,W32_Scale(TOOL_BUTTON_WIDTH),Ctrl);

    y+=Ctrl+Margin;
    if(!ReplaceVisible)
    {
        W32_MoveWindow(Find[e_W32FindCtrl_Status],Margin+LabelWidth,y,
                std::max(0,Width-LabelWidth-Margin*2),Row2Height);
        return Bottom;
    }
    x=Margin;
    W32_MoveWindow(Find[e_W32FindCtrl_ReplaceLabel],x,y,LabelWidth,Ctrl);
    x+=LabelWidth;
    W32_MoveWindow(Find[e_W32FindCtrl_ReplaceText],x,y,TextWidth,Ctrl);
    x+=TextWidth+Margin;
    for(r=0;r<sizeof(Row2)/sizeof(Row2[0]);r++)
    {
        W32_MoveWindow(Find[Row2[r]],x,y,Widths[Row2[r]],Ctrl);
        x+=Widths[Row2[r]]+Margin;
    }
    W32_MoveWindow(Find[e_W32FindCtrl_Status],x+Margin,y,
            std::max(0,Width-x-Margin*2),Ctrl);
    return Bottom;
}

int UIFileDiffView::PanesWidth(void)
{
    RECT Client;

    GetClientRect(Win,&Client);
    return std::max(1,(int)Client.right-
            (NumPanes-1)*W32_Scale(W32LINKMAP_WIDTH));
}

/*******************************************************************************
 * NAME:
 *    UIFileDiffView::ShowControls
 *
 * SYNOPSIS:
 *    void UIFileDiffView::ShowControls(void);
 *    void UIFileDiffView::SetNumPanes(int Panes);
 *    void UIFileDiffView::EqualPaneWidths(void);
 *
 * PARAMETERS:
 *    Panes [I] -- The number of panes (1-3)
 *
 * FUNCTION:
 *    ShowControls() shows the controls that are being used and hides the
 *    others.  SetNumPanes() sets how many panes there are.  EqualPaneWidths()
 *    makes all the panes the same width (until the user drags a divider).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    UIFileDiffView::LinkDragged()
 ******************************************************************************/
void UIFileDiffView::ShowControls(void)
{
    int Show;
    int p;
    int c;

    for(p=0;p<UIFDV_MAX_PANES;p++)
    {
        Show=(p<NumPanes)?SW_SHOWNA:SW_HIDE;
        ShowWindow(Path[p],Show);
        ShowWindow(OpenBtn[p],Show);
        ShowWindow(SaveBtn[p],Show);
        ShowWindow(Text[p].Win,Show);
        ShowWindow(Status[p],Show);
        ShowWindow(Map[p].Win,Settings.ShowOverviewMap?Show:SW_HIDE);
        if(p<UIFDV_MAX_PANES-1)
            ShowWindow(Link[p].Win,(p<NumPanes-1)?SW_SHOWNA:SW_HIDE);
    }
    for(c=0;c<e_W32FindCtrlMAX;c++)
    {
        Show=FindVisible;
        if(c==e_W32FindCtrl_ReplaceLabel || c==e_W32FindCtrl_ReplaceText ||
                c==e_W32FindCtrl_Replace || c==e_W32FindCtrl_ReplaceAll)
        {
            Show=FindVisible && ReplaceVisible;
        }
        ShowWindow(Find[c],Show?SW_SHOWNA:SW_HIDE);
    }
}

void UIFileDiffView::SetNumPanes(int Panes)
{
    NumPanes=std::max(1,std::min(Panes,UIFDV_MAX_PANES));
    ShowControls();
    EqualPaneWidths();
}

void UIFileDiffView::EqualPaneWidths(void)
{
    int p;

    for(p=0;p<UIFDV_MAX_PANES;p++)
        PaneShare[p]=1.0/NumPanes;
    Layout();
}

/*******************************************************************************
 * NAME:
 *    UIFileDiffView::ApplySettings
 *
 * SYNOPSIS:
 *    void UIFileDiffView::ApplySettings(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Applies the editor settings in 'Settings' (font, tabs, line numbers,
 *    etc) and the zoom to all the panes.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIFileDiffView::ApplySettings(void)
{
    std::wstring Name;
    bool OldInScroll;
    int Size;
    int p;

    Name=W32_GetFixedFontName();
    Size=10;
    if(!Settings.UseSystemFont)
    {
        /* The settings may have come from a different OS */
        if(W32_IsFontInstalled(Win_UTF8ToWide(Settings.FontFamily)))
            Name=Win_UTF8ToWide(Settings.FontFamily);
        if(Settings.FontSize>0)
            Size=Settings.FontSize;
    }
    Size=std::max(4,Size+Zoom);

    /* All the panes change the same way so they don't need syncing */
    OldInScroll=InScroll;
    InScroll=true;
    for(p=0;p<UIFDV_MAX_PANES;p++)
    {
        Text[p].SetOptions(Settings);
        Text[p].SetFont(Name,Size);
    }
    InScroll=OldInScroll;
    ShowControls();
    Layout();
}

/*******************************************************************************
 * NAME:
 *    UIFileDiffView::UpdateStatus
 *
 * SYNOPSIS:
 *    void UIFileDiffView::UpdateStatus(int Pane);
 *    void UIFileDiffView::SetPathText(int Pane);
 *    int UIFileDiffView::FocusedPane(void);
 *    void UIFileDiffView::UpdateNow(void);
 *
 * PARAMETERS:
 *    Pane [I] -- The pane
 *
 * FUNCTION:
 *    UpdateStatus() updates the status line under a pane (cursor position,
 *    encoding).  SetPathText() makes the path box show the file that is open.
 *    FocusedPane() finds the pane with the keyboard focus.  UpdateNow() draws
 *    everything that has changed without waiting for Windows to get to it, this
 *    keeps the panes together when they are being scrolled.
 *
 * RETURNS:
 *    The pane or -1 if the focus is somewhere else (FocusedPane()).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIFileDiffView::UpdateStatus(int Pane)
{
    struct W32FDPos Cursor;
    std::string Msg;

    Cursor=Text[Pane].GetCursor();
    Msg="Ln "+std::to_string(Cursor.Line+1)+", Col "+
            std::to_string(Cursor.Col+1);
    if(!Info[Pane].empty())
        Msg+="    "+Info[Pane];
    if(Text[Pane].IsReadOnly())
        Msg+="    [Read only]";
    W32_SetText(Status[Pane],Msg);
}

void UIFileDiffView::SetPathText(int Pane)
{
    W32_SetText(Path[Pane],Label[Pane]);
    SendMessageW(Path[Pane],EM_SETMODIFY,FALSE,0);
}

int UIFileDiffView::FocusedPane(void)
{
    HWND Focus;
    int p;

    Focus=GetFocus();
    for(p=0;p<NumPanes;p++)
        if(Focus!=NULL && Focus==Text[p].Win)
            return p;
    return -1;
}

void UIFileDiffView::UpdateNow(void)
{
    int p;

    for(p=0;p<NumPanes;p++)
    {
        UpdateWindow(Text[p].Win);
        UpdateWindow(Map[p].Win);
        if(p<NumPanes-1)
            UpdateWindow(Link[p].Win);
    }
}

/*******************************************************************************
 * NAME:
 *    UIFileDiffView::ShowFindBar
 *
 * SYNOPSIS:
 *    void UIFileDiffView::ShowFindBar(bool Replace,
 *          const std::string &Initial);
 *    void UIFileDiffView::HideFindBar(void);
 *
 * PARAMETERS:
 *    Replace [I] -- Show the replace controls
 *    Initial [I] -- Text to put in the find box ("" to keep the old text)
 *
 * FUNCTION:
 *    Shows / hides the find bar.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIFileDiffView::ShowFindBar(bool Replace,const std::string &Initial)
{
    FindVisible=true;
    ReplaceVisible=Replace;
    W32_SetText(Find[e_W32FindCtrl_Status],"");
    /* You can't search for more than one line */
    if(!Initial.empty() && Initial.find('\n')==std::string::npos)
        W32_SetText(Find[e_W32FindCtrl_FindText],Initial);
    Layout();
    ShowControls();
    SetFocus(Find[e_W32FindCtrl_FindText]);
    SendMessageW(Find[e_W32FindCtrl_FindText],EM_SETSEL,0,-1);
}

void UIFileDiffView::HideFindBar(void)
{
    HWND Focus;
    int c;

    /* Don't leave the keyboard focus on something that is hidden */
    Focus=GetFocus();
    FindVisible=false;
    for(c=0;c<e_W32FindCtrlMAX;c++)
        if(Focus==Find[c])
            SetFocus(Text[std::min(LastFocus,NumPanes-1)].Win);
    ShowControls();
    Layout();
}

/*******************************************************************************
 * NAME:
 *    UIFileDiffView::SendEvent
 *
 * SYNOPSIS:
 *    void UIFileDiffView::SendEvent(struct UIFDVEvent &Event);
 *    void UIFileDiffView::SendPaneEvent(e_UIFDVEventType Type,int Pane);
 *    void UIFileDiffView::SendPathEvent(e_UIFDVEventType Type,int Pane,
 *          const std::string &File);
 *    void UIFileDiffView::SendFindBarEvent(e_UIFDVFindBarType What);
 *
 * PARAMETERS:
 *    Event [I/O] -- The event (ID and View are filled in)
 *    Type [I] -- The event to send
 *    Pane [I] -- The pane it's for
 *    File [I] -- The path of a file
 *    What [I] -- What the user did on the find bar
 *
 * FUNCTION:
 *    Sends an event to the program.  SendPaneEvent() is for events that don't
 *    have any extra info.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIFileDiffView::SendEvent(struct UIFDVEvent &Event)
{
    Event.ID=ID;
    Event.View=this;
    FDV_Event(&Event);
}

void UIFileDiffView::SendPaneEvent(e_UIFDVEventType Type,int Pane)
{
    struct UIFDVEvent Event;

    Event.EventType=Type;
    Event.Pane=Pane;
    SendEvent(Event);
}

void UIFileDiffView::SendPathEvent(e_UIFDVEventType Type,int Pane,
        const std::string &File)
{
    struct UIFDVEvent Event;

    Event.EventType=Type;
    Event.Pane=Pane;
    Event.Info.Path=File.c_str();
    SendEvent(Event);
}

void UIFileDiffView::SendFindBarEvent(e_UIFDVFindBarType What)
{
    struct UIFDVEvent Event;

    Event.EventType=e_UIFDVEvent_FindBar;
    Event.Pane=-1;
    Event.Info.FindBar=What;
    SendEvent(Event);
}

/*******************************************************************************
 * NAME:
 *    UIFileDiffView::EditLinesChanged
 *
 * SYNOPSIS:
 *    void UIFileDiffView::EditLinesChanged(int Pane,int StartLine,int Added,
 *          int Removed);
 *    void UIFileDiffView::EditModifiedChanged(int Pane,bool Modified);
 *    void UIFileDiffView::EditCursorMoved(int Pane);
 *    void UIFileDiffView::EditGotFocus(int Pane);
 *    void UIFileDiffView::EditScrolled(int Pane);
 *    void UIFileDiffView::EditScrolledSideways(int Pane,int x);
 *    void UIFileDiffView::EditFileDropped(int Pane,const std::string &File);
 *
 * PARAMETERS:
 *    Pane [I] -- The pane the editor is for
 *    StartLine [I] -- The first line changed
 *    Added [I] -- The number of new line breaks
 *    Removed [I] -- The number of removed line breaks
 *    Modified [I] -- The text is different from the file
 *    x [I] -- How far the text is scrolled sideways, in pixels
 *    File [I] -- The path of the file that was dropped
 *
 * FUNCTION:
 *    The editors call these when something happens.  These pass it on to the
 *    program.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIFileDiffView::EditLinesChanged(int Pane,int StartLine,int Added,
        int Removed)
{
    struct UIFDVEvent Event;

    Map[Pane].Redraw();
    Link[0].Redraw();
    Link[1].Redraw();
    Event.EventType=e_UIFDVEvent_TextChanged;
    Event.Pane=Pane;
    Event.Info.Text.StartLine=StartLine;
    Event.Info.Text.LinesAdded=Added;
    Event.Info.Text.LinesRemoved=Removed;
    SendEvent(Event);
}

void UIFileDiffView::EditModifiedChanged(int Pane,bool Modified)
{
    struct UIFDVEvent Event;

    EnableWindow(SaveBtn[Pane],Modified);
    Event.EventType=e_UIFDVEvent_ModifiedChanged;
    Event.Pane=Pane;
    Event.Info.Modified=Modified;
    SendEvent(Event);
}

void UIFileDiffView::EditCursorMoved(int Pane)
{
    UpdateStatus(Pane);
    SendPaneEvent(e_UIFDVEvent_CursorMoved,Pane);
}

void UIFileDiffView::EditGotFocus(int Pane)
{
    LastFocus=Pane;
    SendPaneEvent(e_UIFDVEvent_FocusChanged,Pane);
}

void UIFileDiffView::EditScrolled(int Pane)
{
    Map[Pane].Redraw();
    Link[0].Redraw();
    Link[1].Redraw();
    if(InScroll)
        return;
    SendPaneEvent(e_UIFDVEvent_Scrolled,Pane);
    UpdateNow();
}

void UIFileDiffView::EditScrolledSideways(int Pane,int x)
{
    int p;

    if(InScroll)
        return;
    InScroll=true;
    for(p=0;p<NumPanes;p++)
        if(p!=Pane)
            Text[p].SetScrollX(x);
    InScroll=false;
    UpdateNow();
}

void UIFileDiffView::EditFileDropped(int Pane,const std::string &File)
{
    SendPathEvent(e_UIFDVEvent_FileDropped,Pane,File);
}

/*******************************************************************************
 * NAME:
 *    UIFileDiffView::LinkClicked
 *
 * SYNOPSIS:
 *    void UIFileDiffView::LinkClicked(
 *          const struct UIFDVEventChunkClick &Click);
 *    void UIFileDiffView::LinkAction(const struct UIFDVEventChunk &Chunk);
 *    void UIFileDiffView::LinkWheel(int Direction);
 *    void UIFileDiffView::LinkDoubleClicked(void);
 *    void UIFileDiffView::LinkDragged(int LeftPane,int x);
 *
 * PARAMETERS:
 *    Click [I] -- The arrow that was clicked
 *    Chunk [I] -- The chunk and what to do with it
 *    Direction [I] -- The way the mouse wheel was moved (-1 = up, 1 = down)
 *    LeftPane [I] -- The pane on the left of the link map
 *    x [I] -- Where the left side of the link map was dragged to
 *
 * FUNCTION:
 *    The link maps call these when something happens.  Dragging a link map
 *    changes the size of the panes on each side of it, everything else is
 *    passed on to the program.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIFileDiffView::LinkClicked(const struct UIFDVEventChunkClick &Click)
{
    struct UIFDVEvent Event;

    Event.EventType=e_UIFDVEvent_ChunkClicked;
    Event.Pane=Click.Chunk.FromPane;
    Event.Info.ChunkClick=Click;
    SendEvent(Event);
}

void UIFileDiffView::LinkAction(const struct UIFDVEventChunk &Chunk)
{
    struct UIFDVEvent Event;

    Event.EventType=e_UIFDVEvent_ChunkAction;
    Event.Pane=Chunk.FromPane;
    Event.Info.Chunk=Chunk;
    SendEvent(Event);
}

void UIFileDiffView::LinkWheel(int Direction)
{
    struct UIFDVEvent Event;

    Event.EventType=e_UIFDVEvent_LinkMapWheel;
    Event.Pane=-1;
    Event.Info.Direction=Direction;
    SendEvent(Event);
}

void UIFileDiffView::LinkDoubleClicked(void)
{
    SendPaneEvent(e_UIFDVEvent_LinkMapDblClick,-1);
}

void UIFileDiffView::LinkDragged(int LeftPane,int x)
{
    double Both;
    double Min;
    double Share;
    int Space;
    int p;

    /* Take off the panes and link maps before this one */
    Space=PanesWidth();
    Share=(double)(x-LeftPane*W32_Scale(W32LINKMAP_WIDTH))/Space;
    for(p=0;p<LeftPane;p++)
        Share-=PaneShare[p];

    Both=PaneShare[LeftPane]+PaneShare[LeftPane+1];
    Min=std::min((double)W32_Scale(MIN_PANE_WIDTH)/Space,Both/2);
    Share=std::max(Min,std::min(Share,Both-Min));
    PaneShare[LeftPane]=Share;
    PaneShare[LeftPane+1]=Both-Share;
    Layout();
    UpdateNow();
}

/*******************************************************************************
 * NAME:
 *    UIFileDiffView::OnCommand
 *
 * SYNOPSIS:
 *    void UIFileDiffView::OnCommand(int CtrlID,int Code);
 *    bool UIFileDiffView::OnKey(int Key);
 *    void UIFileDiffView::PathLostFocus(int Pane);
 *
 * PARAMETERS:
 *    CtrlID [I] -- The control that was used
 *    Code [I] -- What happened (BN_xxx or EN_xxx)
 *    Key [I] -- The key that was pressed (VK_ESCAPE or VK_RETURN)
 *    Pane [I] -- The pane
 *
 * FUNCTION:
 *    OnCommand() handles the buttons.  OnKey() handles escape and enter for the
 *    find bar and path boxes.  PathLostFocus() makes a path box go back to
 *    showing the file that is open if the user leaves it without pressing
 *    enter.
 *
 * RETURNS:
 *    true -- The key was used (OnKey())
 *    false -- Carry on handling the key
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIFileDiffView::OnCommand(int CtrlID,int Code)
{
    int Pane;

    Pane=CtrlID%10;
    if(Code==EN_KILLFOCUS && CtrlID>=ID_PATH &&
            CtrlID<ID_PATH+UIFDV_MAX_PANES)
    {
        /* Wait until we can see where the focus is going */
        PostMessageW(Win,W32M_DEFERRED,Pane,0);
        return;
    }
    if(Code!=BN_CLICKED)
        return;

    if(CtrlID>=ID_OPEN && CtrlID<ID_OPEN+UIFDV_MAX_PANES)
    {
        SetFocus(Text[Pane].Win);
        SendPaneEvent(e_UIFDVEvent_OpenClicked,Pane);
        return;
    }
    if(CtrlID>=ID_SAVE && CtrlID<ID_SAVE+UIFDV_MAX_PANES)
    {
        SetFocus(Text[Pane].Win);
        SendPaneEvent(e_UIFDVEvent_SaveClicked,Pane);
        return;
    }
    switch(CtrlID-ID_FIND)
    {
        case e_W32FindCtrl_Previous:
            SendFindBarEvent(e_UIFDVFindBar_Previous);
        break;
        case e_W32FindCtrl_Next:
            SendFindBarEvent(e_UIFDVFindBar_Next);
        break;
        case e_W32FindCtrl_Replace:
            SendFindBarEvent(e_UIFDVFindBar_Replace);
        break;
        case e_W32FindCtrl_ReplaceAll:
            SendFindBarEvent(e_UIFDVFindBar_ReplaceAll);
        break;
        case e_W32FindCtrl_Close:
            SendFindBarEvent(e_UIFDVFindBar_Close);
        break;
        default:
        break;
    }
}

bool UIFileDiffView::OnKey(int Key)
{
    HWND Focus;
    int CtrlID;

    Focus=GetFocus();
    if(Focus==NULL || GetParent(Focus)!=Win)
        return false;
    CtrlID=GetDlgCtrlID(Focus);
    if(CtrlID>=ID_FIND && CtrlID<ID_FIND+e_W32FindCtrlMAX)
    {
        if(Key==VK_ESCAPE)
            SendFindBarEvent(e_UIFDVFindBar_Escape);
        else if(CtrlID==ID_FIND+e_W32FindCtrl_FindText)
            SendFindBarEvent(e_UIFDVFindBar_Next);
        else if(SendMessageW(Focus,WM_GETDLGCODE,0,0)&
                (DLGC_DEFPUSHBUTTON|DLGC_UNDEFPUSHBUTTON))
            SendMessageW(Focus,BM_CLICK,0,0);
        return true;
    }
    if(Key!=VK_RETURN)
        return false;
    if(CtrlID>=ID_PATH && CtrlID<ID_PATH+UIFDV_MAX_PANES)
    {
        SendPathEvent(e_UIFDVEvent_PathEntered,CtrlID-ID_PATH,
                W32_GetText(Focus));
        return true;
    }
    if((CtrlID>=ID_OPEN && CtrlID<ID_OPEN+UIFDV_MAX_PANES) ||
            (CtrlID>=ID_SAVE && CtrlID<ID_SAVE+UIFDV_MAX_PANES))
    {
        SendMessageW(Focus,BM_CLICK,0,0);
        return true;
    }
    return false;
}

void UIFileDiffView::PathLostFocus(int Pane)
{
    HWND Focus;

    /* Going to another window or a message box isn't leaving */
    Focus=GetFocus();
    if(Focus==NULL || Focus==Path[Pane] || !IsChild(MainWin->Win,Focus))
        return;
    if(SendMessageW(Path[Pane],EM_GETMODIFY,0,0))
        SetPathText(Pane);
}

/*******************************************************************************
 * NAME:
 *    UIFileDiffView::WindowProc
 *
 * SYNOPSIS:
 *    static LRESULT CALLBACK UIFileDiffView::WindowProc(HWND Win,UINT Msg,
 *          WPARAM wParam,LPARAM lParam);
 *    LRESULT UIFileDiffView::HandleMessage(UINT Msg,WPARAM wParam,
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
LRESULT CALLBACK UIFileDiffView::WindowProc(HWND Win,UINT Msg,WPARAM wParam,
        LPARAM lParam)
{
    struct UIFileDiffView *This;

    This=(struct UIFileDiffView *)W32_GetWindowObject(Win,Msg,lParam);
    if(This==NULL || This->Win==NULL || This->ID==0)
        return DefWindowProcW(Win,Msg,wParam,lParam);
    return This->HandleMessage(Msg,wParam,lParam);
}

LRESULT UIFileDiffView::HandleMessage(UINT Msg,WPARAM wParam,LPARAM lParam)
{
    struct UIFDVEvent Event;

    switch(Msg)
    {
        case WM_SIZE:
            Layout();
        return 0;
        case WM_SETFOCUS:
            SetFocus(Text[std::min(LastFocus,NumPanes-1)].Win);
        return 0;
        case WM_COMMAND:
            OnCommand(LOWORD(wParam),HIWORD(wParam));
        return 0;
        case W32M_KEY:
        return OnKey((int)wParam);
        case W32M_DEFERRED:
            PathLostFocus((int)wParam);
        return 0;
        case W32M_MSGBAR_RESIZE:
            Layout();
        return 0;
        case W32M_MSGBAR_BUTTON:
            SetFocus(Text[std::min(LastFocus,NumPanes-1)].Win);
            Event.EventType=e_UIFDVEvent_MessageButton;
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
 *    IsWholeWord
 *
 * SYNOPSIS:
 *    static bool IsWholeWord(const std::wstring &Text,int Start,int End);
 *
 * PARAMETERS:
 *    Text [I] -- The line's text
 *    Start [I] -- The start of the match
 *    End [I] -- One past the end of the match
 *
 * FUNCTION:
 *    Checks if a match isn't part of a bigger word.
 *
 * RETURNS:
 *    true -- It's a whole word
 *    false -- It's part of a bigger word
 *
 * SEE ALSO:
 *    FindInLine()
 ******************************************************************************/
static bool IsWholeWord(const std::wstring &Text,int Start,int End)
{
    if(Start>0 && (Text[Start-1]==L'_' || IsCharAlphaNumericW(Text[Start-1])))
        return false;
    if(End<(int)Text.size() && (Text[End]==L'_' ||
            IsCharAlphaNumericW(Text[End])))
    {
        return false;
    }
    return true;
}

/*******************************************************************************
 * NAME:
 *    FindInLine
 *
 * SYNOPSIS:
 *    static bool FindInLine(const std::wstring &Text,
 *          const std::wstring &Needle,const struct UIFDVFindOptions &Opts,
 *          int From,int Limit,bool Backwards,int &Start,int &End);
 *    static bool FindRegExInLine(const std::wstring &Text,
 *          const std::wregex &RE,const struct UIFDVFindOptions &Opts,
 *          int From,int Limit,bool Backwards,int &Start,int &End);
 *
 * PARAMETERS:
 *    Text [I] -- The line to search.  For FindInLine() this must be lower case
 *                if case is being ignored.
 *    Needle [I] -- What to search for
 *    RE [I] -- The regular expression to search for
 *    Opts [I] -- The search options (only 'WholeWord' is used)
 *    From [I] -- The first place a match can start
 *    Limit [I] -- The last place a match can end
 *    Backwards [I] -- Get the last match instead of the first one
 *    Start [O] -- Where the match starts
 *    End [O] -- One past the end of the match
 *
 * FUNCTION:
 *    Searches one line.
 *
 * RETURNS:
 *    true -- There was a match
 *    false -- There wasn't
 *
 * SEE ALSO:
 *    UIFileDiffView::FindText()
 ******************************************************************************/
static bool FindInLine(const std::wstring &Text,const std::wstring &Needle,
        const struct UIFDVFindOptions &Opts,int From,int Limit,
        bool Backwards,int &Start,int &End)
{
    size_t Pos;
    bool Found;

    Found=false;
    for(Pos=Text.find(Needle,From);Pos!=std::wstring::npos &&
            Pos+Needle.size()<=(size_t)Limit;Pos=Text.find(Needle,Pos+1))
    {
        if(Opts.WholeWord && !IsWholeWord(Text,(int)Pos,
                (int)(Pos+Needle.size())))
        {
            continue;
        }
        Found=true;
        Start=(int)Pos;
        End=(int)(Pos+Needle.size());
        if(!Backwards)
            break;
    }
    return Found;
}

static bool FindRegExInLine(const std::wstring &Text,const std::wregex &RE,
        const struct UIFDVFindOptions &Opts,int From,int Limit,
        bool Backwards,int &Start,int &End)
{
    std::regex_constants::match_flag_type Flags;
    std::wsmatch Match;
    int MatchStart;
    int MatchEnd;
    bool Found;

    Found=false;
    while(From<=(int)Text.size())
    {
        /* So "^" and "\b" know that this isn't the start of the line */
        Flags=std::regex_constants::match_default;
        if(From>0)
            Flags|=std::regex_constants::match_prev_avail;
        if(!std::regex_search(Text.begin()+From,Text.end(),Match,RE,Flags))
            break;
        MatchStart=From+(int)Match.position(0);
        MatchEnd=MatchStart+(int)Match.length(0);
        /* An empty match right at the limit is where we are now */
        if(MatchEnd>Limit || (Backwards && MatchStart>=Limit))
            break;
        if(!Opts.WholeWord || IsWholeWord(Text,MatchStart,MatchEnd))
        {
            Found=true;
            Start=MatchStart;
            End=MatchEnd;
            if(!Backwards)
                break;
        }
        From=MatchStart+1;
    }
    return Found;
}

/*******************************************************************************
 * NAME:
 *    UIFileDiffView::FindText
 *
 * SYNOPSIS:
 *    e_UIFDVFindResultType UIFileDiffView::FindText(int Pane,
 *          const struct UIFDVFindOptions &Opts,bool Backwards,
 *          bool Restart);
 *
 * PARAMETERS:
 *    Pane [I] -- The pane to search
 *    Opts [I] -- What to search for
 *    Backwards [I] -- Search backwards
 *    Restart [I] -- Start at the start of the text (the end if going
 *                   backwards) instead of at the cursor
 *
 * FUNCTION:
 *    Searches the text in a pane and selects the match.  Matches are always on
 *    one line.
 *
 * RETURNS:
 *    e_UIFDVFindResult_Found -- A match was found and selected
 *    e_UIFDVFindResult_NotFound -- There was no match
 *    e_UIFDVFindResult_BadRegEx -- The regular expression isn't valid
 *
 * SEE ALSO:
 *    UIFDV_FindText()
 ******************************************************************************/
e_UIFDVFindResultType UIFileDiffView::FindText(int Pane,
        const struct UIFDVFindOptions &Opts,bool Backwards,bool Restart)
{
    std::regex_constants::syntax_option_type Syntax;
    struct W32FDPos SelStart;
    struct W32FDPos SelEnd;
    struct W32FDPos Pos;
    struct W32FDPos To;
    std::wstring Needle;
    std::wstring Line;
    std::wregex RE;
    int Limit;
    int From;
    int Start;
    int End;
    bool Found;

    Needle=Win_UTF8ToWide(Opts.FindText);
    if(Needle.empty())
        return e_UIFDVFindResult_NotFound;

    Text[Pane].GetSelection(SelStart,SelEnd);
    if(Backwards)
        Pos=Restart?Text[Pane].TextEnd():SelStart;
    else
        Pos=Restart?Text[Pane].LineStart(0):SelEnd;

    try
    {
        if(Opts.RegEx)
        {
            Syntax=std::regex_constants::ECMAScript;
            if(!Opts.MatchCase)
                Syntax|=std::regex_constants::icase;
            RE=std::wregex(Needle,Syntax);
        }
        else if(!Opts.MatchCase)
        {
            CharLowerBuffW(&Needle[0],(DWORD)Needle.size());
        }

        From=Backwards?0:Pos.Col;
        Limit=Backwards?Pos.Col:INT_MAX;
        while(Pos.Line>=0 && Pos.Line<Text[Pane].GetLineCount())
        {
            Line=Text[Pane].GetLine(Pos.Line);
            if(Opts.RegEx)
            {
                Found=FindRegExInLine(Line,RE,Opts,From,Limit,Backwards,
                        Start,End);
            }
            else
            {
                if(!Opts.MatchCase && !Line.empty())
                    CharLowerBuffW(&Line[0],(DWORD)Line.size());
                Found=FindInLine(Line,Needle,Opts,From,Limit,Backwards,Start,
                        End);
            }
            if(Found)
            {
                To=Pos;
                Pos.Col=Start;
                To.Col=End;
                Text[Pane].Select(Pos,To);
                return e_UIFDVFindResult_Found;
            }
            Pos.Line+=Backwards?-1:1;
            From=0;
            Limit=INT_MAX;
        }
    }
    catch(const std::regex_error &)
    {
        return e_UIFDVFindResult_BadRegEx;
    }
    return e_UIFDVFindResult_NotFound;
}

/*******************************************************************************
 * NAME:
 *    UIFDV_Alloc
 *
 * SYNOPSIS:
 *    t_UIFileDiffView *UIFDV_Alloc(t_UIMainWindow *Win,uintptr_t ID);
 *    void UIFDV_Free(t_UIFileDiffView *View);
 *    t_UITabContent *UIFDV_GetTabContent(t_UIFileDiffView *View);
 *
 * PARAMETERS:
 *    Win [I] -- The main window the view will be in
 *    ID [I] -- The ID to send back with events
 *    View [I] -- The view
 *
 * FUNCTION:
 *    Makes / frees a file comparison view and gets what to put in a tab.
 *
 * RETURNS:
 *    The new view (NULL on error) / the tab content.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
t_UIFileDiffView *UIFDV_Alloc(t_UIMainWindow *Win,uintptr_t ID)
{
    struct UIFileDiffView *View;

    View=new struct UIFileDiffView(Win,ID);
    if(!View->Create())
    {
        delete View;
        return NULL;
    }
    return View;
}

void UIFDV_Free(t_UIFileDiffView *View)
{
    delete View;
}

t_UITabContent *UIFDV_GetTabContent(t_UIFileDiffView *View)
{
    return reinterpret_cast<t_UITabContent *>(View->Win);
}

/*******************************************************************************
 * NAME:
 *    UIFDV_SetNumPanes
 *
 * SYNOPSIS:
 *    void UIFDV_SetNumPanes(t_UIFileDiffView *View,int Panes);
 *    void UIFDV_EqualPaneWidths(t_UIFileDiffView *View);
 *    void UIFDV_ApplySettings(t_UIFileDiffView *View,
 *          const struct UIFDVSettings &NewSettings);
 *    void UIFDV_Zoom(t_UIFileDiffView *View,int Delta);
 *    void UIFDV_Redraw(t_UIFileDiffView *View);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Panes [I] -- The number of panes
 *    NewSettings [I] -- How the editors look and work
 *    Delta [I] -- Font size change (0 to reset)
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
void UIFDV_SetNumPanes(t_UIFileDiffView *View,int Panes)
{
    View->SetNumPanes(Panes);
}

void UIFDV_EqualPaneWidths(t_UIFileDiffView *View)
{
    View->EqualPaneWidths();
}

void UIFDV_ApplySettings(t_UIFileDiffView *View,
        const struct UIFDVSettings &NewSettings)
{
    View->Settings=NewSettings;
    View->ApplySettings();
}

void UIFDV_Zoom(t_UIFileDiffView *View,int Delta)
{
    if(Delta==0)
        View->Zoom=0;
    else
        View->Zoom+=Delta;
    View->ApplySettings();
}

void UIFDV_Redraw(t_UIFileDiffView *View)
{
    int p;

    for(p=0;p<View->NumPanes;p++)
    {
        View->Text[p].Redraw();
        View->Map[p].Redraw();
    }
    View->Link[0].Redraw();
    View->Link[1].Redraw();
}

/*******************************************************************************
 * NAME:
 *    UIFDV_SetPaneLabel
 *
 * SYNOPSIS:
 *    void UIFDV_SetPaneLabel(t_UIFileDiffView *View,int Pane,
 *          const char *Label,const char *ToolTip);
 *    void UIFDV_SetPaneInfo(t_UIFileDiffView *View,int Pane,
 *          const char *Info);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Pane [I] -- The pane
 *    Label [I] -- The label above the pane ("" for an unnamed pane)
 *    ToolTip [I] -- The tool tip for the label
 *    Info [I] -- Extra info for the status line (encoding, etc)
 *
 * FUNCTION:
 *    Sets the text around a pane.
 *
 * RETURNS:
 *    NONE
 *
 * NOTES:
 *    If the user is part way through typing a new path then setting the same
 *    label again will not change what they have typed.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIFDV_SetPaneLabel(t_UIFileDiffView *View,int Pane,const char *Label,
        const char *ToolTip)
{
    if(!PaneOK(View,Pane))
        return;
    if(View->Label[Pane]!=Label ||
            !SendMessageW(View->Path[Pane],EM_GETMODIFY,0,0))
    {
        View->Label[Pane]=Label;
        View->SetPathText(Pane);
    }
    W32_SetToolTip(View->ToolTips,View->Path[Pane],Win_UTF8ToWide(ToolTip));
}

void UIFDV_SetPaneInfo(t_UIFileDiffView *View,int Pane,const char *Info)
{
    if(!PaneOK(View,Pane))
        return;
    View->Info[Pane]=Info;
    View->UpdateStatus(Pane);
}

/*******************************************************************************
 * NAME:
 *    UIFDV_SetPaneReadOnly
 *
 * SYNOPSIS:
 *    void UIFDV_SetPaneReadOnly(t_UIFileDiffView *View,int Pane,
 *          bool ReadOnly);
 *    bool UIFDV_GetPaneReadOnly(t_UIFileDiffView *View,int Pane);
 *    void UIFDV_SetPaneModified(t_UIFileDiffView *View,int Pane,
 *          bool Modified);
 *    bool UIFDV_GetPaneModified(t_UIFileDiffView *View,int Pane);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Pane [I] -- The pane
 *    ReadOnly [I] -- Stop the user from editing the pane
 *    Modified [I] -- The modified flag
 *
 * FUNCTION:
 *    Pane state.
 *
 * RETURNS:
 *    The state (Get functions).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIFDV_SetPaneReadOnly(t_UIFileDiffView *View,int Pane,bool ReadOnly)
{
    if(!PaneOK(View,Pane))
        return;
    View->Text[Pane].SetReadOnly(ReadOnly);
    View->UpdateStatus(Pane);
    View->Link[0].Redraw();
    View->Link[1].Redraw();
}

bool UIFDV_GetPaneReadOnly(t_UIFileDiffView *View,int Pane)
{
    if(!PaneOK(View,Pane))
        return true;
    return View->Text[Pane].IsReadOnly();
}

void UIFDV_SetPaneModified(t_UIFileDiffView *View,int Pane,bool Modified)
{
    if(PaneOK(View,Pane))
        View->Text[Pane].SetModified(Modified);
}

bool UIFDV_GetPaneModified(t_UIFileDiffView *View,int Pane)
{
    if(!PaneOK(View,Pane))
        return false;
    return View->Text[Pane].IsModified();
}

/*******************************************************************************
 * NAME:
 *    UIFDV_SetText
 *
 * SYNOPSIS:
 *    void UIFDV_SetText(t_UIFileDiffView *View,int Pane,
 *          const std::string &Text);
 *    void UIFDV_ReplaceAllText(t_UIFileDiffView *View,int Pane,
 *          const std::string &Text);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Pane [I] -- The pane
 *    Text [I] -- The new text
 *
 * FUNCTION:
 *    SetText() loads new text (no undo, no change event, not modified).
 *    ReplaceAllText() replaces the text as an edit that can be undone.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIFDV_SetText(t_UIFileDiffView *View,int Pane,const std::string &Text)
{
    if(!PaneOK(View,Pane))
        return;
    View->Text[Pane].LoadText(Win_UTF8ToWide(Text));
    View->Map[Pane].Redraw();
    View->UpdateStatus(Pane);
}

void UIFDV_ReplaceAllText(t_UIFileDiffView *View,int Pane,
        const std::string &Text)
{
    W32FDTextEdit *Edit;
    struct W32FDPos Cursor;

    if(!PaneOK(View,Pane))
        return;
    Edit=&View->Text[Pane];
    /* Leave the cursor on the same line instead of going to the end */
    Cursor=Edit->GetCursor();
    Edit->BeginEdit();
    Edit->Replace(Edit->LineStart(0),Edit->TextEnd(),Win_UTF8ToWide(Text));
    Edit->Select(Cursor,Cursor);
    Edit->EndEdit();
}

/*******************************************************************************
 * NAME:
 *    UIFDV_GetText
 *
 * SYNOPSIS:
 *    std::string UIFDV_GetText(t_UIFileDiffView *View,int Pane);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Pane [I] -- The pane
 *
 * FUNCTION:
 *    Gets all the text in a pane.
 *
 * RETURNS:
 *    The text (UTF-8, "\n" line endings).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
std::string UIFDV_GetText(t_UIFileDiffView *View,int Pane)
{
    if(!PaneOK(View,Pane))
        return "";
    return Win_WideToUTF8(View->Text[Pane].GetAllText());
}

/*******************************************************************************
 * NAME:
 *    UIFDV_GetLineCount
 *
 * SYNOPSIS:
 *    int UIFDV_GetLineCount(t_UIFileDiffView *View,int Pane);
 *    std::string UIFDV_GetLineText(t_UIFileDiffView *View,int Pane,
 *          int Line);
 *    std::string UIFDV_GetLinesText(t_UIFileDiffView *View,int Pane,
 *          int StartLine,int EndLine);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Pane [I] -- The pane
 *    Line [I] -- The line
 *    StartLine [I] -- The first line
 *    EndLine [I] -- One past the last line
 *
 * FUNCTION:
 *    Gets lines of text.  GetLinesText() includes the line breaks (from
 *    the start of StartLine to the start of EndLine or the end of the
 *    text).
 *
 * RETURNS:
 *    The line count / text.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
int UIFDV_GetLineCount(t_UIFileDiffView *View,int Pane)
{
    if(!PaneOK(View,Pane))
        return 0;
    return View->Text[Pane].GetLineCount();
}

std::string UIFDV_GetLineText(t_UIFileDiffView *View,int Pane,int Line)
{
    if(!PaneOK(View,Pane))
        return "";
    return Win_WideToUTF8(View->Text[Pane].GetLine(Line));
}

std::string UIFDV_GetLinesText(t_UIFileDiffView *View,int Pane,int StartLine,
        int EndLine)
{
    W32FDTextEdit *Edit;

    if(!PaneOK(View,Pane) || EndLine<=StartLine)
        return "";
    Edit=&View->Text[Pane];
    return Win_WideToUTF8(Edit->GetText(Edit->LineStart(StartLine),
            Edit->LineStart(EndLine)));
}

/*******************************************************************************
 * NAME:
 *    UIFDV_InsertAtLine
 *
 * SYNOPSIS:
 *    void UIFDV_InsertAtLine(t_UIFileDiffView *View,int Pane,int Line,
 *          const std::string &Text);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Pane [I] -- The pane
 *    Line [I] -- The line to insert before.  If this is past the end of the
 *                text then the text is added at the end after a new line
 *                break.
 *    Text [I] -- The text to insert
 *
 * FUNCTION:
 *    Inserts text at the start of a line.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    UIFDV_DeleteLines()
 ******************************************************************************/
void UIFDV_InsertAtLine(t_UIFileDiffView *View,int Pane,int Line,
        const std::string &Text)
{
    W32FDTextEdit *Edit;
    std::wstring Insert;

    if(!PaneOK(View,Pane))
        return;
    Edit=&View->Text[Pane];
    Insert=Win_UTF8ToWide(Text);
    if(Line>=Edit->GetLineCount())
        Insert.insert(0,1,L'\n');
    Edit->Replace(Edit->LineStart(Line),Edit->LineStart(Line),Insert);
}

/*******************************************************************************
 * NAME:
 *    UIFDV_DeleteLines
 *
 * SYNOPSIS:
 *    void UIFDV_DeleteLines(t_UIFileDiffView *View,int Pane,int StartLine,
 *          int EndLine,bool EatPrevNewline);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Pane [I] -- The pane
 *    StartLine [I] -- The first line to delete
 *    EndLine [I] -- One past the last line to delete
 *    EatPrevNewline [I] -- Also delete the line break before StartLine
 *                          (used when deleting the end of the text)
 *
 * FUNCTION:
 *    Deletes lines.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    UIFDV_InsertAtLine()
 ******************************************************************************/
void UIFDV_DeleteLines(t_UIFileDiffView *View,int Pane,int StartLine,
        int EndLine,bool EatPrevNewline)
{
    W32FDTextEdit *Edit;
    struct W32FDPos Start;
    struct W32FDPos End;

    if(!PaneOK(View,Pane))
        return;
    Edit=&View->Text[Pane];
    Start=Edit->LineStart(StartLine);
    End=Edit->LineStart(EndLine);
    if(EatPrevNewline && Start.Col==0 && Start.Line>0)
    {
        Start.Line--;
        Start.Col=(int)Edit->GetLine(Start.Line).size();
    }
    if(Start<End)
        Edit->Replace(Start,End,L"");
}

/*******************************************************************************
 * NAME:
 *    UIFDV_BeginUserAction
 *
 * SYNOPSIS:
 *    void UIFDV_BeginUserAction(t_UIFileDiffView *View,int Pane);
 *    void UIFDV_EndUserAction(t_UIFileDiffView *View,int Pane);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Pane [I] -- The pane
 *
 * FUNCTION:
 *    Groups edits so they are undone as one step.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIFDV_BeginUserAction(t_UIFileDiffView *View,int Pane)
{
    if(PaneOK(View,Pane))
        View->Text[Pane].BeginEdit();
}

void UIFDV_EndUserAction(t_UIFileDiffView *View,int Pane)
{
    if(PaneOK(View,Pane))
        View->Text[Pane].EndEdit();
}

/*******************************************************************************
 * NAME:
 *    UIFDV_DoEditCmd
 *
 * SYNOPSIS:
 *    void UIFDV_DoEditCmd(t_UIFileDiffView *View,int Pane,
 *          e_UIEditCmdType Cmd);
 *    bool UIFDV_CanUndo(t_UIFileDiffView *View,int Pane);
 *    bool UIFDV_CanRedo(t_UIFileDiffView *View,int Pane);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Pane [I] -- The pane
 *    Cmd [I] -- The edit command
 *
 * FUNCTION:
 *    Standard edit commands.
 *
 * RETURNS:
 *    Can undo / redo.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIFDV_DoEditCmd(t_UIFileDiffView *View,int Pane,e_UIEditCmdType Cmd)
{
    W32FDTextEdit *Edit;

    if(!PaneOK(View,Pane))
        return;
    Edit=&View->Text[Pane];
    switch(Cmd)
    {
        case e_UIEditCmd_Undo:
            Edit->Undo();
        break;
        case e_UIEditCmd_Redo:
            Edit->Redo();
        break;
        case e_UIEditCmd_Cut:
            Edit->Cut();
        break;
        case e_UIEditCmd_Copy:
            Edit->Copy();
        break;
        case e_UIEditCmd_Paste:
            Edit->Paste();
        break;
        case e_UIEditCmd_SelectAll:
            Edit->SelectAll();
        break;
        case e_UIEditCmdMAX:
        default:
        break;
    }
}

bool UIFDV_CanUndo(t_UIFileDiffView *View,int Pane)
{
    if(!PaneOK(View,Pane))
        return false;
    return View->Text[Pane].CanUndo();
}

bool UIFDV_CanRedo(t_UIFileDiffView *View,int Pane)
{
    if(!PaneOK(View,Pane))
        return false;
    return View->Text[Pane].CanRedo();
}

/*******************************************************************************
 * NAME:
 *    UIFDV_GetFocusedPane
 *
 * SYNOPSIS:
 *    int UIFDV_GetFocusedPane(t_UIFileDiffView *View);
 *    void UIFDV_FocusPane(t_UIFileDiffView *View,int Pane);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Pane [I] -- The pane to focus
 *
 * FUNCTION:
 *    Gets / sets the pane with the keyboard focus.
 *
 * RETURNS:
 *    The focused pane or -1.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
int UIFDV_GetFocusedPane(t_UIFileDiffView *View)
{
    return View->FocusedPane();
}

void UIFDV_FocusPane(t_UIFileDiffView *View,int Pane)
{
    if(PaneOK(View,Pane))
        SetFocus(View->Text[Pane].Win);
}

/*******************************************************************************
 * NAME:
 *    UIFDV_GetCursorLine
 *
 * SYNOPSIS:
 *    int UIFDV_GetCursorLine(t_UIFileDiffView *View,int Pane);
 *    int UIFDV_GetCursorColumn(t_UIFileDiffView *View,int Pane);
 *    void UIFDV_SetCursorLine(t_UIFileDiffView *View,int Pane,int Line);
 *    std::string UIFDV_GetSelectedText(t_UIFileDiffView *View,int Pane);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Pane [I] -- The pane
 *    Line [I] -- The line to move to
 *
 * FUNCTION:
 *    Cursor functions.
 *
 * RETURNS:
 *    The line / column / selected text.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
int UIFDV_GetCursorLine(t_UIFileDiffView *View,int Pane)
{
    if(!PaneOK(View,Pane))
        return 0;
    return View->Text[Pane].GetCursor().Line;
}

int UIFDV_GetCursorColumn(t_UIFileDiffView *View,int Pane)
{
    if(!PaneOK(View,Pane))
        return 0;
    return View->Text[Pane].GetCursor().Col;
}

void UIFDV_SetCursorLine(t_UIFileDiffView *View,int Pane,int Line)
{
    struct W32FDPos Pos;

    if(!PaneOK(View,Pane))
        return;
    Pos=View->Text[Pane].LineStart(std::min(Line,
            View->Text[Pane].GetLineCount()-1));
    View->Text[Pane].Select(Pos,Pos);
}

std::string UIFDV_GetSelectedText(t_UIFileDiffView *View,int Pane)
{
    struct W32FDPos Start;
    struct W32FDPos End;

    if(!PaneOK(View,Pane))
        return "";
    View->Text[Pane].GetSelection(Start,End);
    return Win_WideToUTF8(View->Text[Pane].GetText(Start,End));
}

/*******************************************************************************
 * NAME:
 *    UIFDV_GetScroll
 *
 * SYNOPSIS:
 *    void UIFDV_GetScroll(t_UIFileDiffView *View,int Pane,double &TopLine,
 *          double &PageLines,double &MaxTopLine);
 *    void UIFDV_SetScroll(t_UIFileDiffView *View,int Pane,double TopLine);
 *    void UIFDV_ScrollToLine(t_UIFileDiffView *View,int Pane,int Line,
 *          bool Center);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Pane [I] -- The pane
 *    TopLine [I/O] -- The first line on screen
 *    PageLines [O] -- The number of lines on screen
 *    MaxTopLine [O] -- The largest TopLine can be
 *    Line [I] -- The line to show
 *    Center [I] -- Put the line in the middle of the screen
 *
 * FUNCTION:
 *    Scrolling functions.  SetScroll() does not send a Scrolled event.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIFDV_GetScroll(t_UIFileDiffView *View,int Pane,double &TopLine,
        double &PageLines,double &MaxTopLine)
{
    TopLine=0;
    PageLines=1;
    MaxTopLine=0;
    if(PaneOK(View,Pane))
        View->Text[Pane].GetScroll(TopLine,PageLines,MaxTopLine);
}

void UIFDV_SetScroll(t_UIFileDiffView *View,int Pane,double TopLine)
{
    bool OldInScroll;

    if(!PaneOK(View,Pane))
        return;
    OldInScroll=View->InScroll;
    View->InScroll=true;
    View->Text[Pane].SetScroll(TopLine);
    View->InScroll=OldInScroll;
}

void UIFDV_ScrollToLine(t_UIFileDiffView *View,int Pane,int Line,
        bool Center)
{
    if(PaneOK(View,Pane))
        View->Text[Pane].ScrollToLine(Line,Center);
}

/*******************************************************************************
 * NAME:
 *    UIFDV_SetLineHighlights
 *
 * SYNOPSIS:
 *    void UIFDV_SetLineHighlights(t_UIFileDiffView *View,int Pane,
 *          const std::vector<struct UIFDVLineHighlight> &Highlights);
 *    void UIFDV_SetInlineHighlights(t_UIFileDiffView *View,int Pane,
 *          const std::vector<struct UIFDVCharRange> &Ranges);
 *    void UIFDV_SetDimmedRanges(t_UIFileDiffView *View,int Pane,
 *          const std::vector<struct UIFDVCharRange> &Ranges);
 *    void UIFDV_SetLinks(t_UIFileDiffView *View,int LinkMap,
 *          const std::vector<struct UIFDVLink> &Links);
 *    void UIFDV_SetSyncPoints(t_UIFileDiffView *View,int Pane,
 *          const std::vector<int> &Lines);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Pane [I] -- The pane
 *    LinkMap [I] -- The link map (0 = between panes 0 and 1, 1 = between
 *                   panes 1 and 2)
 *    Highlights [I] -- The chunks to draw
 *    Ranges [I] -- The char ranges
 *    Links [I] -- The chunks joining the panes
 *    Lines [I] -- The lines with sync points
 *
 * FUNCTION:
 *    Sets what to highlight.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIFDV_SetLineHighlights(t_UIFileDiffView *View,int Pane,
        const std::vector<struct UIFDVLineHighlight> &Highlights)
{
    if(!PaneOK(View,Pane))
        return;
    View->Text[Pane].SetLineHighlights(Highlights);
    View->Map[Pane].Redraw();
}

void UIFDV_SetInlineHighlights(t_UIFileDiffView *View,int Pane,
        const std::vector<struct UIFDVCharRange> &Ranges)
{
    if(PaneOK(View,Pane))
        View->Text[Pane].SetInlineRanges(Ranges);
}

void UIFDV_SetDimmedRanges(t_UIFileDiffView *View,int Pane,
        const std::vector<struct UIFDVCharRange> &Ranges)
{
    if(PaneOK(View,Pane))
        View->Text[Pane].SetDimmedRanges(Ranges);
}

void UIFDV_SetLinks(t_UIFileDiffView *View,int LinkMap,
        const std::vector<struct UIFDVLink> &Links)
{
    if(LinkMap<0 || LinkMap>=UIFDV_MAX_PANES-1)
        return;
    View->Link[LinkMap].SetLinks(Links);
}

void UIFDV_SetSyncPoints(t_UIFileDiffView *View,int Pane,
        const std::vector<int> &Lines)
{
    if(PaneOK(View,Pane))
        View->Text[Pane].SetSyncLines(Lines);
}

/*******************************************************************************
 * NAME:
 *    UIFDV_ShowMessage
 *
 * SYNOPSIS:
 *    void UIFDV_ShowMessage(t_UIFileDiffView *View,
 *          const struct UIMessage &Msg);
 *    void UIFDV_ClearMessage(t_UIFileDiffView *View,int MsgID);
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
void UIFDV_ShowMessage(t_UIFileDiffView *View,const struct UIMessage &Msg)
{
    View->MsgBar.ShowMessage(Msg);
}

void UIFDV_ClearMessage(t_UIFileDiffView *View,int MsgID)
{
    View->MsgBar.ClearMessage(MsgID);
}

/*******************************************************************************
 * NAME:
 *    UIFDV_ShowFindBar
 *
 * SYNOPSIS:
 *    void UIFDV_ShowFindBar(t_UIFileDiffView *View,bool Replace,
 *          const std::string &Initial);
 *    void UIFDV_HideFindBar(t_UIFileDiffView *View);
 *    bool UIFDV_IsFindBarVisible(t_UIFileDiffView *View);
 *    void UIFDV_GetFindOptions(t_UIFileDiffView *View,
 *          struct UIFDVFindOptions &Opts);
 *    void UIFDV_SetFindStatus(t_UIFileDiffView *View,const char *Text);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Replace [I] -- Show the replace controls
 *    Initial [I] -- Text to search for ("" to keep the old text)
 *    Opts [O] -- What the user has filled in on the find bar
 *    Text [I] -- The message to show on the find bar
 *
 * FUNCTION:
 *    Find bar functions.
 *
 * RETURNS:
 *    true -- The find bar is being shown (UIFDV_IsFindBarVisible())
 *    false -- The find bar is hidden
 *
 * SEE ALSO:
 *    UIFDV_FindText()
 ******************************************************************************/
void UIFDV_ShowFindBar(t_UIFileDiffView *View,bool Replace,
        const std::string &Initial)
{
    View->ShowFindBar(Replace,Initial);
}

void UIFDV_HideFindBar(t_UIFileDiffView *View)
{
    View->HideFindBar();
}

bool UIFDV_IsFindBarVisible(t_UIFileDiffView *View)
{
    return View->FindVisible;
}

void UIFDV_GetFindOptions(t_UIFileDiffView *View,
        struct UIFDVFindOptions &Opts)
{
    Opts.FindText=W32_GetText(View->Find[e_W32FindCtrl_FindText]);
    Opts.ReplaceText=W32_GetText(View->Find[e_W32FindCtrl_ReplaceText]);
    Opts.MatchCase=SendMessageW(View->Find[e_W32FindCtrl_MatchCase],
            BM_GETCHECK,0,0)==BST_CHECKED;
    Opts.WholeWord=SendMessageW(View->Find[e_W32FindCtrl_WholeWord],
            BM_GETCHECK,0,0)==BST_CHECKED;
    Opts.RegEx=SendMessageW(View->Find[e_W32FindCtrl_RegEx],
            BM_GETCHECK,0,0)==BST_CHECKED;
    Opts.WrapAround=SendMessageW(View->Find[e_W32FindCtrl_WrapAround],
            BM_GETCHECK,0,0)==BST_CHECKED;
}

void UIFDV_SetFindStatus(t_UIFileDiffView *View,const char *Text)
{
    W32_SetText(View->Find[e_W32FindCtrl_Status],Text);
}

/*******************************************************************************
 * NAME:
 *    UIFDV_FindText
 *
 * SYNOPSIS:
 *    e_UIFDVFindResultType UIFDV_FindText(t_UIFileDiffView *View,int Pane,
 *          const struct UIFDVFindOptions &Opts,bool Backwards,
 *          bool Restart);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Pane [I] -- The pane to search
 *    Opts [I] -- What to search for.  'WrapAround' and 'ReplaceText' are not
 *                used here.
 *    Backwards [I] -- Search backwards
 *    Restart [I] -- Start at the start of the text (the end if going
 *                   backwards) instead of at the cursor
 *
 * FUNCTION:
 *    Searches the text in a pane and selects the match.
 *
 * RETURNS:
 *    e_UIFDVFindResult_Found -- A match was found and selected
 *    e_UIFDVFindResult_NotFound -- There was no match
 *    e_UIFDVFindResult_BadRegEx -- The regular expression isn't valid
 *
 * SEE ALSO:
 *    UIFDV_ReplaceSelection()
 ******************************************************************************/
e_UIFDVFindResultType UIFDV_FindText(t_UIFileDiffView *View,int Pane,
        const struct UIFDVFindOptions &Opts,bool Backwards,bool Restart)
{
    if(!PaneOK(View,Pane))
        return e_UIFDVFindResult_NotFound;
    return View->FindText(Pane,Opts,Backwards,Restart);
}

/*******************************************************************************
 * NAME:
 *    UIFDV_ReplaceSelection
 *
 * SYNOPSIS:
 *    void UIFDV_ReplaceSelection(t_UIFileDiffView *View,int Pane,
 *          const std::string &Text);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Pane [I] -- The pane
 *    Text [I] -- The new text
 *
 * FUNCTION:
 *    Replaces the selected text.  If nothing is selected then the text is
 *    inserted at the cursor.  The cursor is left after the new text.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    UIFDV_FindText()
 ******************************************************************************/
void UIFDV_ReplaceSelection(t_UIFileDiffView *View,int Pane,
        const std::string &Text)
{
    if(PaneOK(View,Pane))
        View->Text[Pane].ReplaceSelection(Win_UTF8ToWide(Text));
}

/*******************************************************************************
 * NAME:
 *    UIFDV_MoveCursorForward
 *
 * SYNOPSIS:
 *    bool UIFDV_MoveCursorForward(t_UIFileDiffView *View,int Pane);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Pane [I] -- The pane
 *
 * FUNCTION:
 *    Moves the cursor forward one character (going to the next line at the
 *    end of a line).
 *
 * RETURNS:
 *    true -- The cursor was moved
 *    false -- The cursor is already at the end of the text
 *
 * SEE ALSO:
 *    UIFDV_FindText()
 ******************************************************************************/
bool UIFDV_MoveCursorForward(t_UIFileDiffView *View,int Pane)
{
    struct W32FDPos Next;

    if(!PaneOK(View,Pane))
        return false;
    Next=View->Text[Pane].NextChar(View->Text[Pane].GetCursor());
    if(Next==View->Text[Pane].GetCursor())
        return false;
    View->Text[Pane].Select(Next,Next);
    return true;
}
