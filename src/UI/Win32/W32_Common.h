/*******************************************************************************
 * FILENAME:
 *    W32_Common.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the helper functions that are used by the rest of the
 *    Win32 GUI (making windows, fonts, DPI scaling, off screen drawing, etc).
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
#ifndef __W32_COMMON_H_
#define __W32_COMMON_H_

/***  HEADER FILES TO INCLUDE          ***/
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <string>

/***  DEFINES                          ***/
/* Messages our own windows send to each other.
   W32M_KEY: Sent to the view in the current tab before a key is handled.
             wParam is the virtual key.  Returns TRUE if the view used it. */
#define W32M_KEY                (WM_APP+1)
#define W32M_MSGBAR_BUTTON      (WM_APP+2)  // wParam=MsgID, lParam=Button
#define W32M_MSGBAR_RESIZE      (WM_APP+3)  // The message bar changed height
#define W32M_TAB_CHANGED        (WM_APP+4)  // The user picked a tab
#define W32M_TAB_CLOSE          (WM_APP+5)  // wParam=The tab index
#define W32M_DEFERRED           (WM_APP+6)  // A window's own delayed work

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/

/***  CLASS DEFINITIONS                ***/
/* Draws to an off screen bitmap which is copied to the window when this is
   destroyed (stops flicker).  Only use this to handle WM_PAINT. */
class W32PaintBuffer
{
    public:
        HDC DC;                 // Draw using this
        RECT Client;            // The size of the window's client area

        W32PaintBuffer(HWND NewWin);
        ~W32PaintBuffer();

    private:
        HWND Win;
        PAINTSTRUCT PS;
        HBITMAP Bitmap;
        HGDIOBJ OldBitmap;

        W32PaintBuffer(const W32PaintBuffer &);
        W32PaintBuffer &operator=(const W32PaintBuffer &);
};

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
HINSTANCE W32_Instance(void);
int W32_Scale(int Pixels);
int W32_Unscale(int Pixels);

HFONT W32_GetUIFont(bool Bold=false,bool Italic=false,bool StrikeOut=false);
HFONT W32_GetFixedFont(void);
std::wstring W32_GetFixedFontName(void);
bool W32_IsFontInstalled(const std::wstring &Name);
int W32_GetFontHeight(HFONT Font);
int W32_GetTextWidth(HFONT Font,const std::wstring &Text);

bool W32_RegisterClass(const wchar_t *Name,WNDPROC Proc,UINT Style,
        const wchar_t *Cursor,HBRUSH Background);
HWND W32_MakeWindow(HWND Parent,const wchar_t *Class,const wchar_t *Text,
        DWORD Style,DWORD ExStyle,int ID,void *Param=NULL);
void W32_MoveWindow(HWND Win,int x,int y,int Width,int Height);
void *W32_GetWindowObject(HWND Win,UINT Msg,LPARAM lParam);

HWND W32_MakeToolTips(HWND Parent);
void W32_SetToolTip(HWND ToolTips,HWND Ctrl,const std::wstring &Text);

std::string W32_GetText(HWND Win);
void W32_SetText(HWND Win,const std::string &Text);
std::wstring W32_AddCR(const std::wstring &Text);
std::wstring W32_RemoveCR(const std::wstring &Text);
bool W32_SetClipboardText(HWND Win,const std::wstring &Text);
bool W32_GetClipboardText(HWND Win,std::wstring &Text);

COLORREF W32_Blend(COLORREF Base,COLORREF Over,int Alpha);
void W32_FillRect(HDC DC,int x1,int y1,int x2,int y2,COLORREF Color);
int W32_GetWheelLines(void);

#endif   /* end of "#ifndef __W32_COMMON_H_" */
