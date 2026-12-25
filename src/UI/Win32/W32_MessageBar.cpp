/*******************************************************************************
 * FILENAME:
 *    W32_MessageBar.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the bar at the top of a view that shows messages.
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
#include "UI/Win32/W32_MessageBar.h"
#include "OS/Win/Win_Str.h"
#include "UI/Win32/W32_Icons.h"

/*** DEFINES                  ***/
#define MESSAGEBAR_CLASS        L"WeldMessageBar"

#define ID_FIRST_BUTTON         100

/* Sizes (before scaling) */
#define MARGIN_X                6
#define MARGIN_Y                5
#define BUTTON_PADDING          12
#define BUTTON_HEIGHT           24

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    W32MessageBar::W32MessageBar
 *
 * SYNOPSIS:
 *    W32MessageBar::W32MessageBar();
 *    bool W32MessageBar::Create(HWND Parent);
 *
 * PARAMETERS:
 *    Parent [I] -- The window to put the bar in
 *
 * FUNCTION:
 *    Sets up / makes an (empty, hidden) message bar.
 *
 * RETURNS:
 *    true -- The bar was made
 *    false -- There was an error
 *
 * SEE ALSO:
 *    W32MessageBar::ShowMessage()
 ******************************************************************************/
W32MessageBar::W32MessageBar()
{
    Win=NULL;
}

bool W32MessageBar::Create(HWND Parent)
{
    if(!W32_RegisterClass(MESSAGEBAR_CLASS,WindowProc,CS_HREDRAW|CS_VREDRAW,
            IDC_ARROW,NULL))
    {
        return false;
    }
    Win=W32_MakeWindow(Parent,MESSAGEBAR_CLASS,L"",WS_CLIPCHILDREN,
            WS_EX_CONTROLPARENT,0,this);
    return Win!=NULL;
}

/*******************************************************************************
 * NAME:
 *    W32MessageBar::ShowMessage
 *
 * SYNOPSIS:
 *    void W32MessageBar::ShowMessage(const struct UIMessage &Msg);
 *    void W32MessageBar::ClearMessage(int MsgID);
 *
 * PARAMETERS:
 *    Msg [I] -- The message to show
 *    MsgID [I] -- The message to remove
 *
 * FUNCTION:
 *    Shows / removes a message.  A message with the same ID replaces the old
 *    one.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void W32MessageBar::ShowMessage(const struct UIMessage &Msg)
{
    int r;

    for(r=(int)Messages.size()-1;r>=0;r--)
        if(Messages[r].MsgID==Msg.MsgID)
            Messages.erase(Messages.begin()+r);
    Messages.push_back(Msg);
    ShowTop();
}

void W32MessageBar::ClearMessage(int MsgID)
{
    bool Found;
    int r;

    Found=false;
    for(r=(int)Messages.size()-1;r>=0;r--)
    {
        if(Messages[r].MsgID==MsgID)
        {
            Messages.erase(Messages.begin()+r);
            Found=true;
        }
    }
    if(Found)
        ShowTop();
}

/*******************************************************************************
 * NAME:
 *    W32MessageBar::ShowTop
 *
 * SYNOPSIS:
 *    void W32MessageBar::ShowTop(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Shows the newest message (or hides the bar if there are none).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void W32MessageBar::ShowTop(void)
{
    HWND Bttn;
    size_t r;

    for(r=0;r<Buttons.size();r++)
        DestroyWindow(Buttons[r]);
    Buttons.clear();

    if(!Messages.empty())
    {
        const struct UIMessage &Msg=Messages.back();
        for(r=0;r<Msg.Buttons.size();r++)
        {
            Bttn=W32_MakeWindow(Win,L"BUTTON",
                    Win_UTF8ToWide(Msg.Buttons[r]).c_str(),
                    WS_VISIBLE|WS_TABSTOP,0,ID_FIRST_BUTTON+(int)r);
            Buttons.push_back(Bttn);
        }
    }
    ShowWindow(Win,Messages.empty()?SW_HIDE:SW_SHOWNA);
    SendMessageW(GetParent(Win),W32M_MSGBAR_RESIZE,0,0);
    MoveButtons();
    InvalidateRect(Win,NULL,FALSE);
}

/*******************************************************************************
 * NAME:
 *    W32MessageBar::GetTextRects
 *
 * SYNOPSIS:
 *    void W32MessageBar::GetTextRects(HDC DC,int Width,RECT &Primary,
 *          RECT &Secondary);
 *    int W32MessageBar::GetHeight(int Width);
 *    void W32MessageBar::MoveButtons(void);
 *
 * PARAMETERS:
 *    DC [I] -- What will be drawn on
 *    Width [I] -- The width of the bar
 *    Primary [O] -- Where the main text goes
 *    Secondary [O] -- Where the text under it goes
 *
 * FUNCTION:
 *    Works out where the text goes, how tall the bar needs to be to fit it, and
 *    moves the buttons to where they go.
 *
 * RETURNS:
 *    The height in pixels, 0 if there are no messages (GetHeight()).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void W32MessageBar::GetTextRects(HDC DC,int Width,RECT &Primary,
        RECT &Secondary)
{
    std::wstring Text;
    HGDIOBJ OldFont;
    size_t r;
    int Left;
    int Right;

    const struct UIMessage &Msg=Messages.back();
    Left=W32_Scale(MARGIN_X)*2+W32_Scale(W32ICON_SIZE);
    Right=Width-W32_Scale(MARGIN_X);
    for(r=0;r<Msg.Buttons.size();r++)
    {
        Right-=W32_GetTextWidth(W32_GetUIFont(),
                Win_UTF8ToWide(Msg.Buttons[r]))+W32_Scale(BUTTON_PADDING)*2+
                W32_Scale(MARGIN_X);
    }
    if(Right<Left+W32_Scale(50))
        Right=Left+W32_Scale(50);

    SetRect(&Primary,Left,W32_Scale(MARGIN_Y),Right,W32_Scale(MARGIN_Y));
    Text=Win_UTF8ToWide(Msg.Primary);
    OldFont=SelectObject(DC,W32_GetUIFont(true));
    DrawTextW(DC,Text.c_str(),(int)Text.size(),&Primary,
            DT_WORDBREAK|DT_NOPREFIX|DT_CALCRECT|DT_EDITCONTROL);
    Primary.right=Right;

    SetRect(&Secondary,Left,Primary.bottom,Right,Primary.bottom);
    if(!Msg.Secondary.empty())
    {
        Text=Win_UTF8ToWide(Msg.Secondary);
        SelectObject(DC,W32_GetUIFont());
        DrawTextW(DC,Text.c_str(),(int)Text.size(),&Secondary,
                DT_WORDBREAK|DT_NOPREFIX|DT_CALCRECT|DT_EDITCONTROL);
        Secondary.right=Right;
    }
    SelectObject(DC,OldFont);
}

int W32MessageBar::GetHeight(int Width)
{
    RECT Primary;
    RECT Secondary;
    HDC DC;
    int Height;

    if(Messages.empty())
        return 0;
    DC=GetDC(Win);
    GetTextRects(DC,Width,Primary,Secondary);
    ReleaseDC(Win,DC);
    Height=W32_Scale(BUTTON_HEIGHT);
    if(Secondary.bottom-Primary.top>Height)
        Height=Secondary.bottom-Primary.top;
    return Height+W32_Scale(MARGIN_Y)*2;
}

void W32MessageBar::MoveButtons(void)
{
    RECT Client;
    int Width;
    int r;
    int x;

    GetClientRect(Win,&Client);
    x=Client.right;
    for(r=(int)Buttons.size()-1;r>=0;r--)
    {
        Width=W32_GetTextWidth(W32_GetUIFont(),
                Win_UTF8ToWide(W32_GetText(Buttons[r])))+
                W32_Scale(BUTTON_PADDING)*2;
        x-=Width+W32_Scale(MARGIN_X);
        W32_MoveWindow(Buttons[r],x,(Client.bottom-W32_Scale(BUTTON_HEIGHT))/2,
                Width,W32_Scale(BUTTON_HEIGHT));
    }
}

/*******************************************************************************
 * NAME:
 *    W32MessageBar::Paint
 *
 * SYNOPSIS:
 *    void W32MessageBar::Paint(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Draws the icon and the text.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void W32MessageBar::Paint(void)
{
    W32PaintBuffer Paint(Win);
    e_W32IconType Icon;
    std::wstring Text;
    COLORREF Back;
    HGDIOBJ OldFont;
    RECT Primary;
    RECT Secondary;

    if(Messages.empty())
        return;
    const struct UIMessage &Msg=Messages.back();
    switch(Msg.Level)
    {
        case e_UIMsgLevel_Warning:
            Icon=e_W32Icon_Error;
            Back=RGB(0xfc,0xf0,0xc0);
        break;
        case e_UIMsgLevel_Error:
            Icon=e_W32Icon_Exclamation;
            Back=RGB(0xf8,0xd0,0xd0);
        break;
        case e_UIMsgLevel_Info:
        case e_UIMsgLevelMAX:
        default:
            Icon=e_W32Icon_Information;
            Back=RGB(0xd8,0xe8,0xf8);
        break;
    }
    W32_FillRect(Paint.DC,0,0,Paint.Client.right,Paint.Client.bottom,Back);
    W32_FillRect(Paint.DC,0,Paint.Client.bottom-1,Paint.Client.right,
            Paint.Client.bottom,W32_Blend(Back,RGB(0,0,0),60));
    DrawIconEx(Paint.DC,W32_Scale(MARGIN_X),(Paint.Client.bottom-
            W32_Scale(W32ICON_SIZE))/2,W32Icon_Get(Icon),
            W32_Scale(W32ICON_SIZE),W32_Scale(W32ICON_SIZE),0,NULL,
            DI_NORMAL);

    /* The background is always light so the text is always black */
    SetBkMode(Paint.DC,TRANSPARENT);
    SetTextColor(Paint.DC,RGB(0,0,0));
    GetTextRects(Paint.DC,Paint.Client.right,Primary,Secondary);
    if(Msg.Secondary.empty())
    {
        OffsetRect(&Primary,0,(Paint.Client.bottom-
                (Primary.bottom-Primary.top))/2-Primary.top);
    }
    Text=Win_UTF8ToWide(Msg.Primary);
    OldFont=SelectObject(Paint.DC,W32_GetUIFont(true));
    DrawTextW(Paint.DC,Text.c_str(),(int)Text.size(),&Primary,
            DT_WORDBREAK|DT_NOPREFIX|DT_EDITCONTROL);
    Text=Win_UTF8ToWide(Msg.Secondary);
    SelectObject(Paint.DC,W32_GetUIFont());
    DrawTextW(Paint.DC,Text.c_str(),(int)Text.size(),&Secondary,
            DT_WORDBREAK|DT_NOPREFIX|DT_EDITCONTROL);
    SelectObject(Paint.DC,OldFont);
}

/*******************************************************************************
 * NAME:
 *    W32MessageBar::WindowProc
 *
 * SYNOPSIS:
 *    static LRESULT CALLBACK W32MessageBar::WindowProc(HWND Win,UINT Msg,
 *          WPARAM wParam,LPARAM lParam);
 *    LRESULT W32MessageBar::HandleMessage(UINT Msg,WPARAM wParam,
 *          LPARAM lParam);
 *
 * PARAMETERS:
 *    Win [I] -- The window
 *    Msg [I] -- The message
 *    wParam [I] -- The first message argument
 *    lParam [I] -- The second message argument
 *
 * FUNCTION:
 *    Handles the messages for the message bar.
 *
 * RETURNS:
 *    Depends on the message.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
LRESULT CALLBACK W32MessageBar::WindowProc(HWND Win,UINT Msg,WPARAM wParam,
        LPARAM lParam)
{
    W32MessageBar *This;

    This=(W32MessageBar *)W32_GetWindowObject(Win,Msg,lParam);
    if(This==NULL || This->Win==NULL)
        return DefWindowProcW(Win,Msg,wParam,lParam);
    return This->HandleMessage(Msg,wParam,lParam);
}

LRESULT W32MessageBar::HandleMessage(UINT Msg,WPARAM wParam,LPARAM lParam)
{
    switch(Msg)
    {
        case WM_PAINT:
            Paint();
        return 0;
        case WM_ERASEBKGND:
        return 1;
        case WM_SIZE:
            MoveButtons();
        return 0;
        case WM_COMMAND:
            /* Post it because the program will probably remove the message,
               which frees the button we are in the middle of handling */
            if(HIWORD(wParam)==BN_CLICKED && !Messages.empty())
            {
                PostMessageW(GetParent(Win),W32M_MSGBAR_BUTTON,
                        Messages.back().MsgID,LOWORD(wParam)-
                        ID_FIRST_BUTTON);
            }
        return 0;
        default:
        break;
    }
    return DefWindowProcW(Win,Msg,wParam,lParam);
}
