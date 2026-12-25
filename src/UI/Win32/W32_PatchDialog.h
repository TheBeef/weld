/*******************************************************************************
 * FILENAME:
 *    W32_PatchDialog.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the format as patch dialog (see UIPatchDialog.h).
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
#ifndef __W32_PATCHDIALOG_H_
#define __W32_PATCHDIALOG_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/UIPatchDialog.h"
#include "UI/Win32/W32_Dialog.h"

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/

/***  CLASS DEFINITIONS                ***/
class W32PatchDialog : public W32Dialog
{
    public:
        W32PatchDialog();
        bool Init(void);
        void CloseUpSideGroup(void);

    protected:
        void OnCommand(int ID,int Code,HWND Ctrl) override;

    private:
        bool DoingEvent;

        bool SendEvent(e_PTDEventType EventType,
                const union PTDEventData *Info);
};

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/

#endif   /* end of "#ifndef __W32_PATCHDIALOG_H_" */
