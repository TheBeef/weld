/*******************************************************************************
 * FILENAME:
 *    W32_CommitDialog.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the version control commit dialog (see UICommitDialog.h).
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
#ifndef __W32_COMMITDIALOG_H_
#define __W32_COMMITDIALOG_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/UICommitDialog.h"
#include "UI/Win32/W32_Dialog.h"

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/

/***  CLASS DEFINITIONS                ***/
class W32CommitDialog : public W32Dialog
{
    public:
        W32CommitDialog();
        bool Init(void);
        void SetMargin(int Column);

    protected:
        void OnCommand(int ID,int Code,HWND Ctrl) override;
        void OnResized(void) override;

    private:
        int MarginWidth;        // In pixels (0 for no margin)
        bool DoingEvent;

        bool SendEvent(e_CTDEventType EventType,
                const union CTDEventData *Info);
        void ApplyMargin(void);
};

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/

#endif   /* end of "#ifndef __W32_COMMITDIALOG_H_" */
