/*******************************************************************************
 * FILENAME:
 *    QT_CommitDialog.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Qt version of the commit dialog.  It only sends events
 *    to the program (CTD_Event()) and gives the program access to the
 *    widgets.  What the widgets do is in App/Dialogs/Dialog_Commit.cpp.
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
#include "UI/QT/QT_CommitDialog.h"
#include "UI/QT/QT_Control.h"
#include "UI/QT/QT_MainWindow.h"
#include "ui_CommitDialog.h"

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/

/*** VARIABLE DEFINITIONS     ***/
static QTCommitDialog *m_CommitDialog;

/*******************************************************************************
 * NAME:
 *    QTCommitDialog::QTCommitDialog
 *
 * SYNOPSIS:
 *    QTCommitDialog::QTCommitDialog(QWidget *Parent);
 *    QTCommitDialog::~QTCommitDialog();
 *
 * PARAMETERS:
 *    Parent [I] -- The window the dialog is for
 *
 * FUNCTION:
 *    Makes / frees the dialog.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    UIAlloc_CommitDialog()
 ******************************************************************************/
QTCommitDialog::QTCommitDialog(QWidget *Parent) : QDialog(Parent),
        ui(new Ui::CommitDialog)
{
    DoingEvent=false;
    ui->setupUi(this);
    ui->Message->setFocus();

    connect(ui->History,QOverload<int>::of(&QComboBox::activated),this,
            [this](int Index)
    {
        union CTDEventData Info;

        Info.ComboBox.BoxID=e_UICTD_ComboBox_History;
        Info.ComboBox.ItemID=ui->History->itemData(Index).value<quintptr>();
        SendEvent(e_CTDEvent_ComboBoxPicked,&Info);
    });
}

QTCommitDialog::~QTCommitDialog()
{
    delete ui;
}

/*******************************************************************************
 * NAME:
 *    QTCommitDialog::SendEvent
 *
 * SYNOPSIS:
 *    bool QTCommitDialog::SendEvent(e_CTDEventType EventType,
 *          const union CTDEventData *Info);
 *
 * PARAMETERS:
 *    EventType [I] -- The event to send (see UICommitDialog.h)
 *    Info [I] -- Extra info to send with the event (nullptr for none)
 *
 * FUNCTION:
 *    Sends an event to the program.  Changes the program makes to the widgets
 *    while it is handling an event do not send more events.
 *
 * RETURNS:
 *    true -- Accept the event
 *    false -- Cancel the event
 *
 * SEE ALSO:
 *    CTD_Event()
 ******************************************************************************/
bool QTCommitDialog::SendEvent(e_CTDEventType EventType,
        const union CTDEventData *Info)
{
    struct CTDEvent Event;
    bool RetValue;

    if(DoingEvent)
        return true;

    Event.EventType=EventType;
    if(Info!=nullptr)
        Event.Info=*Info;

    DoingEvent=true;
    RetValue=CTD_Event(&Event);
    DoingEvent=false;

    return RetValue;
}

/*******************************************************************************
 * NAME:
 *    UIAlloc_CommitDialog
 *
 * SYNOPSIS:
 *    bool UIAlloc_CommitDialog(t_UIMainWindow *Win);
 *    void UIFree_CommitDialog(void);
 *
 * PARAMETERS:
 *    Win [I] -- The parent window
 *
 * FUNCTION:
 *    Makes / frees the commit dialog.
 *    There can only be one at a time.
 *
 * RETURNS:
 *    true -- The dialog was made
 *    false -- There was an error
 *
 * SEE ALSO:
 *    UIShow_CommitDialog()
 ******************************************************************************/
bool UIAlloc_CommitDialog(t_UIMainWindow *Win)
{
    try
    {
        m_CommitDialog=new QTCommitDialog(QTMW_FromUI(Win));
    }
    catch(...)
    {
        m_CommitDialog=nullptr;
        return false;
    }
    return true;
}

void UIFree_CommitDialog(void)
{
    delete m_CommitDialog;
    m_CommitDialog=nullptr;
}

/*******************************************************************************
 * NAME:
 *    UIShow_CommitDialog
 *
 * SYNOPSIS:
 *    bool UIShow_CommitDialog(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Shows the dialog and waits for the user to close it.
 *
 * RETURNS:
 *    true -- The user pressed OK
 *    false -- The user cancelled
 *
 * SEE ALSO:
 *    UIAlloc_CommitDialog()
 ******************************************************************************/
bool UIShow_CommitDialog(void)
{
    return m_CommitDialog->exec()==QDialog::Accepted;
}

/*******************************************************************************
 * NAME:
 *    UICTD_GetComboBox
 *
 * SYNOPSIS:
 *    t_UIComboBoxCtrl *UICTD_GetComboBox(e_UICTD_ComboBoxType UIObj);
 *    t_UIMultiLineTextInputCtrl *UICTD_GetMultiLineText(
 *          e_UICTD_MultiLineTextType UIObj);
 *
 * PARAMETERS:
 *    UIObj [I] -- The widget to get
 *
 * FUNCTION:
 *    Gets the handle for a widget in the dialog.
 *
 * RETURNS:
 *    The handle or NULL if the widget is unknown.
 *
 * SEE ALSO:
 *    UI/UIControl.h
 ******************************************************************************/
t_UIComboBoxCtrl *UICTD_GetComboBox(e_UICTD_ComboBoxType UIObj)
{
    switch(UIObj)
    {
        case e_UICTD_ComboBox_History:
            return QTControl<t_UIComboBoxCtrl>(m_CommitDialog->ui->History);
        case e_UICTD_ComboBoxMAX:
        default:
        break;
    }
    return NULL;
}

t_UIMultiLineTextInputCtrl *UICTD_GetMultiLineText(
        e_UICTD_MultiLineTextType UIObj)
{
    switch(UIObj)
    {
        case e_UICTD_MultiLineText_Files:
            return QTControl<t_UIMultiLineTextInputCtrl>(
                    m_CommitDialog->ui->Files);
        case e_UICTD_MultiLineText_Message:
            return QTControl<t_UIMultiLineTextInputCtrl>(
                    m_CommitDialog->ui->Message);
        case e_UICTD_MultiLineTextMAX:
        default:
        break;
    }
    return NULL;
}

/*******************************************************************************
 * NAME:
 *    UICTD_SetMessageMargin
 *
 * SYNOPSIS:
 *    void UICTD_SetMessageMargin(int Column);
 *
 * PARAMETERS:
 *    Column [I] -- The column to wrap the message at
 *
 * FUNCTION:
 *    Makes the message input wrap at a fixed column.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UICTD_SetMessageMargin(int Column)
{
    m_CommitDialog->ui->Message->setLineWrapMode(
            QTextEdit::FixedColumnWidth);
    m_CommitDialog->ui->Message->setLineWrapColumnOrWidth(Column);
}
