/*******************************************************************************
 * FILENAME:
 *    Dialog_NewVersionCheck.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the logic for the check for a new version dialog.  The UI
 *    only shows the widgets and sends events to NVC_Event().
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
#include "App/Dialogs/Dialog_NewVersionCheck.h"
#include "App/VersionCheckSystem.h"
#include "UI/UINewVersionCheckDialog.h"
#include "UI/UISystem.h"
#include <string>

/*** DEFINES                  ***/
#define DOWNLOAD_URL            "https://www.weldmerge.org/Download.php"

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/
static void NVC_CheckEvent(e_VersionCheckEventType Event);
static void NVC_SetCurrentStep(e_UINVC_StepType CurrentStep);
static void NVC_ShowLatestVersion(void);
static void NVC_ShowError(void);
static void NVC_ShowResult(const std::string &Text,bool ShowDownload);

/*** VARIABLE DEFINITIONS     ***/
static bool m_NVC_Open;                     // The dialog is open
static e_UINVC_StepType m_NVC_CurrentStep;  // What we are doing now (MAX = done)

/*******************************************************************************
 * NAME:
 *    RunNewVersionCheckDialog
 *
 * SYNOPSIS:
 *    void RunNewVersionCheckDialog(t_UIMainWindow *Win,bool AlreadyChecked);
 *
 * PARAMETERS:
 *    Win [I] -- The parent window
 *    AlreadyChecked [I] -- If this is true then a check has just been done so
 *                          jump to showing the result.  If it's false then do
 *                          the check showing the user each step.
 *
 * FUNCTION:
 *    Shows the check for a new version dialog.  If there is a new version
 *    the user can press a button to open the download page.
 *
 *    Does nothing if the dialog is already open.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    NVC_Event(), IsNewVersionCheckDialogOpen()
 ******************************************************************************/
void RunNewVersionCheckDialog(t_UIMainWindow *Win,bool AlreadyChecked)
{
    if(m_NVC_Open)
        return;
    if(!UIAlloc_NewVersionCheckDialog(Win))
        return;
    m_NVC_Open=true;

    UIMakeLabelVisible(UINVC_GetLabel(e_UINVC_Label_Result),false);
    UIMakeButtonVisible(UINVC_GetButton(e_UINVC_Button_GotoDownloadPage),
            false);
    UIEnableButton(UINVC_GetButton(e_UINVC_Button_Ok),false);

    if(AlreadyChecked)
    {
        NVC_ShowLatestVersion();
    }
    else
    {
        NVC_SetCurrentStep(e_UINVC_Step_Connect);
        if(!StartVersionCheck(NVC_CheckEvent))
            NVC_ShowError();
    }

    UIShow_NewVersionCheckDialog();

    /* The user may have closed the dialog before the check was done */
    if(!AlreadyChecked)
        StopVersionCheck();

    UIFree_NewVersionCheckDialog();
    m_NVC_Open=false;
}

/*******************************************************************************
 * NAME:
 *    IsNewVersionCheckDialogOpen
 *
 * SYNOPSIS:
 *    bool IsNewVersionCheckDialogOpen(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Checks if the user is looking at the new version dialog.
 *
 * RETURNS:
 *    true -- It's open
 *    false -- It's not open
 *
 * SEE ALSO:
 *    RunNewVersionCheckDialog()
 ******************************************************************************/
bool IsNewVersionCheckDialogOpen(void)
{
    return m_NVC_Open;
}

/*******************************************************************************
 * NAME:
 *    NVC_Event
 *
 * SYNOPSIS:
 *    bool NVC_Event(const struct NVCEvent *Event);
 *
 * PARAMETERS:
 *    Event [I] -- The event from the UI
 *
 * FUNCTION:
 *    Handles events from the UI's new version dialog.
 *
 * RETURNS:
 *    true -- Accept the event
 *    false -- Cancel the event
 *
 * SEE ALSO:
 *    RunNewVersionCheckDialog()
 ******************************************************************************/
bool NVC_Event(const struct NVCEvent *Event)
{
    switch(Event->EventType)
    {
        case e_NVCEvent_BttnTriggered:
            if(Event->Info.Bttn.BttnID==e_UINVC_Button_GotoDownloadPage)
            {
                if(!UIOpenExternal(DOWNLOAD_URL))
                {
                    UIMsgBox(e_UIMsgBox_Error,"Version Check",
                            "Could not open your web browser.  You can "
                            "download the new version from:\n" DOWNLOAD_URL);
                }
            }
        break;
        case e_NVCEventMAX:
        default:
        break;
    }
    return true;
}

/*******************************************************************************
 * NAME:
 *    NVC_CheckEvent
 *
 * SYNOPSIS:
 *    static void NVC_CheckEvent(e_VersionCheckEventType Event);
 *
 * PARAMETERS:
 *    Event [I] -- What happened
 *
 * FUNCTION:
 *    Updates the dialog as the version check runs.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    VersionCheckSystem.cpp/StartVersionCheck()
 ******************************************************************************/
static void NVC_CheckEvent(e_VersionCheckEventType Event)
{
    switch(Event)
    {
        case e_VersionCheckEvent_Connected:
            NVC_SetCurrentStep(e_UINVC_Step_Reading);
        break;
        case e_VersionCheckEvent_Done:
            NVC_ShowLatestVersion();
        break;
        case e_VersionCheckEvent_Error:
        case e_VersionCheckEventMAX:
        default:
            NVC_ShowError();
        break;
    }
}

/*******************************************************************************
 * NAME:
 *    NVC_SetCurrentStep
 *
 * SYNOPSIS:
 *    static void NVC_SetCurrentStep(e_UINVC_StepType CurrentStep);
 *
 * PARAMETERS:
 *    CurrentStep [I] -- The step we are doing now (e_UINVC_StepMAX if they
 *                       are all done)
 *
 * FUNCTION:
 *    Marks the steps before this one as done and this one as being done.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static void NVC_SetCurrentStep(e_UINVC_StepType CurrentStep)
{
    e_UINVC_StepModeType Mode;
    int Step;

    m_NVC_CurrentStep=CurrentStep;
    for(Step=0;Step<e_UINVC_StepMAX;Step++)
    {
        if(Step<CurrentStep)
            Mode=e_UINVC_StepMode_Done;
        else if(Step==CurrentStep)
            Mode=e_UINVC_StepMode_Doing;
        else
            Mode=e_UINVC_StepMode_Clear;
        UINVC_SetStepMode((e_UINVC_StepType)Step,Mode);
    }
}

/*******************************************************************************
 * NAME:
 *    NVC_ShowLatestVersion
 *
 * SYNOPSIS:
 *    static void NVC_ShowLatestVersion(void);
 *    static void NVC_ShowError(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Shows how the check turned out: the latest version, or what we were
 *    doing when it failed.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    NVC_ShowResult()
 ******************************************************************************/
static void NVC_ShowLatestVersion(void)
{
    struct VersionNumber Latest;
    std::string VerStr;

    NVC_SetCurrentStep(e_UINVC_StepMAX);

    if(!GetLatestVersion(Latest))
    {
        NVC_ShowResult("Up to date",false);
        return;
    }

    /* Only show the rev and patch if they are used */
    VerStr=std::to_string(Latest.Major)+"."+std::to_string(Latest.Minor);
    if(Latest.Rev>0 || Latest.Patch>0)
        VerStr+="."+std::to_string(Latest.Rev);
    if(Latest.Patch>0)
        VerStr+="."+std::to_string(Latest.Patch);
    NVC_ShowResult("Version "+VerStr+" available",true);
}

static void NVC_ShowError(void)
{
    int Step;

    for(Step=0;Step<e_UINVC_StepMAX;Step++)
        UINVC_SetStepMode((e_UINVC_StepType)Step,e_UINVC_StepMode_Clear);

    if(m_NVC_CurrentStep==e_UINVC_Step_Connect)
        NVC_ShowResult("Failed to connect to the web site",false);
    else
        NVC_ShowResult("Failed to read the latest version",false);
}

/*******************************************************************************
 * NAME:
 *    NVC_ShowResult
 *
 * SYNOPSIS:
 *    static void NVC_ShowResult(const std::string &Text,bool ShowDownload);
 *
 * PARAMETERS:
 *    Text [I] -- The result to show
 *    ShowDownload [I] -- Show the button that opens the download page
 *
 * FUNCTION:
 *    Shows the result of the check and lets the user press OK.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static void NVC_ShowResult(const std::string &Text,bool ShowDownload)
{
    t_UILabelCtrl *Result;

    Result=UINVC_GetLabel(e_UINVC_Label_Result);
    UISetLabelText(Result,Text.c_str());
    UIMakeLabelVisible(Result,true);
    UIMakeButtonVisible(UINVC_GetButton(e_UINVC_Button_GotoDownloadPage),
            ShowDownload);
    UIEnableButton(UINVC_GetButton(e_UINVC_Button_Ok),true);
}
