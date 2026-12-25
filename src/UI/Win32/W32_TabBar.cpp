/*******************************************************************************
 * FILENAME:
 *    W32_TabBar.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the bar with the tabs for the comparisons.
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
#include "UI/Win32/W32_TabBar.h"
#include <utility>

/*** DEFINES                  ***/
#define TABBAR_CLASS            L"WeldTabBar"

/* Sizes (before scaling) */
#define TAB_PADDING             8
#define TAB_MARGIN              6       // Above and below the text
#define TAB_MAX_WIDTH           320
#define CLOSE_SIZE              14
#define CLOSE_CROSS_INSET       4
#define TEXT_SLOP               2       // Bold letters can lean past their width
#define CURRENT_BAR             2       // The line above the current tab
#define WHEEL_STEP              60

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    W32TabBar::W32TabBar
 *
 * SYNOPSIS:
 *    W32TabBar::W32TabBar();
 *    bool W32TabBar::Create(HWND Parent);
 *
 * PARAMETERS:
 *    Parent [I] -- The window to put the bar in
 *
 * FUNCTION:
 *    Sets up / makes the tab bar.
 *
 * RETURNS:
 *    true -- The bar was made
 *    false -- There was an error
 *
 * SEE ALSO:
 *
 ******************************************************************************/
W32TabBar::W32TabBar()
{
    Win=NULL;
    ToolTipWin=NULL;
    Current=-1;
    ScrollX=0;
    HotTab=-1;
    HotClose=false;
    PressedClose=-1;
    Dragging=false;
}

bool W32TabBar::Create(HWND Parent)
{
    if(!W32_RegisterClass(TABBAR_CLASS,WindowProc,CS_HREDRAW|CS_VREDRAW,
            IDC_ARROW,NULL))
    {
        return false;
    }
    Win=W32_MakeWindow(Parent,TABBAR_CLASS,L"",0,0,0,this);
    if(Win==NULL)
        return false;

    ToolTipWin=W32_MakeToolTips(Win);
    UpdateToolTip();
    return true;
}

/*******************************************************************************
 * NAME:
 *    W32TabBar::GetHeight
 *
 * SYNOPSIS:
 *    int W32TabBar::GetHeight(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets how tall the bar needs to be.
 *
 * RETURNS:
 *    The height in pixels (0 if there are no tabs).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
int W32TabBar::GetHeight(void)
{
    if(Tabs.empty())
        return 0;
    return W32_GetFontHeight(W32_GetUIFont())+W32_Scale(TAB_MARGIN)*2;
}

/*******************************************************************************
 * NAME:
 *    W32TabBar::Add
 *
 * SYNOPSIS:
 *    void W32TabBar::Add(HWND Content,const std::wstring &Label);
 *    void W32TabBar::Remove(int Index);
 *    void W32TabBar::SetLabel(int Index,const std::wstring &Label,
 *          const std::wstring &ToolTip);
 *    void W32TabBar::SetCurrent(int Index);
 *    int W32TabBar::Find(HWND Content);
 *
 * PARAMETERS:
 *    Content [I] -- The window that goes with the tab
 *    Label [I] -- The text on the tab
 *    ToolTip [I] -- The tool tip for the tab
 *    Index [I] -- The index of the tab
 *
 * FUNCTION:
 *    Adds, removes, changes, picks, or finds a tab.  If the current tab is
 *    removed then the one after it becomes the current one.
 *
 * RETURNS:
 *    The index of the tab or -1 if it isn't here (Find()).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void W32TabBar::Add(HWND Content,const std::wstring &Label)
{
    struct W32Tab Tab;

    Tab.Content=Content;
    Tab.Label=Label;
    SetRectEmpty(&Tab.Rect);
    SetRectEmpty(&Tab.Close);
    Tabs.push_back(Tab);
    if(Current<0)
        Current=0;
    Layout();
}

void W32TabBar::Remove(int Index)
{
    if(Index<0 || Index>=(int)Tabs.size())
        return;
    Tabs.erase(Tabs.begin()+Index);
    if(Current>Index)
        Current--;
    if(Current>=(int)Tabs.size())
        Current=(int)Tabs.size()-1;
    HotTab=-1;
    PressedClose=-1;
    Dragging=false;
    ShowCurrent();
}

void W32TabBar::SetLabel(int Index,const std::wstring &Label,
        const std::wstring &ToolTip)
{
    if(Index<0 || Index>=(int)Tabs.size())
        return;
    Tabs[Index].ToolTip=ToolTip;
    if(Tabs[Index].Label!=Label)
    {
        Tabs[Index].Label=Label;
        Layout();
    }
    UpdateToolTip();
}

void W32TabBar::SetCurrent(int Index)
{
    if(Index<0 || Index>=(int)Tabs.size())
        return;
    Current=Index;
    ShowCurrent();
}

int W32TabBar::Find(HWND Content)
{
    int r;

    for(r=0;r<(int)Tabs.size();r++)
        if(Tabs[r].Content==Content)
            return r;
    return -1;
}

/*******************************************************************************
 * NAME:
 *    W32TabBar::Layout
 *
 * SYNOPSIS:
 *    void W32TabBar::Layout(void);
 *    void W32TabBar::ShowCurrent(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Layout() works out where each tab goes.  ShowCurrent() does this and
 *    makes sure the current tab can be seen.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void W32TabBar::Layout(void)
{
    RECT Client;
    size_t r;
    int Total;
    int Width;
    int Pad;
    int Close;
    int x;

    GetClientRect(Win,&Client);
    Pad=W32_Scale(TAB_PADDING);
    Close=W32_Scale(CLOSE_SIZE);
    Total=0;
    for(r=0;r<Tabs.size();r++)
    {
        /* Leave room for it to be bold when it's the current one */
        Width=W32_GetTextWidth(W32_GetUIFont(true),Tabs[r].Label);
        Width+=Pad*3+Close+W32_Scale(TEXT_SLOP);
        if(Width>W32_Scale(TAB_MAX_WIDTH))
            Width=W32_Scale(TAB_MAX_WIDTH);
        Tabs[r].Rect.right=Width;       // Fixed up below
        Total+=Width;
    }

    if(ScrollX>Total-Client.right)
        ScrollX=Total-Client.right;
    if(ScrollX<0)
        ScrollX=0;

    x=-ScrollX;
    for(r=0;r<Tabs.size();r++)
    {
        Width=Tabs[r].Rect.right;
        SetRect(&Tabs[r].Rect,x,0,x+Width,Client.bottom);
        SetRect(&Tabs[r].Close,x+Width-Pad-Close,(Client.bottom-Close)/2,
                x+Width-Pad,(Client.bottom-Close)/2+Close);
        x+=Width;
    }
    InvalidateRect(Win,NULL,FALSE);
}

void W32TabBar::ShowCurrent(void)
{
    RECT Client;

    Layout();
    if(Current<0)
        return;
    GetClientRect(Win,&Client);
    if(Tabs[Current].Rect.right>Client.right)
        ScrollX+=Tabs[Current].Rect.right-Client.right;
    if(Tabs[Current].Rect.left<0)
        ScrollX+=Tabs[Current].Rect.left;
    Layout();
}

/*******************************************************************************
 * NAME:
 *    W32TabBar::Paint
 *
 * SYNOPSIS:
 *    void W32TabBar::Paint(void);
 *    void W32TabBar::PaintTab(HDC DC,int Index);
 *
 * PARAMETERS:
 *    DC [I] -- Where to draw
 *    Index [I] -- The tab to draw
 *
 * FUNCTION:
 *    Draws the bar / one of the tabs.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void W32TabBar::Paint(void)
{
    W32PaintBuffer Paint(Win);
    int r;

    W32_FillRect(Paint.DC,0,0,Paint.Client.right,Paint.Client.bottom,
            GetSysColor(COLOR_BTNFACE));
    W32_FillRect(Paint.DC,0,Paint.Client.bottom-1,Paint.Client.right,
            Paint.Client.bottom,GetSysColor(COLOR_BTNSHADOW));
    for(r=0;r<(int)Tabs.size();r++)
        PaintTab(Paint.DC,r);
}

void W32TabBar::PaintTab(HDC DC,int Index)
{
    const struct W32Tab &Tab=Tabs[Index];
    COLORREF Back;
    HGDIOBJ OldFont;
    HGDIOBJ OldPen;
    HPEN Pen;
    RECT Text;
    int Inset;

    Back=GetSysColor(COLOR_BTNFACE);
    if(Index==Current)
        Back=GetSysColor(COLOR_WINDOW);
    else if(Index==HotTab)
        Back=W32_Blend(Back,GetSysColor(COLOR_WINDOW),128);
    /* The current tab covers the line at the bottom */
    W32_FillRect(DC,Tab.Rect.left,Tab.Rect.top,Tab.Rect.right-1,
            Tab.Rect.bottom-(Index==Current?0:1),Back);
    W32_FillRect(DC,Tab.Rect.right-1,Tab.Rect.top,Tab.Rect.right,
            Tab.Rect.bottom,GetSysColor(COLOR_BTNSHADOW));
    if(Index==Current)
    {
        W32_FillRect(DC,Tab.Rect.left,Tab.Rect.top,Tab.Rect.right-1,
                Tab.Rect.top+W32_Scale(CURRENT_BAR),
                GetSysColor(COLOR_HIGHLIGHT));
    }

    SetBkMode(DC,TRANSPARENT);
    SetTextColor(DC,GetSysColor(Index==Current?COLOR_WINDOWTEXT:
            COLOR_BTNTEXT));
    OldFont=SelectObject(DC,W32_GetUIFont(Index==Current));
    Text=Tab.Rect;
    Text.left+=W32_Scale(TAB_PADDING);
    Text.right=Tab.Close.left-W32_Scale(TAB_PADDING)/2;
    DrawTextW(DC,Tab.Label.c_str(),(int)Tab.Label.size(),&Text,DT_SINGLELINE|
            DT_VCENTER|DT_NOPREFIX|DT_END_ELLIPSIS);
    SelectObject(DC,OldFont);

    if(Index==HotTab && HotClose)
    {
        W32_FillRect(DC,Tab.Close.left,Tab.Close.top,Tab.Close.right,
                Tab.Close.bottom,W32_Blend(Back,
                GetSysColor(COLOR_WINDOWTEXT),PressedClose==Index?80:40));
    }
    Inset=W32_Scale(CLOSE_CROSS_INSET);
    Pen=CreatePen(PS_SOLID,W32_Scale(1),W32_Blend(Back,
            GetSysColor(COLOR_WINDOWTEXT),180));
    OldPen=SelectObject(DC,Pen);
    MoveToEx(DC,Tab.Close.left+Inset,Tab.Close.top+Inset,NULL);
    LineTo(DC,Tab.Close.right-Inset,Tab.Close.bottom-Inset);
    MoveToEx(DC,Tab.Close.right-Inset-1,Tab.Close.top+Inset,NULL);
    LineTo(DC,Tab.Close.left+Inset-1,Tab.Close.bottom-Inset);
    SelectObject(DC,OldPen);
    DeleteObject(Pen);
}

/*******************************************************************************
 * NAME:
 *    W32TabBar::TabAt
 *
 * SYNOPSIS:
 *    int W32TabBar::TabAt(int x,int y,bool &OnClose);
 *
 * PARAMETERS:
 *    x [I] -- The x position in the bar
 *    y [I] -- The y position in the bar
 *    OnClose [O] -- The position is on the tab's close button
 *
 * FUNCTION:
 *    Finds the tab at a position.
 *
 * RETURNS:
 *    The index of the tab or -1 if there isn't one there.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
int W32TabBar::TabAt(int x,int y,bool &OnClose)
{
    POINT Pos;
    int r;

    OnClose=false;
    Pos.x=x;
    Pos.y=y;
    for(r=0;r<(int)Tabs.size();r++)
    {
        if(PtInRect(&Tabs[r].Rect,Pos))
        {
            OnClose=PtInRect(&Tabs[r].Close,Pos)!=FALSE;
            return r;
        }
    }
    return -1;
}

/*******************************************************************************
 * NAME:
 *    W32TabBar::MouseDown
 *
 * SYNOPSIS:
 *    void W32TabBar::MouseDown(int x,int y);
 *    void W32TabBar::MouseMove(int x,int y,bool Down);
 *    void W32TabBar::MouseUp(int x,int y);
 *    void W32TabBar::MiddleClick(int x,int y);
 *
 * PARAMETERS:
 *    x [I] -- The x position in the bar
 *    y [I] -- The y position in the bar
 *    Down [I] -- The left button is being held down
 *
 * FUNCTION:
 *    Handles the mouse.  Clicking picks a tab, dragging moves it.  The close
 *    button and the middle mouse button close a tab.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void W32TabBar::MouseDown(int x,int y)
{
    bool OnClose;
    int Index;

    Index=TabAt(x,y,OnClose);
    if(Index<0)
        return;
    SetCapture(Win);
    if(OnClose)
    {
        PressedClose=Index;
        InvalidateRect(Win,NULL,FALSE);
        return;
    }
    Dragging=true;
    if(Index!=Current)
    {
        SetCurrent(Index);
        SendMessageW(GetParent(Win),W32M_TAB_CHANGED,0,0);
    }
}

void W32TabBar::MouseMove(int x,int y,bool Down)
{
    TRACKMOUSEEVENT Track;
    bool OnClose;
    int Index;

    Index=TabAt(x,y,OnClose);
    if(Dragging && Down)
    {
        /* Only swap when the mouse will still be on the tab after it moves
           (or they would keep swapping back and forth) */
        if(Index>=0 && Index!=Current &&
                ((Index>Current && x>=Tabs[Index].Rect.right-
                (Tabs[Current].Rect.right-Tabs[Current].Rect.left)) ||
                (Index<Current && x<Tabs[Index].Rect.left+
                (Tabs[Current].Rect.right-Tabs[Current].Rect.left))))
        {
            std::swap(Tabs[Index],Tabs[Current]);
            Current=Index;
            Layout();
        }
        return;
    }
    if(Index==HotTab && OnClose==HotClose)
        return;

    HotTab=Index;
    HotClose=OnClose;
    UpdateToolTip();
    InvalidateRect(Win,NULL,FALSE);

    Track.cbSize=sizeof(Track);
    Track.dwFlags=TME_LEAVE;
    Track.hwndTrack=Win;
    Track.dwHoverTime=0;
    TrackMouseEvent(&Track);
}

void W32TabBar::MouseUp(int x,int y)
{
    bool OnClose;
    int Index;
    int Pressed;

    Pressed=PressedClose;
    PressedClose=-1;
    Dragging=false;
    ReleaseCapture();
    InvalidateRect(Win,NULL,FALSE);
    Index=TabAt(x,y,OnClose);
    if(Pressed>=0 && OnClose && Index==Pressed)
        SendMessageW(GetParent(Win),W32M_TAB_CLOSE,Index,0);
}

void W32TabBar::MiddleClick(int x,int y)
{
    bool OnClose;
    int Index;

    Index=TabAt(x,y,OnClose);
    if(Index>=0)
        SendMessageW(GetParent(Win),W32M_TAB_CLOSE,Index,0);
}

/*******************************************************************************
 * NAME:
 *    W32TabBar::UpdateToolTip
 *
 * SYNOPSIS:
 *    void W32TabBar::UpdateToolTip(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Changes the tool tip to the one for the tab the mouse is over.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void W32TabBar::UpdateToolTip(void)
{
    std::wstring Text;

    if(HotTab>=0 && HotTab<(int)Tabs.size())
        Text=HotClose?L"Close":Tabs[HotTab].ToolTip;
    W32_SetToolTip(ToolTipWin,Win,Text);
}

/*******************************************************************************
 * NAME:
 *    W32TabBar::WindowProc
 *
 * SYNOPSIS:
 *    static LRESULT CALLBACK W32TabBar::WindowProc(HWND Win,UINT Msg,
 *          WPARAM wParam,LPARAM lParam);
 *    LRESULT W32TabBar::HandleMessage(UINT Msg,WPARAM wParam,LPARAM lParam);
 *
 * PARAMETERS:
 *    Win [I] -- The window
 *    Msg [I] -- The message
 *    wParam [I] -- The first message argument
 *    lParam [I] -- The second message argument
 *
 * FUNCTION:
 *    Handles the messages for the tab bar.
 *
 * RETURNS:
 *    Depends on the message.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
LRESULT CALLBACK W32TabBar::WindowProc(HWND Win,UINT Msg,WPARAM wParam,
        LPARAM lParam)
{
    W32TabBar *This;

    This=(W32TabBar *)W32_GetWindowObject(Win,Msg,lParam);
    if(This==NULL || This->Win==NULL)
        return DefWindowProcW(Win,Msg,wParam,lParam);
    return This->HandleMessage(Msg,wParam,lParam);
}

LRESULT W32TabBar::HandleMessage(UINT Msg,WPARAM wParam,LPARAM lParam)
{
    switch(Msg)
    {
        case WM_PAINT:
            Paint();
        return 0;
        case WM_ERASEBKGND:
        return 1;
        case WM_SIZE:
            ShowCurrent();
        return 0;
        case WM_LBUTTONDOWN:
        case WM_LBUTTONDBLCLK:
            MouseDown(GET_X_LPARAM(lParam),GET_Y_LPARAM(lParam));
        return 0;
        case WM_MOUSEMOVE:
            MouseMove(GET_X_LPARAM(lParam),GET_Y_LPARAM(lParam),
                    (wParam&MK_LBUTTON)!=0);
        return 0;
        case WM_LBUTTONUP:
            MouseUp(GET_X_LPARAM(lParam),GET_Y_LPARAM(lParam));
        return 0;
        case WM_MBUTTONUP:
            MiddleClick(GET_X_LPARAM(lParam),GET_Y_LPARAM(lParam));
        return 0;
        case WM_CAPTURECHANGED:
            Dragging=false;
            PressedClose=-1;
        return 0;
        case WM_MOUSELEAVE:
            HotTab=-1;
            HotClose=false;
            InvalidateRect(Win,NULL,FALSE);
        return 0;
        case WM_MOUSEWHEEL:
            ScrollX-=GET_WHEEL_DELTA_WPARAM(wParam)*W32_Scale(WHEEL_STEP)/
                    WHEEL_DELTA;
            Layout();
        return 0;
        default:
        break;
    }
    return DefWindowProcW(Win,Msg,wParam,lParam);
}
