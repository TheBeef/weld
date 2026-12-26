/*******************************************************************************
 * FILENAME:
 *    Dialog_NewDiff.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the logic for the new comparison dialog.  The UI only
 *    shows the widgets and sends events to NDD_Event().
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
#include "App/Dialogs/Dialog_NewDiff.h"
#include "OS/OSFile.h"
#include "UI/UINewDiffDialog.h"
#include "UI/UISystem.h"

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/
static void NDD_RethinkGUI(void);
static std::string NDD_GetPath(e_UINDD_TextInputType Input);
static void NDD_BrowseForFile(e_UINDD_TextInputType Input,
        std::string &LastDir,const char *Filters);
static void NDD_BrowseForFolder(e_UINDD_TextInputType Input,
        std::string &LastDir);
static void NDD_HandleButton(e_UINDD_ButtonType Bttn);
static bool NDD_HandleOk(void);

/*** VARIABLE DEFINITIONS     ***/
/* The request being filled in (NULL if the dialog isn't open) */
static struct NewDiffRequest *m_NDD_Req;

/* The tab for each type of comparison */
static const e_UINDD_PageType m_NDD_Pages[e_NewDiffMAX]=
{
    e_UINDD_Page_File,
    e_UINDD_Page_Folder,
    e_UINDD_Page_VC,
    e_UINDD_Page_Patch,
};

/* The inputs for each pane */
static const e_UINDD_TextInputType m_NDD_FileInputs[3]=
{
    e_UINDD_TextInput_File0,
    e_UINDD_TextInput_File1,
    e_UINDD_TextInput_File2,
};
static const e_UINDD_TextInputType m_NDD_FolderInputs[3]=
{
    e_UINDD_TextInput_Folder0,
    e_UINDD_TextInput_Folder1,
    e_UINDD_TextInput_Folder2,
};

/*******************************************************************************
 * NAME:
 *    RunNewDiffDialog
 *
 * SYNOPSIS:
 *    bool RunNewDiffDialog(t_UIMainWindow *Win,struct NewDiffRequest &Req);
 *
 * PARAMETERS:
 *    Win [I] -- The parent window
 *    Req [I/O] -- The request.  The type is used to pick the starting tab.
 *                 Filled in with what the user picked.  The Last...Dir
 *                 strings are where the "..." buttons start and are updated
 *                 with the folders the user picks (even if the user
 *                 cancels).
 *
 * FUNCTION:
 *    Asks the user what to compare.
 *
 * RETURNS:
 *    true -- The user pressed OK
 *    false -- The user cancelled or there was an error
 *
 * SEE ALSO:
 *    NDD_Event()
 ******************************************************************************/
bool RunNewDiffDialog(t_UIMainWindow *Win,struct NewDiffRequest &Req)
{
    bool RetValue;

    if(!UIAlloc_NewDiffDialog(Win))
        return false;
    m_NDD_Req=&Req;

    UICheckCheckbox(UINDD_GetCheckbox(e_UINDD_Checkbox_FileThreeWay),
            Req.ThreeWay);
    UICheckCheckbox(UINDD_GetCheckbox(e_UINDD_Checkbox_FolderThreeWay),
            Req.ThreeWay);
    UITabCtrlMakeTabActiveUsingIndex(UINDD_GetPageTabs(),
            m_NDD_Pages[Req.Type]);
    NDD_RethinkGUI();

    RetValue=UIShow_NewDiffDialog();

    UIFree_NewDiffDialog();
    m_NDD_Req=NULL;

    return RetValue;
}

/*******************************************************************************
 * NAME:
 *    NDD_Event
 *
 * SYNOPSIS:
 *    bool NDD_Event(const struct NDDEvent *Event);
 *
 * PARAMETERS:
 *    Event [I] -- The event from the UI
 *
 * FUNCTION:
 *    Handles events from the UI's new comparison dialog.
 *
 * RETURNS:
 *    true -- Accept the event
 *    false -- Cancel the event
 *
 * SEE ALSO:
 *    RunNewDiffDialog()
 ******************************************************************************/
bool NDD_Event(const struct NDDEvent *Event)
{
    if(m_NDD_Req==NULL)
        return true;

    switch(Event->EventType)
    {
        case e_NDDEvent_BttnTriggered:
            NDD_HandleButton(Event->Info.Bttn.BttnID);
        break;
        case e_NDDEvent_CheckboxChange:
            NDD_RethinkGUI();
        break;
        case e_NDDEvent_OkPressed:
            return NDD_HandleOk();
        case e_NDDEventMAX:
        default:
        break;
    }
    return true;
}

/*******************************************************************************
 * NAME:
 *    NDD_RethinkGUI
 *
 * SYNOPSIS:
 *    static void NDD_RethinkGUI(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Shows the inputs needed for a 2 or 3 way comparison (from the 3-way
 *    checkboxes).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static void NDD_RethinkGUI(void)
{
    bool File3Way;
    bool Folder3Way;

    File3Way=UIGetCheckboxCheckStatus(UINDD_GetCheckbox(
            e_UINDD_Checkbox_FileThreeWay));
    Folder3Way=UIGetCheckboxCheckStatus(UINDD_GetCheckbox(
            e_UINDD_Checkbox_FolderThreeWay));

    UIMakeLabelVisible(UINDD_GetLabel(e_UINDD_Label_File2),File3Way);
    UIMakeTextCtrlVisible(UINDD_GetTextInput(e_UINDD_TextInput_File2),
            File3Way);
    UIMakeButtonVisible(UINDD_GetButton(e_UINDD_Button_FileBrowse2),
            File3Way);
    UISetLabelText(UINDD_GetLabel(e_UINDD_Label_File1),
            File3Way?"&Middle:":"&Right:");

    UIMakeLabelVisible(UINDD_GetLabel(e_UINDD_Label_Folder2),Folder3Way);
    UIMakeTextCtrlVisible(UINDD_GetTextInput(e_UINDD_TextInput_Folder2),
            Folder3Way);
    UIMakeButtonVisible(UINDD_GetButton(e_UINDD_Button_FolderBrowse2),
            Folder3Way);
    UISetLabelText(UINDD_GetLabel(e_UINDD_Label_Folder1),
            Folder3Way?"&Middle:":"&Right:");
}

/*******************************************************************************
 * NAME:
 *    NDD_GetPath
 *
 * SYNOPSIS:
 *    static std::string NDD_GetPath(e_UINDD_TextInputType Input);
 *
 * PARAMETERS:
 *    Input [I] -- The input to read
 *
 * FUNCTION:
 *    Gets the path in one of the inputs (with any spaces around it
 *    removed).
 *
 * RETURNS:
 *    The path (with '/' separators) or "" if the input is empty.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static std::string NDD_GetPath(e_UINDD_TextInputType Input)
{
    static const char Spaces[]=" \t\r\n\v\f";
    std::string Text;
    size_t Start;

    UIGetTextCtrlText(UINDD_GetTextInput(Input),Text);
    Start=Text.find_first_not_of(Spaces);
    if(Start==std::string::npos)
        return "";
    return OS_FromNativePath(Text.substr(Start,
            Text.find_last_not_of(Spaces)-Start+1));
}

/*******************************************************************************
 * NAME:
 *    NDD_HandleButton
 *
 * SYNOPSIS:
 *    static void NDD_HandleButton(e_UINDD_ButtonType Bttn);
 *
 * PARAMETERS:
 *    Bttn [I] -- The button that was clicked
 *
 * FUNCTION:
 *    Handles a "..." button being clicked.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    NDD_BrowseForFile(), NDD_BrowseForFolder()
 ******************************************************************************/
static void NDD_HandleButton(e_UINDD_ButtonType Bttn)
{
    switch(Bttn)
    {
        case e_UINDD_Button_FileBrowse0:
            NDD_BrowseForFile(m_NDD_FileInputs[0],
                    m_NDD_Req->LastFileDirs[0],NULL);
        break;
        case e_UINDD_Button_FileBrowse1:
            NDD_BrowseForFile(m_NDD_FileInputs[1],
                    m_NDD_Req->LastFileDirs[1],NULL);
        break;
        case e_UINDD_Button_FileBrowse2:
            NDD_BrowseForFile(m_NDD_FileInputs[2],
                    m_NDD_Req->LastFileDirs[2],NULL);
        break;
        case e_UINDD_Button_FolderBrowse0:
            NDD_BrowseForFolder(m_NDD_FolderInputs[0],
                    m_NDD_Req->LastFolderDirs[0]);
        break;
        case e_UINDD_Button_FolderBrowse1:
            NDD_BrowseForFolder(m_NDD_FolderInputs[1],
                    m_NDD_Req->LastFolderDirs[1]);
        break;
        case e_UINDD_Button_FolderBrowse2:
            NDD_BrowseForFolder(m_NDD_FolderInputs[2],
                    m_NDD_Req->LastFolderDirs[2]);
        break;
        case e_UINDD_Button_VCBrowse:
            NDD_BrowseForFolder(e_UINDD_TextInput_VCFolder,
                    m_NDD_Req->LastVCDir);
        break;
        case e_UINDD_Button_PatchFolderBrowse:
            NDD_BrowseForFolder(e_UINDD_TextInput_PatchFolder,
                    m_NDD_Req->LastPatchFolderDir);
        break;
        case e_UINDD_Button_PatchFileBrowse:
            NDD_BrowseForFile(e_UINDD_TextInput_PatchFile,
                    m_NDD_Req->LastPatchFileDir,
                    "Patch files|*.patch;*.diff\nAll files|*\n");
        break;
        case e_UINDD_ButtonMAX:
        default:
        break;
    }
}

/*******************************************************************************
 * NAME:
 *    NDD_BrowseForFile
 *
 * SYNOPSIS:
 *    static void NDD_BrowseForFile(e_UINDD_TextInputType Input,
 *          std::string &LastDir,const char *Filters);
 *    static void NDD_BrowseForFolder(e_UINDD_TextInputType Input,
 *          std::string &LastDir);
 *
 * PARAMETERS:
 *    Input [I] -- The input to fill in
 *    LastDir [I/O] -- The last folder picked for this input
 *    Filters [I] -- The types of files to show (see UIOpenFileReq()).  NULL
 *                   for all files.
 *
 * FUNCTION:
 *    Asks the user for a file / folder and puts it in an input.  The
 *    requester starts at what is in the input, or if it's empty the last
 *    folder picked for that input.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static void NDD_BrowseForFile(e_UINDD_TextInputType Input,
        std::string &LastDir,const char *Filters)
{
    std::string Path;

    Path=NDD_GetPath(Input);
    if(Path.empty())
        Path=LastDir;
    if(!UIOpenFileReq("Select File",Path,Filters))
        return;
    UISetTextCtrlText(UINDD_GetTextInput(Input),OS_ToNativePath(Path));
    LastDir=OS_DirName(OS_NormPath(Path));
}

static void NDD_BrowseForFolder(e_UINDD_TextInputType Input,
        std::string &LastDir)
{
    std::string Path;

    Path=NDD_GetPath(Input);
    if(Path.empty())
        Path=LastDir;
    if(!UIOpenDirReq("Select Folder",Path))
        return;
    UISetTextCtrlText(UINDD_GetTextInput(Input),OS_ToNativePath(Path));
    LastDir=Path;
}

/*******************************************************************************
 * NAME:
 *    NDD_HandleOk
 *
 * SYNOPSIS:
 *    static bool NDD_HandleOk(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Handles OK being pressed.  Copies what the user picked into the request
 *    and checks that nothing is missing.
 *
 * RETURNS:
 *    true -- Everything is filled in (close the dialog)
 *    false -- Something is missing.  The user has been told (stay open).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static bool NDD_HandleOk(void)
{
    struct NewDiffRequest &Req=*m_NDD_Req;
    OSStatInfo Info;
    int Count;
    int p;

    switch(UITabCtrlGetActiveTabIndex(UINDD_GetPageTabs()))
    {
        case e_UINDD_Page_File:
            Req.Type=e_NewDiff_File;
            Req.ThreeWay=UIGetCheckboxCheckStatus(UINDD_GetCheckbox(
                    e_UINDD_Checkbox_FileThreeWay));
            for(p=0;p<3;p++)
                Req.Paths[p]=NDD_GetPath(m_NDD_FileInputs[p]);

            /* Remember the folders of typed in files too */
            Count=Req.ThreeWay?3:2;
            for(p=0;p<Count;p++)
            {
                if(!Req.Paths[p].empty())
                {
                    Req.LastFileDirs[p]=OS_DirName(OS_NormPath(
                            Req.Paths[p]));
                }
            }
        break;
        case e_UINDD_Page_Folder:
            Req.Type=e_NewDiff_Folder;
            Req.ThreeWay=UIGetCheckboxCheckStatus(UINDD_GetCheckbox(
                    e_UINDD_Checkbox_FolderThreeWay));
            for(p=0;p<3;p++)
                Req.Paths[p]=NDD_GetPath(m_NDD_FolderInputs[p]);
            if(Req.Paths[0].empty() || Req.Paths[1].empty() ||
                    (Req.ThreeWay && Req.Paths[2].empty()))
            {
                UIMsgBox(e_UIMsgBox_Warning,"New Comparison",
                        "Please pick the folders to compare.");
                return false;
            }
            Count=Req.ThreeWay?3:2;
            for(p=0;p<Count;p++)
                Req.LastFolderDirs[p]=Req.Paths[p];
        break;
        case e_UINDD_Page_VC:
            Req.Type=e_NewDiff_VC;
            Req.ThreeWay=false;
            Req.Paths[0]=NDD_GetPath(e_UINDD_TextInput_VCFolder);
            if(Req.Paths[0].empty())
            {
                UIMsgBox(e_UIMsgBox_Warning,"New Comparison",
                        "Please pick a folder.");
                return false;
            }
            Req.LastVCDir=Req.Paths[0];
        break;
        case e_UINDD_Page_Patch:
            Req.Type=e_NewDiff_Patch;
            Req.ThreeWay=false;
            Req.Paths[0]=NDD_GetPath(e_UINDD_TextInput_PatchFolder);
            Req.Paths[1]=NDD_GetPath(e_UINDD_TextInput_PatchFile);
            if(Req.Paths[0].empty() || Req.Paths[1].empty())
            {
                UIMsgBox(e_UIMsgBox_Warning,"New Comparison",
                        "Please pick a folder and a patch file.");
                return false;
            }
            if(!OS_Stat(Req.Paths[0],Info) || !Info.IsDir)
            {
                UIMsgBox(e_UIMsgBox_Warning,"New Comparison",
                        ("Could not find the folder "+
                        OS_ToNativePath(Req.Paths[0])).c_str());
                return false;
            }
            if(!OS_Stat(Req.Paths[1],Info) || Info.IsDir)
            {
                UIMsgBox(e_UIMsgBox_Warning,"New Comparison",
                        ("Could not find the patch file "+
                        OS_ToNativePath(Req.Paths[1])).c_str());
                return false;
            }
            Req.LastPatchFolderDir=Req.Paths[0];
            Req.LastPatchFileDir=OS_DirName(OS_NormPath(Req.Paths[1]));
        break;
        case e_UINDD_PageMAX:
        default:
            return false;
    }
    return true;
}
