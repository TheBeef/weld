/*******************************************************************************
 * FILENAME:
 *    W32_VCView.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the version control view (see UIVCView.h).  It has a tree
 *    with the console under it.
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
#ifndef __W32_VCVIEW_H_
#define __W32_VCVIEW_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/UIVCView.h"
#include "UI/Win32/W32_MainWindow.h"
#include "UI/Win32/W32_MessageBar.h"
#include "UI/Win32/W32_TreeList.h"

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/

/***  CLASS DEFINITIONS                ***/
struct UIVCView : public W32TreeListOwner
{
    public:
        HWND Win;
        uintptr_t ID;
        struct UIMainWindow *MainWin;
        W32MessageBar MsgBar;
        W32TreeList Tree;
        HWND LocationLabel;
        HWND Location;
        HWND Browse;
        HWND VCLabel;
        HWND VCCombo;
        HWND Console;
        HWND ToolTips;

        UIVCView(struct UIMainWindow *NewWin,uintptr_t NewID);
        ~UIVCView();
        bool Create(void);
        void ShowConsole(bool Show);
        void SetVCList(const std::vector<std::string> &Names,int Current);

        /* From the tree */
        void TreeActivated(int List,struct W32TreeRow *Row) override;
        void TreeSelectionChanged(int List) override;
        void TreeGotFocus(int List) override;
        void TreeDeletePressed(int List) override;

    private:
        bool ConsoleVisible;
        double ConsoleShare;    // How much of the height the console gets
        int DividerTop;         // Where the divider is
        int DividerBottom;
        int TreeTop;
        bool Dragging;          // The divider is being dragged
        std::string CurrentVC;  // What is picked in the combo box

        static LRESULT CALLBACK WindowProc(HWND Win,UINT Msg,WPARAM wParam,
                LPARAM lParam);
        LRESULT HandleMessage(UINT Msg,WPARAM wParam,LPARAM lParam);
        void SendEvent(struct UIVCVEvent &Event);
        void Layout(void);
        void ShowContextMenu(int List,LPARAM Pos);
        void DragDivider(int y);
        void VCPicked(void);
};

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/

#endif   /* end of "#ifndef __W32_VCVIEW_H_" */
