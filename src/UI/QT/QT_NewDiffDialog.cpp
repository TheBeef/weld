/*******************************************************************************
 * FILENAME:
 *    QT_NewDiffDialog.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Qt version of the new comparison dialog.  It only
 *    sends events to the program (NDD_Event()) and gives the program access
 *    to the widgets.  What the widgets do is in
 *    App/Dialogs/Dialog_NewDiff.cpp.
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
#include "UI/QT/QT_NewDiffDialog.h"
#include "UI/QT/QT_Control.h"
#include "UI/QT/QT_MainWindow.h"
#include "ui_NewDiffDialog.h"

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/

/*** VARIABLE DEFINITIONS     ***/
static QTNewDiffDialog *m_NewDiffDialog;

/*******************************************************************************
 * NAME:
 *    QTNewDiffDialog::QTNewDiffDialog
 *
 * SYNOPSIS:
 *    QTNewDiffDialog::QTNewDiffDialog(QWidget *Parent);
 *    QTNewDiffDialog::~QTNewDiffDialog();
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
 *    UIAlloc_NewDiffDialog()
 ******************************************************************************/
QTNewDiffDialog::QTNewDiffDialog(QWidget *Parent) : QDialog(Parent),
        ui(new Ui::NewDiffDialog)
{
    DoingEvent=false;
    ui->setupUi(this);

    ConnectButton(ui->FileBrowse0,e_UINDD_Button_FileBrowse0);
    ConnectButton(ui->FileBrowse1,e_UINDD_Button_FileBrowse1);
    ConnectButton(ui->FileBrowse2,e_UINDD_Button_FileBrowse2);
    ConnectButton(ui->FolderBrowse0,e_UINDD_Button_FolderBrowse0);
    ConnectButton(ui->FolderBrowse1,e_UINDD_Button_FolderBrowse1);
    ConnectButton(ui->FolderBrowse2,e_UINDD_Button_FolderBrowse2);
    ConnectButton(ui->VCBrowse,e_UINDD_Button_VCBrowse);
    ConnectButton(ui->PatchFolderBrowse,e_UINDD_Button_PatchFolderBrowse);
    ConnectButton(ui->PatchFileBrowse,e_UINDD_Button_PatchFileBrowse);
    ConnectCheckbox(ui->FileThreeWay,e_UINDD_Checkbox_FileThreeWay);
    ConnectCheckbox(ui->FolderThreeWay,e_UINDD_Checkbox_FolderThreeWay);
}

QTNewDiffDialog::~QTNewDiffDialog()
{
    delete ui;
}

/*******************************************************************************
 * NAME:
 *    QTNewDiffDialog::SendEvent
 *
 * SYNOPSIS:
 *    bool QTNewDiffDialog::SendEvent(e_NDDEventType EventType,
 *          const union NDDEventData *Info);
 *
 * PARAMETERS:
 *    EventType [I] -- The event to send (see UINewDiffDialog.h)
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
 *    NDD_Event()
 ******************************************************************************/
bool QTNewDiffDialog::SendEvent(e_NDDEventType EventType,
        const union NDDEventData *Info)
{
    struct NDDEvent Event;
    bool RetValue;

    if(DoingEvent)
        return true;

    Event.EventType=EventType;
    if(Info!=nullptr)
        Event.Info=*Info;

    DoingEvent=true;
    RetValue=NDD_Event(&Event);
    DoingEvent=false;

    return RetValue;
}

/*******************************************************************************
 * NAME:
 *    QTNewDiffDialog::ConnectButton
 *
 * SYNOPSIS:
 *    void QTNewDiffDialog::ConnectButton(QAbstractButton *Bttn,
 *          e_UINDD_ButtonType BttnID);
 *    void QTNewDiffDialog::ConnectCheckbox(QCheckBox *Checkbox,
 *          e_UINDD_CheckboxType BoxID);
 *
 * PARAMETERS:
 *    Bttn [I] -- The button
 *    BttnID [I] -- The button's ID
 *    Checkbox [I] -- The checkbox
 *    BoxID [I] -- The checkbox's ID
 *
 * FUNCTION:
 *    Sends an event to the program when a widget is used.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    QTNewDiffDialog::SendEvent()
 ******************************************************************************/
void QTNewDiffDialog::ConnectButton(QAbstractButton *Bttn,
        e_UINDD_ButtonType BttnID)
{
    connect(Bttn,&QAbstractButton::clicked,this,[this,BttnID]()
    {
        union NDDEventData Info;

        Info.Bttn.BttnID=BttnID;
        SendEvent(e_NDDEvent_BttnTriggered,&Info);
    });
}

void QTNewDiffDialog::ConnectCheckbox(QCheckBox *Checkbox,
        e_UINDD_CheckboxType BoxID)
{
    connect(Checkbox,&QCheckBox::toggled,this,[this,BoxID](bool Checked)
    {
        union NDDEventData Info;

        Info.Checkbox.BoxID=BoxID;
        Info.Checkbox.Checked=Checked;
        SendEvent(e_NDDEvent_CheckboxChange,&Info);
    });
}

/*******************************************************************************
 * NAME:
 *    QTNewDiffDialog::accept
 *
 * SYNOPSIS:
 *    void QTNewDiffDialog::accept();
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Called by Qt when OK is pressed.  Asks the program if the dialog can
 *    close.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    NDD_Event()
 ******************************************************************************/
void QTNewDiffDialog::accept()
{
    if(SendEvent(e_NDDEvent_OkPressed,nullptr))
        QDialog::accept();
}

/*******************************************************************************
 * NAME:
 *    UIAlloc_NewDiffDialog
 *
 * SYNOPSIS:
 *    bool UIAlloc_NewDiffDialog(t_UIMainWindow *Win);
 *    void UIFree_NewDiffDialog(void);
 *
 * PARAMETERS:
 *    Win [I] -- The parent window
 *
 * FUNCTION:
 *    Makes / frees the new comparison dialog.
 *    There can only be one at a time.
 *
 * RETURNS:
 *    true -- The dialog was made
 *    false -- There was an error
 *
 * SEE ALSO:
 *    UIShow_NewDiffDialog()
 ******************************************************************************/
bool UIAlloc_NewDiffDialog(t_UIMainWindow *Win)
{
    try
    {
        m_NewDiffDialog=new QTNewDiffDialog(QTMW_FromUI(Win));
    }
    catch(...)
    {
        m_NewDiffDialog=nullptr;
        return false;
    }
    return true;
}

void UIFree_NewDiffDialog(void)
{
    delete m_NewDiffDialog;
    m_NewDiffDialog=nullptr;
}

/*******************************************************************************
 * NAME:
 *    UIShow_NewDiffDialog
 *
 * SYNOPSIS:
 *    bool UIShow_NewDiffDialog(void);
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
 *    UIAlloc_NewDiffDialog()
 ******************************************************************************/
bool UIShow_NewDiffDialog(void)
{
    return m_NewDiffDialog->exec()==QDialog::Accepted;
}

/*******************************************************************************
 * NAME:
 *    UINDD_GetPageTabs
 *
 * SYNOPSIS:
 *    t_UITabCtrl *UINDD_GetPageTabs(void);
 *    t_UIButtonCtrl *UINDD_GetButton(e_UINDD_ButtonType UIObj);
 *    t_UICheckboxCtrl *UINDD_GetCheckbox(e_UINDD_CheckboxType UIObj);
 *    t_UITextInputCtrl *UINDD_GetTextInput(e_UINDD_TextInputType UIObj);
 *    t_UILabelCtrl *UINDD_GetLabel(e_UINDD_LabelType UIObj);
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
t_UITabCtrl *UINDD_GetPageTabs(void)
{
    return QTControl<t_UITabCtrl>(m_NewDiffDialog->ui->TypeTabs);
}

t_UIButtonCtrl *UINDD_GetButton(e_UINDD_ButtonType UIObj)
{
    switch(UIObj)
    {
        case e_UINDD_Button_FileBrowse0:
            return QTControl<t_UIButtonCtrl>(m_NewDiffDialog->ui->FileBrowse0);
        case e_UINDD_Button_FileBrowse1:
            return QTControl<t_UIButtonCtrl>(m_NewDiffDialog->ui->FileBrowse1);
        case e_UINDD_Button_FileBrowse2:
            return QTControl<t_UIButtonCtrl>(m_NewDiffDialog->ui->FileBrowse2);
        case e_UINDD_Button_FolderBrowse0:
            return QTControl<t_UIButtonCtrl>(
                    m_NewDiffDialog->ui->FolderBrowse0);
        case e_UINDD_Button_FolderBrowse1:
            return QTControl<t_UIButtonCtrl>(
                    m_NewDiffDialog->ui->FolderBrowse1);
        case e_UINDD_Button_FolderBrowse2:
            return QTControl<t_UIButtonCtrl>(
                    m_NewDiffDialog->ui->FolderBrowse2);
        case e_UINDD_Button_VCBrowse:
            return QTControl<t_UIButtonCtrl>(m_NewDiffDialog->ui->VCBrowse);
        case e_UINDD_Button_PatchFolderBrowse:
            return QTControl<t_UIButtonCtrl>(
                    m_NewDiffDialog->ui->PatchFolderBrowse);
        case e_UINDD_Button_PatchFileBrowse:
            return QTControl<t_UIButtonCtrl>(
                    m_NewDiffDialog->ui->PatchFileBrowse);
        case e_UINDD_ButtonMAX:
        default:
        break;
    }
    return NULL;
}

t_UICheckboxCtrl *UINDD_GetCheckbox(e_UINDD_CheckboxType UIObj)
{
    switch(UIObj)
    {
        case e_UINDD_Checkbox_FileThreeWay:
            return QTControl<t_UICheckboxCtrl>(
                    m_NewDiffDialog->ui->FileThreeWay);
        case e_UINDD_Checkbox_FolderThreeWay:
            return QTControl<t_UICheckboxCtrl>(
                    m_NewDiffDialog->ui->FolderThreeWay);
        case e_UINDD_CheckboxMAX:
        default:
        break;
    }
    return NULL;
}

t_UITextInputCtrl *UINDD_GetTextInput(e_UINDD_TextInputType UIObj)
{
    switch(UIObj)
    {
        case e_UINDD_TextInput_File0:
            return QTControl<t_UITextInputCtrl>(m_NewDiffDialog->ui->File0);
        case e_UINDD_TextInput_File1:
            return QTControl<t_UITextInputCtrl>(m_NewDiffDialog->ui->File1);
        case e_UINDD_TextInput_File2:
            return QTControl<t_UITextInputCtrl>(m_NewDiffDialog->ui->File2);
        case e_UINDD_TextInput_Folder0:
            return QTControl<t_UITextInputCtrl>(m_NewDiffDialog->ui->Folder0);
        case e_UINDD_TextInput_Folder1:
            return QTControl<t_UITextInputCtrl>(m_NewDiffDialog->ui->Folder1);
        case e_UINDD_TextInput_Folder2:
            return QTControl<t_UITextInputCtrl>(m_NewDiffDialog->ui->Folder2);
        case e_UINDD_TextInput_VCFolder:
            return QTControl<t_UITextInputCtrl>(m_NewDiffDialog->ui->VCFolder);
        case e_UINDD_TextInput_PatchFolder:
            return QTControl<t_UITextInputCtrl>(
                    m_NewDiffDialog->ui->PatchFolder);
        case e_UINDD_TextInput_PatchFile:
            return QTControl<t_UITextInputCtrl>(
                    m_NewDiffDialog->ui->PatchFile);
        case e_UINDD_TextInputMAX:
        default:
        break;
    }
    return NULL;
}

t_UILabelCtrl *UINDD_GetLabel(e_UINDD_LabelType UIObj)
{
    switch(UIObj)
    {
        case e_UINDD_Label_File1:
            return QTControl<t_UILabelCtrl>(m_NewDiffDialog->ui->FileLabel1);
        case e_UINDD_Label_File2:
            return QTControl<t_UILabelCtrl>(m_NewDiffDialog->ui->FileLabel2);
        case e_UINDD_Label_Folder1:
            return QTControl<t_UILabelCtrl>(m_NewDiffDialog->ui->FolderLabel1);
        case e_UINDD_Label_Folder2:
            return QTControl<t_UILabelCtrl>(m_NewDiffDialog->ui->FolderLabel2);
        case e_UINDD_LabelMAX:
        default:
        break;
    }
    return NULL;
}
