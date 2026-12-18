/*******************************************************************************
 * FILENAME:
 *    QT_MessageBar.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Qt message bar widget.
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
#include "UI/QT/QT_MessageBar.h"
#include "UI/QT/QT_Icons.h"
#include <QApplication>

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    QTMessageBar::QTMessageBar
 *
 * SYNOPSIS:
 *    QTMessageBar::QTMessageBar(QWidget *Parent);
 *
 * PARAMETERS:
 *    Parent [I] -- The parent widget
 *
 * FUNCTION:
 *    Makes an (empty, hidden) message bar.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    QTMessageBar::ShowMessage()
 ******************************************************************************/
QTMessageBar::QTMessageBar(QWidget *Parent) : QFrame(Parent)
{
    setFrameShape(QFrame::StyledPanel);
    setAutoFillBackground(true);

    /* Never take more height than the message needs (the view below it
       gets the rest) */
    setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Maximum);
    Layout=new QHBoxLayout(this);
    Layout->setContentsMargins(6,4,6,4);
    Icon=new QLabel(this);
    Text=new QLabel(this);
    Text->setWordWrap(true);
    Text->setTextFormat(Qt::RichText);
    Text->setTextInteractionFlags(Qt::TextSelectableByMouse);
    Layout->addWidget(Icon);
    Layout->addWidget(Text,1);
    hide();
}

/*******************************************************************************
 * NAME:
 *    QTMessageBar::ShowMessage
 *
 * SYNOPSIS:
 *    void QTMessageBar::ShowMessage(const struct UIMessage &Msg);
 *
 * PARAMETERS:
 *    Msg [I] -- The message to show
 *
 * FUNCTION:
 *    Shows a message.  A message with the same ID replaces the old one.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    QTMessageBar::ClearMessage()
 ******************************************************************************/
void QTMessageBar::ShowMessage(const struct UIMessage &Msg)
{
    int r;

    for(r=Messages.size()-1;r>=0;r--)
        if(Messages[r].MsgID==Msg.MsgID)
            Messages.removeAt(r);
    Messages.append(Msg);
    ShowTop();
}

/*******************************************************************************
 * NAME:
 *    QTMessageBar::ClearMessage
 *
 * SYNOPSIS:
 *    void QTMessageBar::ClearMessage(int MsgID);
 *
 * PARAMETERS:
 *    MsgID [I] -- The message to remove
 *
 * FUNCTION:
 *    Removes a message.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    QTMessageBar::ShowMessage()
 ******************************************************************************/
void QTMessageBar::ClearMessage(int MsgID)
{
    int r;
    bool Found;

    Found=false;
    for(r=Messages.size()-1;r>=0;r--)
    {
        if(Messages[r].MsgID==MsgID)
        {
            Messages.removeAt(r);
            Found=true;
        }
    }
    if(Found)
        ShowTop();
}

/*******************************************************************************
 * NAME:
 *    QTMessageBar::HasMessage
 *
 * SYNOPSIS:
 *    bool QTMessageBar::HasMessage(int MsgID);
 *
 * PARAMETERS:
 *    MsgID [I] -- The message to look for
 *
 * FUNCTION:
 *    Checks if a message is waiting.
 *
 * RETURNS:
 *    true -- The message is in the bar
 *    false -- It's not
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool QTMessageBar::HasMessage(int MsgID)
{
    int r;

    for(r=0;r<Messages.size();r++)
        if(Messages[r].MsgID==MsgID)
            return true;
    return false;
}

/*******************************************************************************
 * NAME:
 *    QTMessageBar::ShowTop
 *
 * SYNOPSIS:
 *    void QTMessageBar::ShowTop(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Shows the newest message (or hides the bar if there are none).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void QTMessageBar::ShowTop(void)
{
    QPalette Pal;
    QString Html;
    e_QTIconType Pix;
    QColor Back;
    QPushButton *Btn;
    int b;
    int ID;

    for(b=0;b<Buttons.size();b++)
        delete Buttons[b];
    Buttons.clear();

    if(Messages.isEmpty())
    {
        hide();
        return;
    }

    const struct UIMessage &Msg=Messages.last();
    switch(Msg.Level)
    {
        case e_UIMsgLevel_Warning:
            Pix=e_QTIcon_Warning;
            Back=QColor(0xfc,0xf0,0xc0);
        break;
        case e_UIMsgLevel_Error:
            Pix=e_QTIcon_Error;
            Back=QColor(0xf8,0xd0,0xd0);
        break;
        case e_UIMsgLevel_Info:
        case e_UIMsgLevelMAX:
        default:
            Pix=e_QTIcon_Info;
            Back=QColor(0xd8,0xe8,0xf8);
        break;
    }
    Pal=palette();
    Pal.setColor(QPalette::Window,Back);
    Pal.setColor(QPalette::WindowText,Qt::black);
    setPalette(Pal);
    Icon->setPixmap(QTIcon(Pix).pixmap(16,16));

    Html="<b>"+QString::fromStdString(Msg.Primary).toHtmlEscaped()+"</b>";
    if(!Msg.Secondary.empty())
    {
        Html+="<br>"+QString::fromStdString(Msg.Secondary).toHtmlEscaped().
                replace("\n","<br>");
    }
    Text->setText(Html);

    ID=Msg.MsgID;
    for(b=0;b<(int)Msg.Buttons.size();b++)
    {
        Btn=new QPushButton(QString::fromStdString(Msg.Buttons[b]),this);
        Layout->addWidget(Btn);
        Buttons.append(Btn);
        connect(Btn,&QPushButton::clicked,this,[this,ID,b]()
        {
            emit ButtonClicked(ID,b);
        });
    }
    show();
}
