/*******************************************************************************
 * FILENAME:
 *    W32_MainWindow.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the main window (see UIMainWindow.h).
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
#ifndef __W32_MAINWINDOW_H_
#define __W32_MAINWINDOW_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/UIMainWindow.h"
#include "UI/Win32/W32_Commands.h"
#include "UI/Win32/W32_Common.h"
#include "UI/Win32/W32_TabBar.h"
#include <shellapi.h>
#include <string>
#include <vector>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/

/***  CLASS DEFINITIONS                ***/
struct UIMainWindow
{
    public:
        HWND Win;
        uintptr_t ID;
        HWND Toolbar;
        HWND StatusBar;
        HWND Progress;
        W32TabBar TabBar;
        bool Enabled[e_CmdMAX];
        bool Checked[e_CmdMAX];
        bool Shown[e_CmdMAX];
        std::vector<struct UIDynMenuItem> DynItems[e_DynMenuMAX];
        std::wstring StatusText;
        bool ShowToolbar;
        bool ShowStatusBar;
        bool Maximized;         // Start maximized
        bool Fullscreen;
        bool Busy;

        UIMainWindow(uintptr_t NewID);
        ~UIMainWindow();
        bool Create(void);
        void Show(void);
        void SendCmd(e_CmdType Cmd);
        bool IsUsable(e_CmdType Cmd);
        void CmdStatesChanged(void);
        void AppendCmd(HMENU Menu,e_CmdType Cmd);
        void RunContextMenu(HWND From,LPARAM Pos,HMENU Menu);
        void RunContextMenu(HWND From,LPARAM Pos,const e_CmdType *Cmds,
                int Count);
        void SetFullscreen(bool NewFullscreen);
        void SetBusy(bool NewBusy);
        void SetStatusText(const std::wstring &Text);
        HWND GetContent(void);
        void Layout(void);
        void SendTabEvent(e_UIMWEventType Type,HWND Content);
        void RememberFocus(void);
        void RestoreFocus(void);
        void FocusContent(void);

    private:
        HMENU MenuBar;
        HMENU Menus[e_W32MenuMAX];
        HWND LastFocus;             // What had the focus when we lost it
        bool ToolbarUpdatePending;
        WINDOWPLACEMENT OldPlacement;   // Before going full screen

        static LRESULT CALLBACK WindowProc(HWND Win,UINT Msg,WPARAM wParam,
                LPARAM lParam);
        LRESULT HandleMessage(UINT Msg,WPARAM wParam,LPARAM lParam);
        void MakeMenus(void);
        void FillMenu(int Menu);
        bool MakeToolbar(void);
        void UpdateToolbar(void);
        void OnCommand(int CtrlID);
        LRESULT OnNotify(NMHDR *Info);
        void OnMenuSelect(int CtrlID,UINT Flags);
        void OnDropFiles(HDROP Drop);
        bool AskClose(void);
};

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
HWND W32MW_GetWindow(void);
bool W32MW_HandleKey(const MSG *Msg);
std::vector<std::string> W32MW_GetDroppedFiles(HDROP Drop);

#endif   /* end of "#ifndef __W32_MAINWINDOW_H_" */
