/*******************************************************************************
 * FILENAME:
 *    W32_NewDiffDialog.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the new comparison dialog (see UINewDiffDialog.h).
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
#ifndef __W32_NEWDIFFDIALOG_H_
#define __W32_NEWDIFFDIALOG_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/UINewDiffDialog.h"
#include "UI/Win32/W32_Dialog.h"

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/

/***  CLASS DEFINITIONS                ***/
class W32NewDiffDialog : public W32Dialog
{
    public:
        W32NewDiffDialog();
        bool Init(void);

    protected:
        void OnCommand(int ID,int Code,HWND Ctrl) override;
        void OnNotify(NMHDR *Info) override;
        bool OnOK(void) override;

    private:
        bool DoingEvent;

        bool SendEvent(e_NDDEventType EventType,
                const union NDDEventData *Info);
};

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/

#endif   /* end of "#ifndef __W32_NEWDIFFDIALOG_H_" */
