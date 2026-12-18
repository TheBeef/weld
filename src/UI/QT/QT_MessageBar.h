/*******************************************************************************
 * FILENAME:
 *    QT_MessageBar.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Qt message bar widget.  It shows a message (with
 *    optional buttons) above a comparison.  More than one message can be
 *    waiting; the newest is shown.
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
#ifndef __QT_MESSAGEBAR_H_
#define __QT_MESSAGEBAR_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/UIMessageBar.h"
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QList>
#include <QPushButton>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/

/***  CLASS DEFINITIONS                ***/
class QTMessageBar : public QFrame
{
    Q_OBJECT

    public:
        QTMessageBar(QWidget *Parent=nullptr);
        void ShowMessage(const struct UIMessage &Msg);
        void ClearMessage(int MsgID);
        bool HasMessage(int MsgID);

    signals:
        void ButtonClicked(int MsgID,int Button);

    private:
        QList<struct UIMessage> Messages;
        QHBoxLayout *Layout;
        QLabel *Icon;
        QLabel *Text;
        QList<QPushButton *> Buttons;

        void ShowTop(void);
};

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/

#endif   /* end of "#ifndef __QT_MESSAGEBAR_H_" */
