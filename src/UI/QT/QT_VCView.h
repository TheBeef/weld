/*******************************************************************************
 * FILENAME:
 *    QT_VCView.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Qt version control view class.  The layout comes
 *    from Forms/VCView.ui.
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
#ifndef __QT_VCVIEW_H_
#define __QT_VCVIEW_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/QT/QT_MainWindow.h"
#include "UI/QT/QT_MessageBar.h"
#include "UI/UIVCView.h"
#include <QList>
#include <QWidget>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
namespace Ui
{
    class VCView;
}

/***  CLASS DEFINITIONS                ***/
class QTVCView : public QWidget
{
    Q_OBJECT

    public:
        Ui::VCView *ui;
        uintptr_t ID;
        QTMessageBar *MsgBar;
        QTMainWindow *MainWin;
        QList<struct UIVCVRow *> Rows;
        bool Updating;

        QTVCView(QTMainWindow *Win,uintptr_t NewID);
        ~QTVCView();
        void SendEvent(struct UIVCVEvent &Event);
        void ClearRows(void);
};

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/

#endif   /* end of "#ifndef __QT_VCVIEW_H_" */
