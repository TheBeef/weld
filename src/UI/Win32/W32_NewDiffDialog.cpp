/*******************************************************************************
 * FILENAME:
 *    W32_NewDiffDialog.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Win32 version of the new comparison dialog.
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
#include "UI/Win32/W32_NewDiffDialog.h"
#include "UI/Win32/W32_Control.h"
#include "UI/Win32/W32_Icons.h"
#include "UI/Win32/W32_Resource.h"

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/

/*** VARIABLE DEFINITIONS     ***/
static W32NewDiffDialog *m_NewDiffDialog;

/* The controls (in the same order as the enums in UINewDiffDialog.h) */
static const int m_ButtonIDs[e_UINDD_ButtonMAX]=
{
    IDC_NEWDIFF_FILE_BROWSE0,
    IDC_NEWDIFF_FILE_BROWSE1,
    IDC_NEWDIFF_FILE_BROWSE2,
    IDC_NEWDIFF_FOLDER_BROWSE0,
    IDC_NEWDIFF_FOLDER_BROWSE1,
    IDC_NEWDIFF_FOLDER_BROWSE2,
    IDC_NEWDIFF_VC_BROWSE,
    IDC_NEWDIFF_PATCH_FOLDER_BROWSE,
    IDC_NEWDIFF_PATCH_FILE_BROWSE,
};
static const int m_CheckboxIDs[e_UINDD_CheckboxMAX]=
{
    IDC_NEWDIFF_FILE_3WAY,
    IDC_NEWDIFF_FOLDER_3WAY,
};
static const int m_TextInputIDs[e_UINDD_TextInputMAX]=
{
    IDC_NEWDIFF_FILE0,
    IDC_NEWDIFF_FILE1,
    IDC_NEWDIFF_FILE2,
    IDC_NEWDIFF_FOLDER0,
    IDC_NEWDIFF_FOLDER1,
    IDC_NEWDIFF_FOLDER2,
    IDC_NEWDIFF_VC_FOLDER,
    IDC_NEWDIFF_PATCH_FOLDER,
    IDC_NEWDIFF_PATCH_FILE,
};
static const int m_LabelIDs[e_UINDD_LabelMAX]=
{
    IDC_NEWDIFF_FILE_LABEL1,
    IDC_NEWDIFF_FILE_LABEL2,
    IDC_NEWDIFF_FOLDER_LABEL1,
    IDC_NEWDIFF_FOLDER_LABEL2,
};

/*******************************************************************************
 * NAME:
 *    W32NewDiffDialog::W32NewDiffDialog
 *
 * SYNOPSIS:
 *    W32NewDiffDialog::W32NewDiffDialog();
 *    bool W32NewDiffDialog::Init(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Sets up / makes the dialog.
 *
 * RETURNS:
 *    true -- The dialog was made
 *    false -- There was an error
 *
 * SEE ALSO:
 *    UIAlloc_NewDiffDialog()
 ******************************************************************************/
W32NewDiffDialog::W32NewDiffDialog()
{
    DoingEvent=false;
}

bool W32NewDiffDialog::Init(void)
{
    int r;

    if(!Create(IDD_NEWDIFF) ||
            !AddPage(IDC_NEWDIFF_TABS,IDD_NEWDIFF_FILE,L"File comparison") ||
            !AddPage(IDC_NEWDIFF_TABS,IDD_NEWDIFF_FOLDER,
            L"Folder comparison") ||
            !AddPage(IDC_NEWDIFF_TABS,IDD_NEWDIFF_VC,
            L"Version control view") ||
            !AddPage(IDC_NEWDIFF_TABS,IDD_NEWDIFF_PATCH,L"Patch"))
    {
        return false;
    }
    for(r=0;r<e_UINDD_ButtonMAX;r++)
    {
        SetCtrlIcon(m_ButtonIDs[r],(r<=e_UINDD_Button_FileBrowse2 ||
                r==e_UINDD_Button_PatchFileBrowse)?e_W32Icon_FolderPage:
                e_W32Icon_Folder);
    }
    FirstFocus=GetCtrl(IDC_NEWDIFF_FILE0);
    return true;
}

/*******************************************************************************
 * NAME:
 *    W32NewDiffDialog::SendEvent
 *
 * SYNOPSIS:
 *    bool W32NewDiffDialog::SendEvent(e_NDDEventType EventType,
 *          const union NDDEventData *Info);
 *
 * PARAMETERS:
 *    EventType [I] -- The event to send
 *    Info [I] -- The info for the event (NULL for none)
 *
 * FUNCTION:
 *    Sends an event to the program.  Events that are caused by the program
 *    changing things while it's handling an event are not sent.
 *
 * RETURNS:
 *    What the program returned (true if the event wasn't sent).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool W32NewDiffDialog::SendEvent(e_NDDEventType EventType,
        const union NDDEventData *Info)
{
    struct NDDEvent Event;
    bool RetValue;

    if(DoingEvent)
        return true;

    Event.EventType=EventType;
    if(Info!=NULL)
        Event.Info=*Info;

    DoingEvent=true;
    RetValue=NDD_Event(&Event);
    DoingEvent=false;

    return RetValue;
}

/*******************************************************************************
 * NAME:
 *    W32NewDiffDialog::OnCommand
 *
 * SYNOPSIS:
 *    void W32NewDiffDialog::OnCommand(int ID,int Code,HWND Ctrl);
 *    void W32NewDiffDialog::OnNotify(NMHDR *Info);
 *    bool W32NewDiffDialog::OnOK(void);
 *
 * PARAMETERS:
 *    ID [I] -- The control ID
 *    Code [I] -- What happened
 *    Ctrl [I] -- The control
 *    Info [I] -- What happened
 *
 * FUNCTION:
 *    Handles the buttons, check boxes, and tabs.  OnOK() asks the program if
 *    what the user has filled in is ok.
 *
 * RETURNS:
 *    true -- Close the dialog (OnOK())
 *    false -- Leave the dialog open
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void W32NewDiffDialog::OnCommand(int ID,int Code,HWND Ctrl)
{
    union NDDEventData Info;
    int r;

    if(Code!=BN_CLICKED)
        return;
    for(r=0;r<e_UINDD_ButtonMAX;r++)
    {
        if(m_ButtonIDs[r]==ID)
        {
            Info.Bttn.BttnID=(e_UINDD_ButtonType)r;
            SendEvent(e_NDDEvent_BttnTriggered,&Info);
        }
    }
    for(r=0;r<e_UINDD_CheckboxMAX;r++)
    {
        if(m_CheckboxIDs[r]==ID)
        {
            Info.Checkbox.BoxID=(e_UINDD_CheckboxType)r;
            Info.Checkbox.Checked=
                    SendMessageW(Ctrl,BM_GETCHECK,0,0)==BST_CHECKED;
            SendEvent(e_NDDEvent_CheckboxChange,&Info);
        }
    }
}

void W32NewDiffDialog::OnNotify(NMHDR *Info)
{
    if(Info->idFrom==IDC_NEWDIFF_TABS && Info->code==(UINT)TCN_SELCHANGE)
    {
        ShowPage(IDC_NEWDIFF_TABS,(int)SendMessageW(Info->hwndFrom,
                TCM_GETCURSEL,0,0));
    }
}

bool W32NewDiffDialog::OnOK(void)
{
    return SendEvent(e_NDDEvent_OkPressed,NULL);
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
    (void)Win;      // The dialogs find what to open over
    m_NewDiffDialog=new W32NewDiffDialog;
    if(!m_NewDiffDialog->Init())
    {
        delete m_NewDiffDialog;
        m_NewDiffDialog=NULL;
        return false;
    }
    return true;
}

void UIFree_NewDiffDialog(void)
{
    delete m_NewDiffDialog;
    m_NewDiffDialog=NULL;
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
    return m_NewDiffDialog->Run();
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
    return W32Control<t_UITabCtrl>(m_NewDiffDialog->GetCtrl(
            IDC_NEWDIFF_TABS));
}

t_UIButtonCtrl *UINDD_GetButton(e_UINDD_ButtonType UIObj)
{
    if(UIObj<0 || UIObj>=e_UINDD_ButtonMAX)
        return NULL;
    return W32Control<t_UIButtonCtrl>(
            m_NewDiffDialog->GetCtrl(m_ButtonIDs[UIObj]));
}

t_UICheckboxCtrl *UINDD_GetCheckbox(e_UINDD_CheckboxType UIObj)
{
    if(UIObj<0 || UIObj>=e_UINDD_CheckboxMAX)
        return NULL;
    return W32Control<t_UICheckboxCtrl>(
            m_NewDiffDialog->GetCtrl(m_CheckboxIDs[UIObj]));
}

t_UITextInputCtrl *UINDD_GetTextInput(e_UINDD_TextInputType UIObj)
{
    if(UIObj<0 || UIObj>=e_UINDD_TextInputMAX)
        return NULL;
    return W32Control<t_UITextInputCtrl>(
            m_NewDiffDialog->GetCtrl(m_TextInputIDs[UIObj]));
}

t_UILabelCtrl *UINDD_GetLabel(e_UINDD_LabelType UIObj)
{
    if(UIObj<0 || UIObj>=e_UINDD_LabelMAX)
        return NULL;
    return W32Control<t_UILabelCtrl>(
            m_NewDiffDialog->GetCtrl(m_LabelIDs[UIObj]));
}
