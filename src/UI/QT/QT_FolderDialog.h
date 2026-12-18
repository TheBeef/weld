/*******************************************************************************
 * FILENAME:
 *    QT_FolderDialog.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the "Select Folder" dialog used by the Qt GUI.  All the
 *    Qt code asks for folders through QTGetFolder() instead of calling
 *    QFileDialog::getExistingDirectory() directly.
 *
 *    There are 2 versions (the .pro picks one):
 *        QT_FolderDialog.cpp -- Uses QFileDialog (Linux, macOS)
 *        Win/QT_Win_FolderDialog.cpp -- Uses the Windows dialog directly.
 *            Qt's Windows folder dialog limits it self to file system
 *            items, which hides the "Linux" (WSL) and similar entries in
 *            the side bar.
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
#ifndef __QT_FOLDERDIALOG_H_
#define __QT_FOLDERDIALOG_H_

/***  HEADER FILES TO INCLUDE          ***/
#include <QString>
#include <QWidget>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
QString QTGetFolder(QWidget *Parent,const QString &Title,
        const QString &StartDir);

#endif   /* end of "#ifndef __QT_FOLDERDIALOG_H_" */
