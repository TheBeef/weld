/*******************************************************************************
 * FILENAME:
 *    W32_Dialog.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the class that all the dialogs are built on.  The dialogs
 *    are made from the templates in W32_Weld.rc.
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
#ifndef __W32_DIALOG_H_
#define __W32_DIALOG_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/Win32/W32_Common.h"
#include <vector>

/***  DEFINES                          ***/
/* What a control does when the dialog is resized (for AddAnchor()) */
#define W32DLG_MOVE_X           0x01
#define W32DLG_MOVE_Y           0x02
#define W32DLG_GROW_X           0x04
#define W32DLG_GROW_Y           0x08

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
struct W32DialogAnchor
{
    HWND Ctrl;
    unsigned int Flags;         // W32DLG_xxx
    RECT Start;                 // Where it was before the dialog was resized
};

/***  CLASS DEFINITIONS                ***/
class W32Dialog
{
    public:
        HWND Dlg;

        W32Dialog();
        virtual ~W32Dialog();
        bool Create(int TemplateID);
        bool Run(void);
        void End(bool Accept);
        HWND GetCtrl(int ID);
        static HWND GetTopDialog(void);
        static bool HandleKey(const MSG *Msg);

    protected:
        std::vector<HWND> Pages;    // The dialogs in each tab (if it has tabs)
        HWND FirstFocus;            // What starts with the focus (or NULL)

        virtual void OnCommand(int ID,int Code,HWND Ctrl);
        virtual void OnNotify(NMHDR *Info);
        virtual void OnResized(void);
        virtual bool OnOK(void);
        bool AddPage(int TabCtrlID,int TemplateID,const wchar_t *Title);
        void ShowPage(int TabCtrlID,int Page);
        void AddAnchor(int ID,unsigned int Flags);
        void MoveCtrlY(int ID,int Amount);
        void SetCtrlIcon(int ID,int Icon);

    private:
        std::vector<struct W32DialogAnchor> Anchors;
        SIZE StartClient;
        SIZE MinSize;
        bool Done;
        bool Accepted;
        HWND TabCtrl;               // The tab control (or NULL)

        static INT_PTR CALLBACK DialogProc(HWND Win,UINT Msg,WPARAM wParam,
                LPARAM lParam);
        INT_PTR HandleMessage(HWND Win,UINT Msg,WPARAM wParam,LPARAM lParam);
        void Center(HWND Owner);
        void MoveAnchors(void);
        void NextPage(int Step);
};

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/

#endif   /* end of "#ifndef __W32_DIALOG_H_" */
