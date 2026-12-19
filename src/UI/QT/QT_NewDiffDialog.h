/*******************************************************************************
 * FILENAME:
 *    QT_NewDiffDialog.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Qt version of the new comparison dialog.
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
#ifndef __QT_NEWDIFFDIALOG_H_
#define __QT_NEWDIFFDIALOG_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/UINewDiffDialog.h"
#include <QAbstractButton>
#include <QCheckBox>
#include <QDialog>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
namespace Ui
{
    class NewDiffDialog;
}

/***  CLASS DEFINITIONS                ***/
class QTNewDiffDialog : public QDialog
{
    Q_OBJECT

    public:
        Ui::NewDiffDialog *ui;

        QTNewDiffDialog(QWidget *Parent);
        ~QTNewDiffDialog();

    public slots:
        void accept() override;

    private:
        bool DoingEvent;        // We are in NDD_Event() right now

        bool SendEvent(e_NDDEventType EventType,
                const union NDDEventData *Info);
        void ConnectButton(QAbstractButton *Bttn,e_UINDD_ButtonType BttnID);
        void ConnectCheckbox(QCheckBox *Checkbox,
                e_UINDD_CheckboxType BoxID);
};

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/

#endif   /* end of "#ifndef __QT_NEWDIFFDIALOG_H_" */
