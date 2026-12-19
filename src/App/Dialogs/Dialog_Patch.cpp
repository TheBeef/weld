/*******************************************************************************
 * FILENAME:
 *    Dialog_Patch.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the logic for the "Format as Patch" dialog.  The UI only
 *    shows the widgets and sends events to PTD_Event().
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
#include "App/Dialogs/Dialog_Patch.h"
#include "OS/OSFile.h"
#include "UI/UIPatchDialog.h"
#include "UI/UISystem.h"

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/
static void PTD_UpdatePatch(void);
static void PTD_SavePatch(void);

/*** VARIABLE DEFINITIONS     ***/
static t_PatchMaker m_PTD_MakePatch;
static std::string m_PTD_Patch;         // The patch being shown

/*******************************************************************************
 * NAME:
 *    RunPatchDialog
 *
 * SYNOPSIS:
 *    void RunPatchDialog(t_UIMainWindow *Win,int NumPanes,
 *          const t_PatchMaker &MakePatch);
 *
 * PARAMETERS:
 *    Win [I] -- The parent window
 *    NumPanes [I] -- The number of panes (picking a side needs 3)
 *    MakePatch [I] -- Called to make the patch text
 *
 * FUNCTION:
 *    Shows a patch made from a comparison with options to copy or save it.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    PTD_Event()
 ******************************************************************************/
void RunPatchDialog(t_UIMainWindow *Win,int NumPanes,
        const t_PatchMaker &MakePatch)
{
    if(!UIAlloc_PatchDialog(Win))
        return;
    m_PTD_MakePatch=MakePatch;

    UIMakeGroupBoxVisible(UIPTD_GetGroupBox(e_UIPTD_GroupBox_Side),
            NumPanes>2);
    PTD_UpdatePatch();

    UIShow_PatchDialog();

    UIFree_PatchDialog();
    m_PTD_MakePatch=nullptr;
    m_PTD_Patch="";
}

/*******************************************************************************
 * NAME:
 *    PTD_Event
 *
 * SYNOPSIS:
 *    bool PTD_Event(const struct PTDEvent *Event);
 *
 * PARAMETERS:
 *    Event [I] -- The event from the UI
 *
 * FUNCTION:
 *    Handles events from the UI's "Format as Patch" dialog.
 *
 * RETURNS:
 *    true -- Accept the event
 *    false -- Cancel the event
 *
 * SEE ALSO:
 *    RunPatchDialog()
 ******************************************************************************/
bool PTD_Event(const struct PTDEvent *Event)
{
    switch(Event->EventType)
    {
        case e_PTDEvent_BttnTriggered:
            switch(Event->Info.Bttn.BttnID)
            {
                case e_UIPTD_Button_Copy:
                    UICopyToClipboard(m_PTD_Patch);
                break;
                case e_UIPTD_Button_Save:
                    PTD_SavePatch();
                break;
                case e_UIPTD_ButtonMAX:
                default:
                break;
            }
        break;
        case e_PTDEvent_CheckboxChange:
        case e_PTDEvent_RadioBttnSelected:
            PTD_UpdatePatch();
        break;
        case e_PTDEventMAX:
        default:
        break;
    }
    return true;
}

/*******************************************************************************
 * NAME:
 *    PTD_UpdatePatch
 *
 * SYNOPSIS:
 *    static void PTD_UpdatePatch(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Makes the patch again (from the options picked) and shows it.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static void PTD_UpdatePatch(void)
{
    bool RightSide;
    bool Reverse;

    if(!m_PTD_MakePatch)
        return;

    RightSide=UIIsRadioBttnSelected(UIPTD_GetRadioBttn(
            e_UIPTD_RadioBttn_RightSide));
    Reverse=UIGetCheckboxCheckStatus(UIPTD_GetCheckbox(
            e_UIPTD_Checkbox_Reverse));
    m_PTD_Patch=m_PTD_MakePatch(RightSide?1:0,Reverse);
    UISetMultiLineTextCtrlText(UIPTD_GetMultiLineText(
            e_UIPTD_MultiLineText_Patch),m_PTD_Patch);
}

/*******************************************************************************
 * NAME:
 *    PTD_SavePatch
 *
 * SYNOPSIS:
 *    static void PTD_SavePatch(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Asks the user for a filename and saves the patch.  If the patch was saved
 *    the dialog is closed.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static void PTD_SavePatch(void)
{
    std::string Path;
    std::string Error;

    if(!UISaveFileReq("Save Patch",Path,
            "Patch files|*.patch;*.diff\nAll files|*\n"))
    {
        return;
    }
    if(!OS_WriteWholeFile(Path,m_PTD_Patch))
    {
        Error="Could not save the patch:\n"+OS_GetLastErrorString();
        UIMsgBox(e_UIMsgBox_Error,"Save Patch",Error.c_str());
        return;
    }
    UIClose_PatchDialog();
}
