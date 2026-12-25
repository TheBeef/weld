/*******************************************************************************
 * FILENAME:
 *    W32_MessageBar.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the bar at the top of a view that shows messages (like
 *    "Files are identical") with buttons.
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
#ifndef __W32_MESSAGEBAR_H_
#define __W32_MESSAGEBAR_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/UIMessageBar.h"
#include "UI/Win32/W32_Common.h"
#include <vector>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/

/***  CLASS DEFINITIONS                ***/
/* Sends W32M_MSGBAR_BUTTON to the parent window when a button is clicked and
   W32M_MSGBAR_RESIZE when the parent needs to move things around (when it's
   shown, hidden, or changes height). */
class W32MessageBar
{
    public:
        HWND Win;

        W32MessageBar();
        bool Create(HWND Parent);
        void ShowMessage(const struct UIMessage &Msg);
        void ClearMessage(int MsgID);
        int GetHeight(int Width);

    private:
        std::vector<struct UIMessage> Messages;     // The last one is shown
        std::vector<HWND> Buttons;

        static LRESULT CALLBACK WindowProc(HWND Win,UINT Msg,WPARAM wParam,
                LPARAM lParam);
        LRESULT HandleMessage(UINT Msg,WPARAM wParam,LPARAM lParam);
        void ShowTop(void);
        void GetTextRects(HDC DC,int Width,RECT &Primary,RECT &Secondary);
        void MoveButtons(void);
        void Paint(void);
};

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/

#endif   /* end of "#ifndef __W32_MESSAGEBAR_H_" */
