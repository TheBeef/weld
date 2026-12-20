/*******************************************************************************
 * FILENAME:
 *    QT_Dialogs.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Qt version of the simple dialogs (UIDialogs.h).  The
 *    dialogs that have something for the program to handle are in their own
 *    files (for example QT_PrefsDialog.cpp).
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

/*** HEADER FILES TO INCLUDE  ***/
#include "UI/UIDialogs.h"
#include "UI/QT/QT_MainWindow.h"
#include <QMessageBox>

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    UIShowAboutDialog
 *
 * SYNOPSIS:
 *    void UIShowAboutDialog(t_UIMainWindow *Win,const char *Text);
 *
 * PARAMETERS:
 *    Win [I] -- The parent window
 *    Text [I] -- The text to show (UTF-8).  This can have simple HTML in it
 *                (headings, paragraphs, links).
 *
 * FUNCTION:
 *    Shows the about box.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIShowAboutDialog(t_UIMainWindow *Win,const char *Text)
{
    QMessageBox::about(QTMW_FromUI(Win),"About Weld",
            QString::fromUtf8(Text));
}
