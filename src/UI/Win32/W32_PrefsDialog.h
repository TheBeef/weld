/*******************************************************************************
 * FILENAME:
 *    W32_PrefsDialog.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the preferences dialog (see UIPrefsDialog.h).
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
#ifndef __W32_PREFSDIALOG_H_
#define __W32_PREFSDIALOG_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/UIPrefsDialog.h"
#include "UI/Win32/W32_Dialog.h"
#include "UI/Win32/W32_FilterTable.h"

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/

/***  CLASS DEFINITIONS                ***/
class W32PrefsDialog : public W32Dialog
{
    public:
        W32FilterTable Filters[e_UIPRD_FilterTableMAX];

        W32PrefsDialog();
        bool Init(void);
        void ShowPageType(e_UIPRD_PageType Page);

    protected:
        void OnCommand(int ID,int Code,HWND Ctrl) override;
        void OnNotify(NMHDR *Info) override;

    private:
        bool DoingEvent;

        bool SendEvent(e_PRDEventType EventType,
                const union PRDEventData *Info);
        void SetRange(int ID,int Min,int Max);
        void AddItems(int ID,const wchar_t *const *Items,int Count);
};

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/

#endif   /* end of "#ifndef __W32_PREFSDIALOG_H_" */
