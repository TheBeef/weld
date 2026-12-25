/*******************************************************************************
 * FILENAME:
 *    W32_NewVersionCheckDialog.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Win32 version of the new version check dialog.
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
#include "UI/Win32/W32_NewVersionCheckDialog.h"
#include "UI/Win32/W32_Control.h"
#include "UI/Win32/W32_Resource.h"

/*** DEFINES                  ***/
#define TEXT_STEP_DOING         L"\x27A1"       // Arrow
#define TEXT_STEP_DONE          L"\x2714"       // Check mark

#define MARK_FONT_SIZE          9       // In points
#define RESULT_FONT_SIZE        14

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/
static HFONT MakeFont(const wchar_t *Name,int PointSize);

/*** VARIABLE DEFINITIONS     ***/
static W32NewVersionCheckDialog *m_NewVersionCheckDialog;

/* The controls (in the same order as e_UINVC_StepType) */
static const int m_StepIDs[e_UINVC_StepMAX]=
{
    IDC_NEWVERSION_CONNECT,
    IDC_NEWVERSION_READING,
    IDC_NEWVERSION_CHECK,
};

/*******************************************************************************
 * NAME:
 *    MakeFont
 *
 * SYNOPSIS:
 *    static HFONT MakeFont(const wchar_t *Name,int PointSize);
 *
 * PARAMETERS:
 *    Name [I] -- The name of the font
 *    PointSize [I] -- The size of the font
 *
 * FUNCTION:
 *    Makes a font.
 *
 * RETURNS:
 *    The font (use DeleteObject() to free it).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static HFONT MakeFont(const wchar_t *Name,int PointSize)
{
    /* W32_Scale(96) is the number of pixels in an inch */
    return CreateFontW(-MulDiv(PointSize,W32_Scale(96),72),0,0,0,FW_NORMAL,
            FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS,DEFAULT_QUALITY,DEFAULT_PITCH|FF_DONTCARE,
            Name);
}

/*******************************************************************************
 * NAME:
 *    W32NewVersionCheckDialog::W32NewVersionCheckDialog
 *
 * SYNOPSIS:
 *    W32NewVersionCheckDialog::W32NewVersionCheckDialog();
 *    W32NewVersionCheckDialog::~W32NewVersionCheckDialog();
 *    bool W32NewVersionCheckDialog::Init(void);
 *    void W32NewVersionCheckDialog::OnCommand(int ID,int Code,HWND Ctrl);
 *
 * PARAMETERS:
 *    ID [I] -- The control ID
 *    Code [I] -- What happened
 *    Ctrl [I] -- The control
 *
 * FUNCTION:
 *    Sets up / frees / makes the dialog and handles the download button.
 *
 * RETURNS:
 *    true -- The dialog was made
 *    false -- There was an error
 *
 * SEE ALSO:
 *    UIAlloc_NewVersionCheckDialog()
 ******************************************************************************/
W32NewVersionCheckDialog::W32NewVersionCheckDialog()
{
    MarkFont=NULL;
    ResultFont=NULL;
}

W32NewVersionCheckDialog::~W32NewVersionCheckDialog()
{
    if(MarkFont!=NULL)
        DeleteObject(MarkFont);
    if(ResultFont!=NULL)
        DeleteObject(ResultFont);
}

bool W32NewVersionCheckDialog::Init(void)
{
    int r;

    if(!Create(IDD_NEWVERSION))
        return false;
    MarkFont=MakeFont(L"Segoe UI Symbol",MARK_FONT_SIZE);
    ResultFont=MakeFont(L"Segoe UI",RESULT_FONT_SIZE);
    for(r=0;r<e_UINVC_StepMAX;r++)
        SendMessageW(GetCtrl(m_StepIDs[r]),WM_SETFONT,(WPARAM)MarkFont,FALSE);
    SendMessageW(GetCtrl(IDC_NEWVERSION_RESULT),WM_SETFONT,
            (WPARAM)ResultFont,FALSE);
    /* OK is disabled until the check is done */
    FirstFocus=GetCtrl(IDCANCEL);
    return true;
}

void W32NewVersionCheckDialog::OnCommand(int ID,int Code,HWND Ctrl)
{
    struct NVCEvent Event;

    (void)Ctrl;
    if(ID!=IDC_NEWVERSION_DOWNLOAD || Code!=BN_CLICKED)
        return;
    Event.EventType=e_NVCEvent_BttnTriggered;
    Event.Info.Bttn.BttnID=e_UINVC_Button_GotoDownloadPage;
    NVC_Event(&Event);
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
    (void)Win;      // The dialogs find what to open over
    m_NewVersionCheckDialog=new W32NewVersionCheckDialog;
    if(!m_NewVersionCheckDialog->Init())
    {
        delete m_NewVersionCheckDialog;
        m_NewVersionCheckDialog=NULL;
        return false;
    }
    return true;
}

void UIFree_NewVersionCheckDialog(void)
{
    delete m_NewVersionCheckDialog;
    m_NewVersionCheckDialog=NULL;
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
    m_NewVersionCheckDialog->Run();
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
            return W32Control<t_UIButtonCtrl>(
                    m_NewVersionCheckDialog->GetCtrl(
                    IDC_NEWVERSION_DOWNLOAD));
        case e_UINVC_Button_Ok:
            return W32Control<t_UIButtonCtrl>(
                    m_NewVersionCheckDialog->GetCtrl(IDOK));
        case e_UINVC_ButtonMAX:
        default:
        break;
    }
    return NULL;
}

t_UILabelCtrl *UINVC_GetLabel(e_UINVC_LabelType UIObj)
{
    if(UIObj!=e_UINVC_Label_Result)
        return NULL;
    return W32Control<t_UILabelCtrl>(m_NewVersionCheckDialog->GetCtrl(
            IDC_NEWVERSION_RESULT));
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
    const wchar_t *Mark;

    if(Step<0 || Step>=e_UINVC_StepMAX)
        return;
    Mark=L"";
    if(Mode==e_UINVC_StepMode_Doing)
        Mark=TEXT_STEP_DOING;
    else if(Mode==e_UINVC_StepMode_Done)
        Mark=TEXT_STEP_DONE;
    SetWindowTextW(m_NewVersionCheckDialog->GetCtrl(m_StepIDs[Step]),Mark);
}
