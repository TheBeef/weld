/*******************************************************************************
 * FILENAME:
 *    QT_NewVersionCheckDialog.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Qt check for a new version dialog class.  The layout
 *    comes from Forms/NewVersionCheckDialog.ui.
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
#ifndef __QT_NEWVERSIONCHECKDIALOG_H_
#define __QT_NEWVERSIONCHECKDIALOG_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/UINewVersionCheckDialog.h"
#include <QDialog>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
namespace Ui
{
    class NewVersionCheckDialog;
}

/***  CLASS DEFINITIONS                ***/
class QTNewVersionCheckDialog : public QDialog
{
    Q_OBJECT

    public:
        Ui::NewVersionCheckDialog *ui;

        QTNewVersionCheckDialog(QWidget *Parent);
        ~QTNewVersionCheckDialog();

    private slots:
        void OnGotoDownloadPage(void);
};

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/

#endif   /* end of "#ifndef __QT_NEWVERSIONCHECKDIALOG_H_" */
