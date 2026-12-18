/*******************************************************************************
 * FILENAME:
 *    QT_FolderDialog.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the "Select Folder" dialog for systems where Qt's own
 *    QFileDialog::getExistingDirectory() works fine (everything but
 *    Windows).  See Win/QT_Win_FolderDialog.cpp for Windows.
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
#include "UI/QT/QT_FolderDialog.h"
#include <QFileDialog>

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    QTGetFolder
 *
 * SYNOPSIS:
 *    QString QTGetFolder(QWidget *Parent,const QString &Title,
 *            const QString &StartDir);
 *
 * PARAMETERS:
 *    Parent [I] -- The window to put the dialog over
 *    Title [I] -- The title for the dialog
 *    StartDir [I] -- The folder to start in ("" for the default)
 *
 * FUNCTION:
 *    Asks the user to pick a folder.
 *
 * RETURNS:
 *    The folder (with '/' separators) or "" if the user cancelled.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
QString QTGetFolder(QWidget *Parent,const QString &Title,
        const QString &StartDir)
{
    return QFileDialog::getExistingDirectory(Parent,Title,StartDir);
}
