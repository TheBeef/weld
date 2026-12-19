/*******************************************************************************
 * FILENAME:
 *    QT_CommitDialog.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Qt version of the commit dialog.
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
#ifndef __QT_COMMITDIALOG_H_
#define __QT_COMMITDIALOG_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/UICommitDialog.h"
#include <QDialog>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
namespace Ui
{
    class CommitDialog;
}

/***  CLASS DEFINITIONS                ***/
class QTCommitDialog : public QDialog
{
    Q_OBJECT

    public:
        Ui::CommitDialog *ui;

        QTCommitDialog(QWidget *Parent);
        ~QTCommitDialog();

    private:
        bool DoingEvent;        // We are in CTD_Event() right now

        bool SendEvent(e_CTDEventType EventType,
                const union CTDEventData *Info);
};

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/

#endif   /* end of "#ifndef __QT_COMMITDIALOG_H_" */
