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
#include "App/App.h"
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
 *    void UIShowAboutDialog(t_UIMainWindow *Win);
 *
 * PARAMETERS:
 *    Win [I] -- The parent window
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
void UIShowAboutDialog(t_UIMainWindow *Win)
{
    QMessageBox::about(QTMW_FromUI(Win),"About Weld",
            "<h3>Weld " APP_VERSION "</h3>"
            "<p>A visual diff and merge tool.</p>"
            "<p>A C++ / Qt port of Meld "
            "(<a href=\"https://meld.app\">meld.app</a>).</p>"
            "<p>Copyright 2026 by Paul Hutchinson<br>"
            "Meld is Copyright &copy; 2002-2026 Stephen Kennedy, "
            "Kai Willadsen and others.</p>"
            "<p>This program is free software; you can redistribute it "
            "and/or modify it under the terms of the GNU General Public "
            "License as published by the Free Software Foundation; either "
            "version 2 of the License, or (at your option) any later "
            "version.</p>"
            "<p>Icons: Silk icon set by Mark James "
            "(<a href=\"http://www.famfamfam.com/lab/icons/silk/\">"
            "famfamfam.com/lab/icons/silk</a>), licensed under the "
            "Creative Commons Attribution 2.5 License.</p>");
}
