/*******************************************************************************
 * FILENAME:
 *    W32_NewVersionCheckDialog.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the new version check dialog (see
 *    UINewVersionCheckDialog.h).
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
#ifndef __W32_NEWVERSIONCHECKDIALOG_H_
#define __W32_NEWVERSIONCHECKDIALOG_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/UINewVersionCheckDialog.h"
#include "UI/Win32/W32_Dialog.h"

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/

/***  CLASS DEFINITIONS                ***/
class W32NewVersionCheckDialog : public W32Dialog
{
    public:
        W32NewVersionCheckDialog();
        ~W32NewVersionCheckDialog();
        bool Init(void);

    protected:
        void OnCommand(int ID,int Code,HWND Ctrl) override;

    private:
        HFONT MarkFont;
        HFONT ResultFont;
};

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/

#endif   /* end of "#ifndef __W32_NEWVERSIONCHECKDIALOG_H_" */
