/*******************************************************************************
 * FILENAME:
 *    W32_TabBar.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the bar with the tabs for the comparisons.  The Windows
 *    tab control can't have close buttons or be reordered with the mouse, so
 *    this draws its own.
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
#ifndef __W32_TABBAR_H_
#define __W32_TABBAR_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/Win32/W32_Common.h"
#include <string>
#include <vector>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
struct W32Tab
{
    HWND Content;           // What is shown when this tab is picked
    std::wstring Label;
    std::wstring ToolTip;
    RECT Rect;              // Where the tab was drawn
    RECT Close;             // Where the close button was drawn
};

/***  CLASS DEFINITIONS                ***/
/* Sends W32M_TAB_CHANGED and W32M_TAB_CLOSE to the parent window when the user
   does something.  The functions here do not send them. */
class W32TabBar
{
    public:
        HWND Win;
        std::vector<struct W32Tab> Tabs;
        int Current;            // -1 if there are no tabs

        W32TabBar();
        bool Create(HWND Parent);
        int GetHeight(void);
        void Add(HWND Content,const std::wstring &Label);
        void Remove(int Index);
        void SetLabel(int Index,const std::wstring &Label,
                const std::wstring &ToolTip);
        void SetCurrent(int Index);
        int Find(HWND Content);

    private:
        HWND ToolTipWin;
        int ScrollX;
        int HotTab;             // The tab the mouse is over (-1 for none)
        bool HotClose;          // The mouse is over the tab's close button
        int PressedClose;       // The close button being clicked (or -1)
        bool Dragging;          // The current tab is being dragged

        static LRESULT CALLBACK WindowProc(HWND Win,UINT Msg,WPARAM wParam,
                LPARAM lParam);
        LRESULT HandleMessage(UINT Msg,WPARAM wParam,LPARAM lParam);
        void Layout(void);
        void ShowCurrent(void);
        void Paint(void);
        void PaintTab(HDC DC,int Index);
        int TabAt(int x,int y,bool &OnClose);
        void MouseDown(int x,int y);
        void MouseMove(int x,int y,bool Down);
        void MouseUp(int x,int y);
        void MiddleClick(int x,int y);
        void UpdateToolTip(void);
};

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/

#endif   /* end of "#ifndef __W32_TABBAR_H_" */
