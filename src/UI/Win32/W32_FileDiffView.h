/*******************************************************************************
 * FILENAME:
 *    W32_FileDiffView.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the view for comparing files (see UIFileDiffView.h).  It
 *    has up to 3 text panes with a link map between each of them.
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
#ifndef __W32_FILEDIFFVIEW_H_
#define __W32_FILEDIFFVIEW_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/UIFileDiffView.h"
#include "UI/Win32/W32_FDChunkMap.h"
#include "UI/Win32/W32_FDLinkMap.h"
#include "UI/Win32/W32_FDTextEdit.h"
#include "UI/Win32/W32_MainWindow.h"
#include "UI/Win32/W32_MessageBar.h"
#include <string>
#include <vector>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
/* The controls on the find bar */
typedef enum
{
    e_W32FindCtrl_FindLabel=0,
    e_W32FindCtrl_FindText,
    e_W32FindCtrl_Previous,
    e_W32FindCtrl_Next,
    e_W32FindCtrl_MatchCase,
    e_W32FindCtrl_WholeWord,
    e_W32FindCtrl_RegEx,
    e_W32FindCtrl_WrapAround,
    e_W32FindCtrl_Close,
    e_W32FindCtrl_ReplaceLabel,
    e_W32FindCtrl_ReplaceText,
    e_W32FindCtrl_Replace,
    e_W32FindCtrl_ReplaceAll,
    e_W32FindCtrl_Status,
    e_W32FindCtrlMAX
} e_W32FindCtrlType;

/***  CLASS DEFINITIONS                ***/
struct UIFileDiffView : public W32FDTextEditOwner,public W32FDLinkMapOwner
{
    public:
        HWND Win;
        uintptr_t ID;
        struct UIMainWindow *MainWin;
        int NumPanes;
        struct UIFDVSettings Settings;
        int Zoom;
        bool InScroll;          // Don't tell the program about scrolling

        W32MessageBar MsgBar;
        W32FDTextEdit Text[UIFDV_MAX_PANES];
        W32FDChunkMap Map[UIFDV_MAX_PANES];
        W32FDLinkMap Link[UIFDV_MAX_PANES-1];
        HWND Path[UIFDV_MAX_PANES];
        HWND OpenBtn[UIFDV_MAX_PANES];
        HWND SaveBtn[UIFDV_MAX_PANES];
        HWND Status[UIFDV_MAX_PANES];
        HWND Find[e_W32FindCtrlMAX];
        HWND ToolTips;
        std::string Label[UIFDV_MAX_PANES];
        std::string Info[UIFDV_MAX_PANES];
        bool FindVisible;
        bool ReplaceVisible;

        UIFileDiffView(struct UIMainWindow *NewWin,uintptr_t NewID);
        ~UIFileDiffView();
        bool Create(void);
        void SendEvent(struct UIFDVEvent &Event);
        void SetNumPanes(int Panes);
        void EqualPaneWidths(void);
        void ApplySettings(void);
        void UpdateStatus(int Pane);
        void ShowFindBar(bool Replace,const std::string &Initial);
        void HideFindBar(void);
        void SetPathText(int Pane);
        int FocusedPane(void);
        e_UIFDVFindResultType FindText(int Pane,
                const struct UIFDVFindOptions &Opts,bool Backwards,
                bool Restart);

        /* From the editors */
        void EditLinesChanged(int Pane,int StartLine,int Added,
                int Removed) override;
        void EditModifiedChanged(int Pane,bool Modified) override;
        void EditCursorMoved(int Pane) override;
        void EditGotFocus(int Pane) override;
        void EditScrolled(int Pane) override;
        void EditScrolledSideways(int Pane,int x) override;
        void EditFileDropped(int Pane,const std::string &File) override;

        /* From the link maps */
        void LinkClicked(const struct UIFDVEventChunkClick &Click) override;
        void LinkAction(const struct UIFDVEventChunk &Chunk) override;
        void LinkWheel(int Direction) override;
        void LinkDoubleClicked(void) override;
        void LinkDragged(int LeftPane,int x) override;

    private:
        double PaneShare[UIFDV_MAX_PANES];  // How much of the width each gets
        int LastFocus;                      // The last pane with the focus

        static LRESULT CALLBACK WindowProc(HWND Win,UINT Msg,WPARAM wParam,
                LPARAM lParam);
        LRESULT HandleMessage(UINT Msg,WPARAM wParam,LPARAM lParam);
        bool CreatePane(int Pane);
        bool CreateFindBar(void);
        void Layout(void);
        void LayoutPane(int Pane,int x,int y,int Width,int Height);
        int LayoutFindBar(int Width,int Bottom);
        int PanesWidth(void);
        void ShowControls(void);
        void OnCommand(int CtrlID,int Code);
        bool OnKey(int Key);
        void PathLostFocus(int Pane);
        void SendPaneEvent(e_UIFDVEventType Type,int Pane);
        void SendPathEvent(e_UIFDVEventType Type,int Pane,
                const std::string &File);
        void SendFindBarEvent(e_UIFDVFindBarType What);
        void UpdateNow(void);
};

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/

#endif   /* end of "#ifndef __W32_FILEDIFFVIEW_H_" */
