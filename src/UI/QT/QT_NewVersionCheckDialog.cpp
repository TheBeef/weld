/*******************************************************************************
 * FILENAME:
 *    QT_NewVersionCheckDialog.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Qt version of the check for a new version dialog.  It
 *    only sends events to the program (NVC_Event()) and gives the program
 *    access to the widgets.  What the widgets do is in
 *    App/Dialogs/Dialog_NewVersionCheck.cpp.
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
#include "UI/QT/QT_NewVersionCheckDialog.h"
#include "UI/QT/QT_Control.h"
#include "UI/QT/QT_MainWindow.h"
#include "ui_NewVersionCheckDialog.h"
#include <QApplication>
#include <QPushButton>

/*** DEFINES                  ***/
#define CHAR_STEP_DOING         0x27A1      // Arrow
#define CHAR_STEP_DONE          0x2714      // Check mark

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/
static void KeepSizeWhenHidden(QWidget *Widget);

/*** VARIABLE DEFINITIONS     ***/
static QTNewVersionCheckDialog *m_NewVersionCheckDialog;

/*******************************************************************************
 * NAME:
 *    QTNewVersionCheckDialog::QTNewVersionCheckDialog
 *
 * SYNOPSIS:
 *    QTNewVersionCheckDialog::QTNewVersionCheckDialog(QWidget *Parent);
 *    QTNewVersionCheckDialog::~QTNewVersionCheckDialog();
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
 *    UIAlloc_NewVersionCheckDialog()
 ******************************************************************************/
QTNewVersionCheckDialog::QTNewVersionCheckDialog(QWidget *Parent) :
        QDialog(Parent),ui(new Ui::NewVersionCheckDialog)
{
    ui->setupUi(this);

    /* Stop the dialog from jumping around when the result is shown */
    KeepSizeWhenHidden(ui->Result);
    KeepSizeWhenHidden(ui->GotoDownloadPage);

    connect(ui->GotoDownloadPage,&QPushButton::clicked,this,
            &QTNewVersionCheckDialog::OnGotoDownloadPage);
}

QTNewVersionCheckDialog::~QTNewVersionCheckDialog()
{
    delete ui;
}

/*******************************************************************************
 * NAME:
 *    QTNewVersionCheckDialog::OnGotoDownloadPage
 *
 * SYNOPSIS:
 *    void QTNewVersionCheckDialog::OnGotoDownloadPage(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Tells the program the user pressed the open download page button.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    NVC_Event()
 ******************************************************************************/
void QTNewVersionCheckDialog::OnGotoDownloadPage(void)
{
    struct NVCEvent Event;

    Event.EventType=e_NVCEvent_BttnTriggered;
    Event.Info.Bttn.BttnID=e_UINVC_Button_GotoDownloadPage;
    NVC_Event(&Event);
}

/*******************************************************************************
 * NAME:
 *    KeepSizeWhenHidden
 *
 * SYNOPSIS:
 *    static void KeepSizeWhenHidden(QWidget *Widget);
 *
 * PARAMETERS:
 *    Widget [I] -- The widget to change
 *
 * FUNCTION:
 *    Makes a widget still take up space in the layout when it is hidden.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static void KeepSizeWhenHidden(QWidget *Widget)
{
    QSizePolicy Policy;

    Policy=Widget->sizePolicy();
    Policy.setRetainSizeWhenHidden(true);
    Widget->setSizePolicy(Policy);
}

/*******************************************************************************
 * NAME:
 *    UIAlloc_NewVersionCheckDialog
 *
 * SYNOPSIS:
 *    bool UIAlloc_NewVersionCheckDialog(t_UIMainWindow *Win);
 *    void UIFree_NewVersionCheckDialog(void);
 *
 * PARAMETERS:
 *    Win [I] -- The parent window
 *
 * FUNCTION:
 *    Makes / frees the check for a new version dialog.  There can only be one
 *    at a time.  If another dialog is open (like the preferences) it is
 *    opened on top of that.
 *
 * RETURNS:
 *    true -- The dialog was made
 *    false -- There was an error
 *
 * SEE ALSO:
 *    UIShow_NewVersionCheckDialog()
 ******************************************************************************/
bool UIAlloc_NewVersionCheckDialog(t_UIMainWindow *Win)
{
    QWidget *Parent;

    Parent=QApplication::activeModalWidget();
    if(Parent==nullptr)
        Parent=QTMW_FromUI(Win);

    try
    {
        m_NewVersionCheckDialog=new QTNewVersionCheckDialog(Parent);
    }
    catch(...)
    {
        m_NewVersionCheckDialog=nullptr;
        return false;
    }
    return true;
}

void UIFree_NewVersionCheckDialog(void)
{
    delete m_NewVersionCheckDialog;
    m_NewVersionCheckDialog=nullptr;
}

/*******************************************************************************
 * NAME:
 *    UIShow_NewVersionCheckDialog
 *
 * SYNOPSIS:
 *    void UIShow_NewVersionCheckDialog(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Shows the dialog and waits for the user to close it.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    UIAlloc_NewVersionCheckDialog()
 ******************************************************************************/
void UIShow_NewVersionCheckDialog(void)
{
    m_NewVersionCheckDialog->exec();
}

/*******************************************************************************
 * NAME:
 *    UINVC_GetButton
 *
 * SYNOPSIS:
 *    t_UIButtonCtrl *UINVC_GetButton(e_UINVC_ButtonType UIObj);
 *    t_UILabelCtrl *UINVC_GetLabel(e_UINVC_LabelType UIObj);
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
t_UIButtonCtrl *UINVC_GetButton(e_UINVC_ButtonType UIObj)
{
    switch(UIObj)
    {
        case e_UINVC_Button_GotoDownloadPage:
            return QTControl<t_UIButtonCtrl>(
                    m_NewVersionCheckDialog->ui->GotoDownloadPage);
        case e_UINVC_Button_Ok:
            return QTControl<t_UIButtonCtrl>(m_NewVersionCheckDialog->ui->
                    Buttons->button(QDialogButtonBox::Ok));
        case e_UINVC_ButtonMAX:
        default:
        break;
    }
    return NULL;
}

t_UILabelCtrl *UINVC_GetLabel(e_UINVC_LabelType UIObj)
{
    switch(UIObj)
    {
        case e_UINVC_Label_Result:
            return QTControl<t_UILabelCtrl>(
                    m_NewVersionCheckDialog->ui->Result);
        case e_UINVC_LabelMAX:
        default:
        break;
    }
    return NULL;
}

/*******************************************************************************
 * NAME:
 *    UINVC_SetStepMode
 *
 * SYNOPSIS:
 *    void UINVC_SetStepMode(e_UINVC_StepType Step,e_UINVC_StepModeType Mode);
 *
 * PARAMETERS:
 *    Step [I] -- The step to change
 *    Mode [I] -- What to show beside the step
 *
 * FUNCTION:
 *    Changes the mark beside one of the steps (nothing, an arrow, or a check
 *    mark).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UINVC_SetStepMode(e_UINVC_StepType Step,e_UINVC_StepModeType Mode)
{
    QString Mark;

    switch(Mode)
    {
        case e_UINVC_StepMode_Doing:
            Mark=QChar(CHAR_STEP_DOING);
        break;
        case e_UINVC_StepMode_Done:
            Mark=QChar(CHAR_STEP_DONE);
        break;
        case e_UINVC_StepMode_Clear:
        case e_UINVC_StepModeMAX:
        default:
        break;
    }

    switch(Step)
    {
        case e_UINVC_Step_Connect:
            m_NewVersionCheckDialog->ui->ConnectMark->setText(Mark);
        break;
        case e_UINVC_Step_Reading:
            m_NewVersionCheckDialog->ui->ReadingMark->setText(Mark);
        break;
        case e_UINVC_Step_Check:
            m_NewVersionCheckDialog->ui->CheckMark->setText(Mark);
        break;
        case e_UINVC_StepMAX:
        default:
        break;
    }
}
