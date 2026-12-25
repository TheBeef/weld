/*******************************************************************************
 * FILENAME:
 *    W32_FDChunkMap.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the overview map.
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
#include "UI/Win32/W32_FDChunkMap.h"
#include "UI/Win32/W32_Colors.h"
#include <algorithm>

/*** DEFINES                  ***/
#define CHUNKMAP_CLASS          L"WeldChunkMap"

#define PAGE_ALPHA              30      // How dark the visible area is

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    W32FDChunkMap::W32FDChunkMap
 *
 * SYNOPSIS:
 *    W32FDChunkMap::W32FDChunkMap();
 *    bool W32FDChunkMap::Create(HWND Parent,W32FDTextEdit *Editor);
 *    void W32FDChunkMap::Redraw(void);
 *
 * PARAMETERS:
 *    Parent [I] -- The window to put the map in
 *    Editor [I] -- The text pane this map is for
 *
 * FUNCTION:
 *    Sets up / makes / redraws the overview map.
 *
 * RETURNS:
 *    true -- The map was made
 *    false -- There was an error
 *
 * SEE ALSO:
 *
 ******************************************************************************/
W32FDChunkMap::W32FDChunkMap()
{
    Win=NULL;
    Edit=NULL;
}

bool W32FDChunkMap::Create(HWND Parent,W32FDTextEdit *Editor)
{
    Edit=Editor;
    if(!W32_RegisterClass(CHUNKMAP_CLASS,WindowProc,CS_HREDRAW|CS_VREDRAW,
            IDC_HAND,NULL))
    {
        return false;
    }
    Win=W32_MakeWindow(Parent,CHUNKMAP_CLASS,L"",WS_VISIBLE,0,0,this);
    return Win!=NULL;
}

void W32FDChunkMap::Redraw(void)
{
    InvalidateRect(Win,NULL,FALSE);
}

/*******************************************************************************
 * NAME:
 *    W32FDChunkMap::Paint
 *
 * SYNOPSIS:
 *    void W32FDChunkMap::Paint(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Draws the chunks and the visible area.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void W32FDChunkMap::Paint(void)
{
    W32PaintBuffer Paint(Win);
    COLORREF Back;
    COLORREF Fore;
    double Scale;
    double TopLine;
    double PageLines;
    double MaxTopLine;
    size_t r;
    int Width;
    int y0;
    int y1;
    int x;
    int y;

    Back=GetSysColor(COLOR_WINDOW);
    Fore=GetSysColor(COLOR_WINDOWTEXT);
    Width=Paint.Client.right;
    W32_FillRect(Paint.DC,0,0,Width,Paint.Client.bottom,Back);

    Scale=(double)Paint.Client.bottom/std::max(1,Edit->GetLineCount());
    Edit->GetScroll(TopLine,PageLines,MaxTopLine);

    /* The visible area is a grey box with an outline.  The chunks are drawn
       on top so they are easy to see. */
    y0=(int)(TopLine*Scale);
    y1=y0+std::max(W32_Scale(4),(int)(PageLines*Scale));
    y1=std::min(y1,(int)Paint.Client.bottom);
    W32_FillRect(Paint.DC,0,y0,Width,y1,W32_Blend(Back,Fore,PAGE_ALPHA));

    const std::vector<struct UIFDVLineHighlight> &HL=
            Edit->GetLineHighlights();
    for(r=0;r<HL.size();r++)
    {
        y=(int)(HL[r].StartLine*Scale);
        W32_FillRect(Paint.DC,1,y,Width-1,std::max(y+W32_Scale(2),
                (int)(HL[r].EndLine*Scale)),W32Color_ChunkLine(HL[r].Tag));
    }

    x=Width-1;
    Fore=W32_Blend(Back,Fore,160);
    W32_FillRect(Paint.DC,0,y0,Width,y0+1,Fore);
    W32_FillRect(Paint.DC,0,y1-1,Width,y1,Fore);
    W32_FillRect(Paint.DC,0,y0,1,y1,Fore);
    W32_FillRect(Paint.DC,x,y0,Width,y1,Fore);
}

/*******************************************************************************
 * NAME:
 *    W32FDChunkMap::ScrollTo
 *
 * SYNOPSIS:
 *    void W32FDChunkMap::ScrollTo(int y);
 *
 * PARAMETERS:
 *    y [I] -- The y position in this window
 *
 * FUNCTION:
 *    Scrolls the pane so the matching part of the file is in the middle.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void W32FDChunkMap::ScrollTo(int y)
{
    double TopLine;
    double PageLines;
    double MaxTopLine;
    RECT Client;

    GetClientRect(Win,&Client);
    if(Client.bottom<=0)
        return;
    Edit->GetScroll(TopLine,PageLines,MaxTopLine);
    Edit->SetScroll((double)y/Client.bottom*Edit->GetLineCount()-
            PageLines/2);
}

/*******************************************************************************
 * NAME:
 *    W32FDChunkMap::WindowProc
 *
 * SYNOPSIS:
 *    static LRESULT CALLBACK W32FDChunkMap::WindowProc(HWND Win,UINT Msg,
 *          WPARAM wParam,LPARAM lParam);
 *    LRESULT W32FDChunkMap::HandleMessage(UINT Msg,WPARAM wParam,
 *          LPARAM lParam);
 *
 * PARAMETERS:
 *    Win [I] -- The window
 *    Msg [I] -- The message
 *    wParam [I] -- The first message argument
 *    lParam [I] -- The second message argument
 *
 * FUNCTION:
 *    Handles the messages for the overview map.  Clicking or dragging scrolls
 *    the pane.
 *
 * RETURNS:
 *    Depends on the message.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
LRESULT CALLBACK W32FDChunkMap::WindowProc(HWND Win,UINT Msg,WPARAM wParam,
        LPARAM lParam)
{
    W32FDChunkMap *This;

    This=(W32FDChunkMap *)W32_GetWindowObject(Win,Msg,lParam);
    if(This==NULL || This->Win==NULL)
        return DefWindowProcW(Win,Msg,wParam,lParam);
    return This->HandleMessage(Msg,wParam,lParam);
}

LRESULT W32FDChunkMap::HandleMessage(UINT Msg,WPARAM wParam,LPARAM lParam)
{
    switch(Msg)
    {
        case WM_PAINT:
            Paint();
        return 0;
        case WM_ERASEBKGND:
        return 1;
        case WM_LBUTTONDOWN:
            SetCapture(Win);
            ScrollTo(GET_Y_LPARAM(lParam));
        return 0;
        case WM_MOUSEMOVE:
            if(wParam&MK_LBUTTON)
                ScrollTo(GET_Y_LPARAM(lParam));
        return 0;
        case WM_LBUTTONUP:
            ReleaseCapture();
        return 0;
        case WM_MOUSEWHEEL:
        return SendMessageW(Edit->Win,Msg,wParam,lParam);
        default:
        break;
    }
    return DefWindowProcW(Win,Msg,wParam,lParam);
}
