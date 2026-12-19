/*******************************************************************************
 * FILENAME:
 *    QT_PrefsDialog.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Qt version of the preferences dialog.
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
#ifndef __QT_PREFSDIALOG_H_
#define __QT_PREFSDIALOG_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/UIPrefsDialog.h"
#include <QAbstractButton>
#include <QCheckBox>
#include <QDialog>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
namespace Ui
{
    class PrefsDialog;
}

/***  CLASS DEFINITIONS                ***/
class QTPrefsDialog : public QDialog
{
    Q_OBJECT

    public:
        Ui::PrefsDialog *ui;

        QTPrefsDialog(QWidget *Parent);
        ~QTPrefsDialog();

    private:
        bool DoingEvent;        // We are in PRD_Event() right now

        bool SendEvent(e_PRDEventType EventType,
                const union PRDEventData *Info);
        void ConnectButton(QAbstractButton *Bttn,e_UIPRD_ButtonType BttnID);
        void ConnectCheckbox(QCheckBox *Checkbox,
                e_UIPRD_CheckboxType BoxID);
};

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/

#endif   /* end of "#ifndef __QT_PREFSDIALOG_H_" */
