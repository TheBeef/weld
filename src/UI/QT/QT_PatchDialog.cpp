/*******************************************************************************
 * FILENAME:
 *    QT_PatchDialog.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Qt version of the "Format as Patch" dialog.  It only
 *    sends events to the program (PTD_Event()) and gives the program access
 *    to the widgets.  What the widgets do is in App/Dialogs/Dialog_Patch.cpp.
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
#include "UI/QT/QT_PatchDialog.h"
#include "UI/QT/QT_Control.h"
#include "UI/QT/QT_MainWindow.h"
#include "ui_PatchDialog.h"

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/

/*** VARIABLE DEFINITIONS     ***/
static QTPatchDialog *m_PatchDialog;

/*******************************************************************************
 * NAME:
 *    QTPatchDialog::QTPatchDialog
 *
 * SYNOPSIS:
 *    QTPatchDialog::QTPatchDialog(QWidget *Parent);
 *    QTPatchDialog::~QTPatchDialog();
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
 *    UIAlloc_PatchDialog()
 ******************************************************************************/
QTPatchDialog::QTPatchDialog(QWidget *Parent) : QDialog(Parent),
        ui(new Ui::PatchDialog)
{
    DoingEvent=false;
    ui->setupUi(this);
    ui->PatchText->setFont(QFont("Monospace"));

    connect(ui->CopyBtn,&QPushButton::clicked,this,[this]()
    {
        union PTDEventData Info;

        Info.Bttn.BttnID=e_UIPTD_Button_Copy;
        SendEvent(e_PTDEvent_BttnTriggered,&Info);
    });
    connect(ui->SaveBtn,&QPushButton::clicked,this,[this]()
    {
        union PTDEventData Info;

        Info.Bttn.BttnID=e_UIPTD_Button_Save;
        SendEvent(e_PTDEvent_BttnTriggered,&Info);
    });
    connect(ui->Reverse,&QCheckBox::toggled,this,[this](bool Checked)
    {
        union PTDEventData Info;

        Info.Checkbox.BoxID=e_UIPTD_Checkbox_Reverse;
        Info.Checkbox.Checked=Checked;
        SendEvent(e_PTDEvent_CheckboxChange,&Info);
    });
    connect(ui->LeftSide,&QRadioButton::toggled,this,[this](bool Checked)
    {
        union PTDEventData Info;

        if(!Checked)
            return;
        Info.RadioBttn.BttnID=e_UIPTD_RadioBttn_LeftSide;
        SendEvent(e_PTDEvent_RadioBttnSelected,&Info);
    });
    connect(ui->RightSide,&QRadioButton::toggled,this,[this](bool Checked)
    {
        union PTDEventData Info;

        if(!Checked)
            return;
        Info.RadioBttn.BttnID=e_UIPTD_RadioBttn_RightSide;
        SendEvent(e_PTDEvent_RadioBttnSelected,&Info);
    });
}

QTPatchDialog::~QTPatchDialog()
{
    delete ui;
}

/*******************************************************************************
 * NAME:
 *    QTPatchDialog::SendEvent
 *
 * SYNOPSIS:
 *    bool QTPatchDialog::SendEvent(e_PTDEventType EventType,
 *          const union PTDEventData *Info);
 *
 * PARAMETERS:
 *    EventType [I] -- The event to send (see UIPatchDialog.h)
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
 *    PTD_Event()
 ******************************************************************************/
bool QTPatchDialog::SendEvent(e_PTDEventType EventType,
        const union PTDEventData *Info)
{
    struct PTDEvent Event;
    bool RetValue;

    if(DoingEvent)
        return true;

    Event.EventType=EventType;
    if(Info!=nullptr)
        Event.Info=*Info;

    DoingEvent=true;
    RetValue=PTD_Event(&Event);
    DoingEvent=false;

    return RetValue;
}

/*******************************************************************************
 * NAME:
 *    UIAlloc_PatchDialog
 *
 * SYNOPSIS:
 *    bool UIAlloc_PatchDialog(t_UIMainWindow *Win);
 *    void UIFree_PatchDialog(void);
 *
 * PARAMETERS:
 *    Win [I] -- The parent window
 *
 * FUNCTION:
 *    Makes / frees the "Format as Patch" dialog.
 *    There can only be one at a time.
 *
 * RETURNS:
 *    true -- The dialog was made
 *    false -- There was an error
 *
 * SEE ALSO:
 *    UIShow_PatchDialog()
 ******************************************************************************/
bool UIAlloc_PatchDialog(t_UIMainWindow *Win)
{
    try
    {
        m_PatchDialog=new QTPatchDialog(QTMW_FromUI(Win));
    }
    catch(...)
    {
        m_PatchDialog=nullptr;
        return false;
    }
    return true;
}

void UIFree_PatchDialog(void)
{
    delete m_PatchDialog;
    m_PatchDialog=nullptr;
}

/*******************************************************************************
 * NAME:
 *    UIShow_PatchDialog
 *
 * SYNOPSIS:
 *    void UIShow_PatchDialog(void);
 *    void UIClose_PatchDialog(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    UIShow_PatchDialog() shows the dialog and waits for the user to close
 *    it.  UIClose_PatchDialog() closes it (from an event).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    UIAlloc_PatchDialog()
 ******************************************************************************/
void UIShow_PatchDialog(void)
{
    m_PatchDialog->exec();
}

void UIClose_PatchDialog(void)
{
    m_PatchDialog->accept();
}

/*******************************************************************************
 * NAME:
 *    UIPTD_GetCheckbox
 *
 * SYNOPSIS:
 *    t_UICheckboxCtrl *UIPTD_GetCheckbox(e_UIPTD_CheckboxType UIObj);
 *    t_UIRadioBttnCtrl *UIPTD_GetRadioBttn(e_UIPTD_RadioBttnType UIObj);
 *    t_UIGroupBoxCtrl *UIPTD_GetGroupBox(e_UIPTD_GroupBoxType UIObj);
 *    t_UIMultiLineTextInputCtrl *UIPTD_GetMultiLineText(
 *          e_UIPTD_MultiLineTextType UIObj);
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
t_UICheckboxCtrl *UIPTD_GetCheckbox(e_UIPTD_CheckboxType UIObj)
{
    switch(UIObj)
    {
        case e_UIPTD_Checkbox_Reverse:
            return QTControl<t_UICheckboxCtrl>(m_PatchDialog->ui->Reverse);
        case e_UIPTD_CheckboxMAX:
        default:
        break;
    }
    return NULL;
}

t_UIRadioBttnCtrl *UIPTD_GetRadioBttn(e_UIPTD_RadioBttnType UIObj)
{
    switch(UIObj)
    {
        case e_UIPTD_RadioBttn_LeftSide:
            return QTControl<t_UIRadioBttnCtrl>(m_PatchDialog->ui->LeftSide);
        case e_UIPTD_RadioBttn_RightSide:
            return QTControl<t_UIRadioBttnCtrl>(m_PatchDialog->ui->RightSide);
        case e_UIPTD_RadioBttnMAX:
        default:
        break;
    }
    return NULL;
}

t_UIGroupBoxCtrl *UIPTD_GetGroupBox(e_UIPTD_GroupBoxType UIObj)
{
    switch(UIObj)
    {
        case e_UIPTD_GroupBox_Side:
            return QTControl<t_UIGroupBoxCtrl>(m_PatchDialog->ui->SideGroup);
        case e_UIPTD_GroupBoxMAX:
        default:
        break;
    }
    return NULL;
}

t_UIMultiLineTextInputCtrl *UIPTD_GetMultiLineText(
        e_UIPTD_MultiLineTextType UIObj)
{
    switch(UIObj)
    {
        case e_UIPTD_MultiLineText_Patch:
            return QTControl<t_UIMultiLineTextInputCtrl>(
                    m_PatchDialog->ui->PatchText);
        case e_UIPTD_MultiLineTextMAX:
        default:
        break;
    }
    return NULL;
}
