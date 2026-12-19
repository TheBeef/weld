/*******************************************************************************
 * FILENAME:
 *    QT_PatchDialog.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Qt version of the "Format as Patch" dialog.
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
#ifndef __QT_PATCHDIALOG_H_
#define __QT_PATCHDIALOG_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/UIPatchDialog.h"
#include <QDialog>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
namespace Ui
{
    class PatchDialog;
}

/***  CLASS DEFINITIONS                ***/
class QTPatchDialog : public QDialog
{
    Q_OBJECT

    public:
        Ui::PatchDialog *ui;

        QTPatchDialog(QWidget *Parent);
        ~QTPatchDialog();

    private:
        bool DoingEvent;        // We are in PTD_Event() right now

        bool SendEvent(e_PTDEventType EventType,
                const union PTDEventData *Info);
};

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/

#endif   /* end of "#ifndef __QT_PATCHDIALOG_H_" */
