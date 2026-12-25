/*******************************************************************************
 * FILENAME:
 *    W32_CommitDialog.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Win32 version of the version control commit dialog.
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
#include "UI/Win32/W32_CommitDialog.h"
#include "UI/Win32/W32_Control.h"
#include "UI/Win32/W32_Resource.h"

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/

/*** VARIABLE DEFINITIONS     ***/
static W32CommitDialog *m_CommitDialog;

/*******************************************************************************
 * NAME:
 *    W32CommitDialog::W32CommitDialog
 *
 * SYNOPSIS:
 *    W32CommitDialog::W32CommitDialog();
 *    bool W32CommitDialog::Init(void);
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
 *    UIAlloc_CommitDialog()
 ******************************************************************************/
W32CommitDialog::W32CommitDialog()
{
    MarginWidth=0;
    DoingEvent=false;
}

bool W32CommitDialog::Init(void)
{
    if(!Create(IDD_COMMIT))
        return false;
    /* Commit messages are often shown with a fixed width font, and it means
       the margin is in the right place for every line */
    SendMessageW(GetCtrl(IDC_COMMIT_MESSAGE),WM_SETFONT,
            (WPARAM)W32_GetFixedFont(),FALSE);
    AddAnchor(IDC_COMMIT_FILES_LABEL,W32DLG_GROW_X);
    AddAnchor(IDC_COMMIT_FILES,W32DLG_GROW_X);
    AddAnchor(IDC_COMMIT_MESSAGE_LABEL,W32DLG_GROW_X);
    AddAnchor(IDC_COMMIT_MESSAGE,W32DLG_GROW_X|W32DLG_GROW_Y);
    AddAnchor(IDC_COMMIT_HISTORY_LABEL,W32DLG_MOVE_Y);
    AddAnchor(IDC_COMMIT_HISTORY,W32DLG_GROW_X|W32DLG_MOVE_Y);
    AddAnchor(IDOK,W32DLG_MOVE_X|W32DLG_MOVE_Y);
    AddAnchor(IDCANCEL,W32DLG_MOVE_X|W32DLG_MOVE_Y);
    FirstFocus=GetCtrl(IDC_COMMIT_MESSAGE);
    return true;
}

/*******************************************************************************
 * NAME:
 *    W32CommitDialog::SetMargin
 *
 * SYNOPSIS:
 *    void W32CommitDialog::SetMargin(int Column);
 *    void W32CommitDialog::ApplyMargin(void);
 *    void W32CommitDialog::OnResized(void);
 *
 * PARAMETERS:
 *    Column [I] -- The column to wrap the message at
 *
 * FUNCTION:
 *    SetMargin() makes the message wrap at a column.  If there isn't room for
 *    that many columns then the dialog is made wider.
 *
 *    ApplyMargin() sets the area of the message box the text can use.  Windows
 *    puts this back to the whole box when it changes size, so OnResized() does
 *    it again.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void W32CommitDialog::SetMargin(int Column)
{
    MONITORINFO Monitor;
    HWND Message;
    RECT Rect;
    int Width;
    int Extra;

    Message=GetCtrl(IDC_COMMIT_MESSAGE);
    MarginWidth=W32_GetTextWidth(W32_GetFixedFont(),
            std::wstring(Column,L'0'))+W32_Scale(2);

    SendMessageW(Message,EM_GETRECT,0,(LPARAM)&Rect);
    Extra=MarginWidth-(Rect.right-Rect.left);
    if(Extra>0)
    {
        Monitor.cbSize=sizeof(Monitor);
        GetMonitorInfoW(MonitorFromWindow(Dlg,MONITOR_DEFAULTTONEAREST),
                &Monitor);
        GetWindowRect(Dlg,&Rect);
        Width=Rect.right-Rect.left+Extra;
        if(Width>Monitor.rcWork.right-Monitor.rcWork.left)
            Width=Monitor.rcWork.right-Monitor.rcWork.left;
        SetWindowPos(Dlg,NULL,0,0,Width,Rect.bottom-Rect.top,
                SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
    }
    ApplyMargin();
}

void W32CommitDialog::ApplyMargin(void)
{
    HWND Message;
    RECT Rect;

    if(MarginWidth==0)
        return;
    Message=GetCtrl(IDC_COMMIT_MESSAGE);
    SendMessageW(Message,EM_GETRECT,0,(LPARAM)&Rect);
    if(Rect.right-Rect.left>MarginWidth)
    {
        Rect.right=Rect.left+MarginWidth;
        SendMessageW(Message,EM_SETRECT,0,(LPARAM)&Rect);
    }
}

void W32CommitDialog::OnResized(void)
{
    ApplyMargin();
}

/*******************************************************************************
 * NAME:
 *    W32CommitDialog::SendEvent
 *
 * SYNOPSIS:
 *    bool W32CommitDialog::SendEvent(e_CTDEventType EventType,
 *          const union CTDEventData *Info);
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
bool W32CommitDialog::SendEvent(e_CTDEventType EventType,
        const union CTDEventData *Info)
{
    struct CTDEvent Event;
    bool RetValue;

    if(DoingEvent)
        return true;

    Event.EventType=EventType;
    if(Info!=NULL)
        Event.Info=*Info;

    DoingEvent=true;
    RetValue=CTD_Event(&Event);
    DoingEvent=false;

    return RetValue;
}

/*******************************************************************************
 * NAME:
 *    W32CommitDialog::OnCommand
 *
 * SYNOPSIS:
 *    void W32CommitDialog::OnCommand(int ID,int Code,HWND Ctrl);
 *
 * PARAMETERS:
 *    ID [I] -- The control ID
 *    Code [I] -- What happened
 *    Ctrl [I] -- The control
 *
 * FUNCTION:
 *    Handles the user picking an old message.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void W32CommitDialog::OnCommand(int ID,int Code,HWND Ctrl)
{
    union CTDEventData Info;
    LRESULT Index;

    if(ID!=IDC_COMMIT_HISTORY || Code!=CBN_SELCHANGE)
        return;
    Index=SendMessageW(Ctrl,CB_GETCURSEL,0,0);
    if(Index<0)
        return;
    Info.ComboBox.BoxID=e_UICTD_ComboBox_History;
    Info.ComboBox.ItemID=(uintptr_t)SendMessageW(Ctrl,CB_GETITEMDATA,Index,0);
    SendEvent(e_CTDEvent_ComboBoxPicked,&Info);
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
    (void)Win;      // The dialogs find what to open over
    m_CommitDialog=new W32CommitDialog;
    if(!m_CommitDialog->Init())
    {
        delete m_CommitDialog;
        m_CommitDialog=NULL;
        return false;
    }
    return true;
}

void UIFree_CommitDialog(void)
{
    delete m_CommitDialog;
    m_CommitDialog=NULL;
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
    return m_CommitDialog->Run();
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
    if(UIObj!=e_UICTD_ComboBox_History)
        return NULL;
    return W32Control<t_UIComboBoxCtrl>(m_CommitDialog->GetCtrl(
            IDC_COMMIT_HISTORY));
}

t_UIMultiLineTextInputCtrl *UICTD_GetMultiLineText(
        e_UICTD_MultiLineTextType UIObj)
{
    switch(UIObj)
    {
        case e_UICTD_MultiLineText_Files:
            return W32Control<t_UIMultiLineTextInputCtrl>(
                    m_CommitDialog->GetCtrl(IDC_COMMIT_FILES));
        case e_UICTD_MultiLineText_Message:
            return W32Control<t_UIMultiLineTextInputCtrl>(
                    m_CommitDialog->GetCtrl(IDC_COMMIT_MESSAGE));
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
    m_CommitDialog->SetMargin(Column);
}
