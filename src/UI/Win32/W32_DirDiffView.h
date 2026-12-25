/*******************************************************************************
 * FILENAME:
 *    W32_DirDiffView.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the view for comparing folders (see UIDirDiffView.h).  It
 *    has up to 3 trees side by side.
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
#ifndef __W32_DIRDIFFVIEW_H_
#define __W32_DIRDIFFVIEW_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/UIDirDiffView.h"
#include "UI/Win32/W32_MainWindow.h"
#include "UI/Win32/W32_MessageBar.h"
#include "UI/Win32/W32_TreeList.h"

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/

/***  CLASS DEFINITIONS                ***/
struct UIDirDiffView : public W32TreeListOwner
{
    public:
        HWND Win;
        uintptr_t ID;
        struct UIMainWindow *MainWin;
        int NumPanes;
        W32MessageBar MsgBar;
        W32TreeList Tree;
        HWND Path[UIDDV_MAX_PANES];
        HWND Browse[UIDDV_MAX_PANES];
        HWND ToolTips;
        int LastFocus;          // The last pane with the focus

        UIDirDiffView(struct UIMainWindow *NewWin,uintptr_t NewID);
        ~UIDirDiffView();
        bool Create(void);
        void SetNumPanes(int Panes);
        int FocusedPane(void);

        /* From the tree */
        void TreeActivated(int List,struct W32TreeRow *Row) override;
        void TreeSelectionChanged(int List) override;
        void TreeGotFocus(int List) override;
        void TreeDeletePressed(int List) override;

    private:
        static LRESULT CALLBACK WindowProc(HWND Win,UINT Msg,WPARAM wParam,
                LPARAM lParam);
        LRESULT HandleMessage(UINT Msg,WPARAM wParam,LPARAM lParam);
        void SendEvent(struct UIDDVEvent &Event);
        void Layout(void);
        void ShowContextMenu(int List,LPARAM Pos);
};

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/

#endif   /* end of "#ifndef __W32_DIRDIFFVIEW_H_" */
