/*******************************************************************************
 * FILENAME:
 *    W32_PatchDialog.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Win32 version of the format as patch dialog.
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
#include "UI/Win32/W32_PatchDialog.h"
#include "UI/Win32/W32_Control.h"
#include "UI/Win32/W32_Resource.h"

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/

/*** VARIABLE DEFINITIONS     ***/
static W32PatchDialog *m_PatchDialog;

/*******************************************************************************
 * NAME:
 *    W32PatchDialog::W32PatchDialog
 *
 * SYNOPSIS:
 *    W32PatchDialog::W32PatchDialog();
 *    bool W32PatchDialog::Init(void);
 *    void W32PatchDialog::CloseUpSideGroup(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Sets up / makes the dialog.  CloseUpSideGroup() moves the other controls
 *    up if the group at the top is hidden, so there isn't a gap.
 *
 * RETURNS:
 *    true -- The dialog was made
 *    false -- There was an error
 *
 * SEE ALSO:
 *    UIAlloc_PatchDialog()
 ******************************************************************************/
W32PatchDialog::W32PatchDialog()
{
    DoingEvent=false;
}

bool W32PatchDialog::Init(void)
{
    if(!Create(IDD_PATCH))
        return false;
    SendMessageW(GetCtrl(IDC_PATCH_TEXT),WM_SETFONT,
            (WPARAM)W32_GetFixedFont(),FALSE);
    SendMessageW(GetCtrl(IDC_PATCH_LEFT),BM_SETCHECK,BST_CHECKED,0);
    AddAnchor(IDC_PATCH_SIDE,W32DLG_GROW_X);
    AddAnchor(IDC_PATCH_REVERSE,0);
    AddAnchor(IDC_PATCH_TEXT,W32DLG_GROW_X|W32DLG_GROW_Y);
    AddAnchor(IDC_PATCH_COPY,W32DLG_MOVE_Y);
    AddAnchor(IDC_PATCH_SAVE,W32DLG_MOVE_Y);
    AddAnchor(IDCANCEL,W32DLG_MOVE_X|W32DLG_MOVE_Y);
    return true;
}

void W32PatchDialog::CloseUpSideGroup(void)
{
    RECT Group;
    RECT Next;

    /* IsWindowVisible() would say no because the dialog isn't open yet */
    if(GetWindowLongPtrW(GetCtrl(IDC_PATCH_SIDE),GWL_STYLE)&WS_VISIBLE)
        return;
    GetWindowRect(GetCtrl(IDC_PATCH_SIDE),&Group);
    GetWindowRect(GetCtrl(IDC_PATCH_REVERSE),&Next);
    MoveCtrlY(IDC_PATCH_REVERSE,Group.top-Next.top);
    MoveCtrlY(IDC_PATCH_TEXT,Group.top-Next.top);
}

/*******************************************************************************
 * NAME:
 *    W32PatchDialog::SendEvent
 *
 * SYNOPSIS:
 *    bool W32PatchDialog::SendEvent(e_PTDEventType EventType,
 *          const union PTDEventData *Info);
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
bool W32PatchDialog::SendEvent(e_PTDEventType EventType,
        const union PTDEventData *Info)
{
    struct PTDEvent Event;
    bool RetValue;

    if(DoingEvent)
        return true;

    Event.EventType=EventType;
    if(Info!=NULL)
        Event.Info=*Info;

    DoingEvent=true;
    RetValue=PTD_Event(&Event);
    DoingEvent=false;

    return RetValue;
}

/*******************************************************************************
 * NAME:
 *    W32PatchDialog::OnCommand
 *
 * SYNOPSIS:
 *    void W32PatchDialog::OnCommand(int ID,int Code,HWND Ctrl);
 *
 * PARAMETERS:
 *    ID [I] -- The control ID
 *    Code [I] -- What happened
 *    Ctrl [I] -- The control
 *
 * FUNCTION:
 *    Handles the buttons and check boxes.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void W32PatchDialog::OnCommand(int ID,int Code,HWND Ctrl)
{
    union PTDEventData Info;

    if(Code!=BN_CLICKED)
        return;
    switch(ID)
    {
        case IDC_PATCH_COPY:
            Info.Bttn.BttnID=e_UIPTD_Button_Copy;
            SendEvent(e_PTDEvent_BttnTriggered,&Info);
        break;
        case IDC_PATCH_SAVE:
            Info.Bttn.BttnID=e_UIPTD_Button_Save;
            SendEvent(e_PTDEvent_BttnTriggered,&Info);
        break;
        case IDC_PATCH_REVERSE:
            Info.Checkbox.BoxID=e_UIPTD_Checkbox_Reverse;
            Info.Checkbox.Checked=
                    SendMessageW(Ctrl,BM_GETCHECK,0,0)==BST_CHECKED;
            SendEvent(e_PTDEvent_CheckboxChange,&Info);
        break;
        case IDC_PATCH_LEFT:
            Info.RadioBttn.BttnID=e_UIPTD_RadioBttn_LeftSide;
            SendEvent(e_PTDEvent_RadioBttnSelected,&Info);
        break;
        case IDC_PATCH_RIGHT:
            Info.RadioBttn.BttnID=e_UIPTD_RadioBttn_RightSide;
            SendEvent(e_PTDEvent_RadioBttnSelected,&Info);
        break;
        default:
        break;
    }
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
    (void)Win;      // The dialogs find what to open over
    m_PatchDialog=new W32PatchDialog;
    if(!m_PatchDialog->Init())
    {
        delete m_PatchDialog;
        m_PatchDialog=NULL;
        return false;
    }
    return true;
}

void UIFree_PatchDialog(void)
{
    delete m_PatchDialog;
    m_PatchDialog=NULL;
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
    m_PatchDialog->CloseUpSideGroup();
    m_PatchDialog->Run();
}

void UIClose_PatchDialog(void)
{
    m_PatchDialog->End(true);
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
    if(UIObj!=e_UIPTD_Checkbox_Reverse)
        return NULL;
    return W32Control<t_UICheckboxCtrl>(m_PatchDialog->GetCtrl(
            IDC_PATCH_REVERSE));
}

t_UIRadioBttnCtrl *UIPTD_GetRadioBttn(e_UIPTD_RadioBttnType UIObj)
{
    switch(UIObj)
    {
        case e_UIPTD_RadioBttn_LeftSide:
            return W32Control<t_UIRadioBttnCtrl>(m_PatchDialog->GetCtrl(
                    IDC_PATCH_LEFT));
        case e_UIPTD_RadioBttn_RightSide:
            return W32Control<t_UIRadioBttnCtrl>(m_PatchDialog->GetCtrl(
                    IDC_PATCH_RIGHT));
        case e_UIPTD_RadioBttnMAX:
        default:
        break;
    }
    return NULL;
}

t_UIGroupBoxCtrl *UIPTD_GetGroupBox(e_UIPTD_GroupBoxType UIObj)
{
    if(UIObj!=e_UIPTD_GroupBox_Side)
        return NULL;
    return W32Control<t_UIGroupBoxCtrl>(m_PatchDialog->GetCtrl(
            IDC_PATCH_SIDE));
}

t_UIMultiLineTextInputCtrl *UIPTD_GetMultiLineText(
        e_UIPTD_MultiLineTextType UIObj)
{
    if(UIObj!=e_UIPTD_MultiLineText_Patch)
        return NULL;
    return W32Control<t_UIMultiLineTextInputCtrl>(m_PatchDialog->GetCtrl(
            IDC_PATCH_TEXT));
}
