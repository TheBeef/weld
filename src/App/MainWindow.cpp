/*******************************************************************************
 * FILENAME:
 *    MainWindow.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the main window controller.  It is a port of the non GUI
 *    parts of Meld's meldwindow.py.
 *
 * COPYRIGHT:
 *    Copyright 2026 by Paul Hutchinson
 *    Derived from Meld, Copyright (C) 2002-2006 Stephen Kennedy,
 *    2010-2026 Kai Willadsen.
 *
 *    This program is free software; you can redistribute it and/or modify
 *    it under the terms of the GNU General Public License as published by
 *    the Free Software Foundation; either version 2 of the License, or (at
 *    your option) any later version.
 *
 ******************************************************************************/

/*** HEADER FILES TO INCLUDE  ***/
#include "App/MainWindow.h"
#include "App/Dialogs/Dialog_NewDiff.h"
#include "App/Dialogs/Dialog_NewVersionCheck.h"
#include "App/Dialogs/Dialog_Prefs.h"
#include "App/DirDiff.h"
#include "App/FileDiff.h"
#include "App/VersionCheckSystem.h"
#include "App/VCView.h"
#include "DirCompare/DirCompare.h"
#include "OS/OSFile.h"
#include "Session/Session.h"
#include "Settings/Settings.h"
#include "UI/UIDialogs.h"
#include "UI/UISystem.h"
#include "Version.h"
#include "VC/VC.h"
#include "VFS/VFS.h"
#include <algorithm>

/*** DEFINES                  ***/
#define APP_NAME            "Weld"
#define WIN_TITLE_NAME      APP_NAME " " WELD_VERSION_STR_MIN

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/

/*** VARIABLE DEFINITIONS     ***/
/* Commands that work no matter what document is shown */
static const e_CmdType m_GlobalCmds[]=
{
    e_Cmd_NewComparison,
    e_Cmd_Quit,
    e_Cmd_Preferences,
    e_Cmd_ShowToolbar,
    e_Cmd_ShowStatusbar,
    e_Cmd_Fullscreen,
    e_Cmd_ShowOverviewMap,
    e_Cmd_ShowLineNumbers,
    e_Cmd_ShowWhitespace,
    e_Cmd_HighlightCurrentLine,
    e_Cmd_WrapLines,
    e_Cmd_LockScrolling,
    e_Cmd_NewVersionCheck,
    e_Cmd_About,
};

/* What to show in the about box */
static const char m_AboutText[]=
    "<h3>" APP_NAME " " WELD_VERSION_STR "</h3>"
    "<p>A visual diff and merge tool.</p>"
    "<p>A C++ port of Meld "
    "(<a href=\"https://meld.app\">meld.app</a>).</p>"
    "<p>Copyright 2026 by Paul Hutchinson<br>"
    "Meld is Copyright &copy; 2002-2026 Stephen Kennedy, "
    "Kai Willadsen and others.</p>"
    "<p>This program is free software; you can redistribute it "
    "and/or modify it under the terms of the GNU General Public "
    "License as published by the Free Software Foundation; either "
    "version 2 of the License, or (at your option) any later "
    "version.</p>"
    "<p>Icons: Silk icon set by Mark James "
    "(<a href=\"http://www.famfamfam.com/lab/icons/silk/\">"
    "famfamfam.com/lab/icons/silk</a>), licensed under the "
    "Creative Commons Attribution 2.5 License.</p>";

/*******************************************************************************
 * NAME:
 *    MW_Event
 *
 * SYNOPSIS:
 *    bool MW_Event(const struct UIMWEvent *Event);
 *
 * PARAMETERS:
 *    Event [I] -- The event from the UI
 *
 * FUNCTION:
 *    Handles events from the UI's main window.  The event is passed to the
 *    MainWindow object whose pointer is in 'Event->ID'.
 *
 * RETURNS:
 *    true -- The event was handled / allowed
 *    false -- The event was not handled / should be stopped
 *
 * SEE ALSO:
 *    MainWindow::HandleEvent()
 ******************************************************************************/
bool MW_Event(const struct UIMWEvent *Event)
{
    MainWindow *MW;

    MW=(MainWindow *)Event->ID;
    if(MW==NULL)
        return false;
    return MW->HandleEvent(Event);
}

/*******************************************************************************
 * NAME:
 *    MainWindow::MainWindow
 *
 * SYNOPSIS:
 *    MainWindow::MainWindow();
 *    MainWindow::~MainWindow();
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Constructor / destructor.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    MainWindow::Init()
 ******************************************************************************/
MainWindow::MainWindow()
{
    UIWin=NULL;
    CurrentDoc=NULL;
    ShuttingDown=false;
    ShowToolbar=true;
    ShowStatusbar=true;
    Fullscreen=false;
    LockScrolling=true;
}

MainWindow::~MainWindow()
{
    std::vector<Doc *> OldDocs;
    unsigned int r;

    /* Deleting a doc frees its view, which removes its tab, which makes
       the UI send us a "tab changed" event.  Take the docs out of the list
       (and ignore any events) before deleting them so we never look at a
       doc that is being deleted. */
    ShuttingDown=true;
    CurrentDoc=NULL;
    OldDocs.swap(Docs);
    for(r=0;r<OldDocs.size();r++)
    {
        if(UIWin!=NULL)
            UIMW_RemoveTab(UIWin,OldDocs[r]->GetTabContent());
        delete OldDocs[r];
    }
    if(UIWin!=NULL)
        UIMW_FreeMainWindow(UIWin);
    UIWin=NULL;
}

/*******************************************************************************
 * NAME:
 *    MainWindow::Init
 *
 * SYNOPSIS:
 *    bool MainWindow::Init(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Makes the UI window.
 *
 * RETURNS:
 *    true -- The window was made
 *    false -- There was an error
 *
 * SEE ALSO:
 *    MainWindow::Show()
 ******************************************************************************/
bool MainWindow::Init(void)
{
    UIWin=UIMW_AllocMainWindow((uintptr_t)this);
    if(UIWin==NULL)
        return false;
    UIMW_SetTitle(UIWin,WIN_TITLE_NAME);
    UIMW_SetGeometry(UIWin,g_Settings.WindowWidth,g_Settings.WindowHeight,
            g_Settings.WindowMaximized);
    RebuildFilterMenus();
    UpdateCmdStates();
    return true;
}

/*******************************************************************************
 * NAME:
 *    MainWindow::Show
 *
 * SYNOPSIS:
 *    void MainWindow::Show(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Shows the window.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void MainWindow::Show(void)
{
    UIMW_Show(UIWin);
}

/*******************************************************************************
 * NAME:
 *    MainWindow::AddDoc
 *
 * SYNOPSIS:
 *    void MainWindow::AddDoc(Doc *D);
 *
 * PARAMETERS:
 *    D [I] -- The document to add
 *
 * FUNCTION:
 *    Adds a document as a new tab and makes it the current tab.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    MainWindow::CloseDoc()
 ******************************************************************************/
void MainWindow::AddDoc(Doc *D)
{
    Docs.push_back(D);
    UIMW_AddTab(UIWin,D->GetTabContent(),D->GetLabel().c_str());
    UIMW_SetTabLabel(UIWin,D->GetTabContent(),D->GetLabel().c_str(),
            D->GetToolTip().c_str());
    UIMW_SetCurrentTab(UIWin,D->GetTabContent());
    CurrentDoc=D;
    D->Activated();
    UpdateCmdStates();
}

/*******************************************************************************
 * NAME:
 *    MainWindow::OpenFileDiff
 *
 * SYNOPSIS:
 *    FileDiff *MainWindow::OpenFileDiff(
 *          const std::vector<std::string> &Paths,
 *          const struct FileDiffOptions *Opts);
 *
 * PARAMETERS:
 *    Paths [I] -- 1 to 3 files to compare.  An empty path is a blank pane.
 *    Opts [I] -- Extra options (NULL for the defaults)
 *
 * FUNCTION:
 *    Opens a new file comparison tab.
 *
 * RETURNS:
 *    The new file comparison or NULL on error.
 *
 * SEE ALSO:
 *    MainWindow::OpenDirDiff(), MainWindow::OpenVCView()
 ******************************************************************************/
FileDiff *MainWindow::OpenFileDiff(const std::vector<std::string> &Paths,
        const struct FileDiffOptions *Opts)
{
    FileDiff *FD;

    if(Paths.empty() || Paths.size()>3)
        return NULL;
    FD=new FileDiff(this,Paths.size());
    if(!FD->Init())
    {
        delete FD;
        return NULL;
    }
    AddDoc(FD);
    FD->SetFiles(Paths,Opts);
    UpdateTabLabel(FD);
    return FD;
}

/*******************************************************************************
 * NAME:
 *    MainWindow::OpenDirDiff
 *
 * SYNOPSIS:
 *    DirDiff *MainWindow::OpenDirDiff(const std::vector<std::string> &Paths);
 *
 * PARAMETERS:
 *    Paths [I] -- 2 or 3 folders to compare (1 is allowed)
 *
 * FUNCTION:
 *    Opens a new folder comparison tab.
 *
 * RETURNS:
 *    The new folder comparison or NULL on error.
 *
 * SEE ALSO:
 *    MainWindow::OpenFileDiff()
 ******************************************************************************/
DirDiff *MainWindow::OpenDirDiff(const std::vector<std::string> &Paths)
{
    DirDiff *DD;

    if(Paths.empty() || Paths.size()>3)
        return NULL;
    DD=new DirDiff(this,Paths.size());
    if(!DD->Init())
    {
        delete DD;
        return NULL;
    }
    AddDoc(DD);
    DD->SetFolders(Paths);
    UpdateTabLabel(DD);
    return DD;
}

/*******************************************************************************
 * NAME:
 *    MainWindow::OpenPatchDiff
 *
 * SYNOPSIS:
 *    DirDiff *MainWindow::OpenPatchDiff(const std::string &Folder,
 *          const std::string &PatchFile);
 *
 * PARAMETERS:
 *    Folder [I] -- The folder with the existing files
 *    PatchFile [I] -- The .patch file
 *
 * FUNCTION:
 *    Opens a new folder comparison tab with the existing folder on the left
 *    and what it would look like with the patch applied on the right.  The
 *    right side is a virtual folder, nothing is written to the disk.
 *
 *    If the patch can't be used at all the user is told.
 *
 * RETURNS:
 *    The new folder comparison or NULL on error.
 *
 * SEE ALSO:
 *    MainWindow::OpenDirDiff(), VFS.h
 ******************************************************************************/
DirDiff *MainWindow::OpenPatchDiff(const std::string &Folder,
        const std::string &PatchFile)
{
    std::vector<struct PatchEntry> Entries;
    std::vector<std::string> Problems;
    std::vector<std::string> Paths;
    struct TextFileInfo Info;
    std::string Data;
    std::string Text;
    std::string Error;
    t_VFSHold Patched;
    DirDiff *DD;

    if(!OS_ReadWholeFile(PatchFile,Data))
    {
        UIMsgBox(e_UIMsgBox_Error,"Could not open patch",
                ("Couldn't read "+OS_ToNativePath(PatchFile)+":\n"+
                OS_GetLastErrorString()).c_str());
        return NULL;
    }

    /* Redirecting to a file in PowerShell makes a UTF-16 file.  Don't do this
       with other files, it would change the line endings. */
    if(LoadTextFile(PatchFile,Text,Info,Error) &&
            (Info.Encoding==e_TextEnc_UTF16LE ||
            Info.Encoding==e_TextEnc_UTF16BE))
    {
        Data=Text;
    }

    if(!ParsePatch(Data,Entries,Problems))
    {
        Error=OS_ToNativePath(PatchFile)+" doesn't have any changes that can "
                "be shown.";
        if(Problems.empty())
            Error+="  It may not be a patch file.";
        else
            Error+="\n\n"+Problems[0];
        UIMsgBox(e_UIMsgBox_Error,"Could not open patch",Error.c_str());
        return NULL;
    }

    Patched=VFS_NewFolder(Folder,OS_BaseName(PatchFile));
    VFS_ApplyPatch(Patched,Entries,Problems);

    DD=new DirDiff(this,2);
    if(!DD->Init())
    {
        delete DD;
        return NULL;
    }
    AddDoc(DD);
    DD->SetPatch(Patched,Problems);
    Paths.push_back(Folder);
    Paths.push_back(VFS_GetRoot(Patched));
    DD->SetFolders(Paths);
    UpdateTabLabel(DD);
    return DD;
}

/*******************************************************************************
 * NAME:
 *    MainWindow::OpenVCView
 *
 * SYNOPSIS:
 *    VCView *MainWindow::OpenVCView(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The folder to show
 *
 * FUNCTION:
 *    Opens a new version control tab.
 *
 * RETURNS:
 *    The new view or NULL on error.
 *
 * SEE ALSO:
 *    MainWindow::OpenFileDiff()
 ******************************************************************************/
VCView *MainWindow::OpenVCView(const std::string &Path)
{
    VCView *VC;

    VC=new VCView(this);
    if(!VC->Init())
    {
        delete VC;
        return NULL;
    }
    AddDoc(VC);
    VC->SetLocation(Path);
    UpdateTabLabel(VC);
    return VC;
}

/*******************************************************************************
 * NAME:
 *    MainWindow::OpenPaths
 *
 * SYNOPSIS:
 *    bool MainWindow::OpenPaths(const std::vector<std::string> &Paths);
 *
 * PARAMETERS:
 *    Paths [I] -- The paths given by the user (command line / drop)
 *
 * FUNCTION:
 *    Works out what kind of comparison to open for some paths:
 *        1 folder -- Version control view
 *        1 file -- Version control comparison (if in a repo) or a single
 *                  file view
 *        2-3 folders -- Folder comparison
 *        2-3 files -- File comparison (a folder mixed with files uses the
 *                     file of the same name in that folder)
 *
 * RETURNS:
 *    true -- A comparison was opened
 *    false -- There was an error
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool MainWindow::OpenPaths(const std::vector<std::string> &Paths)
{
    std::vector<std::string> Fixed;
    std::vector<std::string> VCNames;
    OSStatInfo Info;
    std::string FileName;
    unsigned int r;
    int Dirs;
    VCBase *VC;
    VCView *View;

    if(Paths.empty() || Paths.size()>3)
        return false;

    Dirs=0;
    for(r=0;r<Paths.size();r++)
    {
        if(OS_Stat(Paths[r],Info) && Info.IsDir)
            Dirs++;
        else if(FileName.empty())
            FileName=DirCmp_BaseName(Paths[r]);
    }

    if(Paths.size()==1)
    {
        if(Dirs==1)
            return OpenVCView(Paths[0])!=NULL;
        VC=VC_FindForLocation(Paths[0],VCNames);
        if(VC!=NULL)
        {
            delete VC;
            View=OpenVCView(DirCmp_DirName(VC_NormPath(Paths[0])));
            if(View!=NULL)
            {
                View->RunDiff(VC_NormPath(Paths[0]));
                return true;
            }
        }
        return OpenFileDiff(Paths,NULL)!=NULL;
    }

    if(Dirs==(int)Paths.size())
        return OpenDirDiff(Paths)!=NULL;

    for(r=0;r<Paths.size();r++)
    {
        if(OS_Stat(Paths[r],Info) && Info.IsDir)
            Fixed.push_back(DirCmp_JoinPath(Paths[r],FileName));
        else
            Fixed.push_back(Paths[r]);
    }
    return OpenFileDiff(Fixed,NULL)!=NULL;
}

/*******************************************************************************
 * NAME:
 *    MainWindow::NewComparison
 *
 * SYNOPSIS:
 *    void MainWindow::NewComparison(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Asks the user what to compare and opens it.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void MainWindow::NewComparison(void)
{
    struct NewDiffRequest Req;
    std::vector<std::string> Paths;
    std::string *FileDirs[3];
    std::string *FolderDirs[3];
    bool Accepted;
    bool Changed;
    int Count;
    int r;

    FileDirs[0]=&g_Session.NewDiffFileDir0;
    FileDirs[1]=&g_Session.NewDiffFileDir1;
    FileDirs[2]=&g_Session.NewDiffFileDir2;
    FolderDirs[0]=&g_Session.NewDiffFolderDir0;
    FolderDirs[1]=&g_Session.NewDiffFolderDir1;
    FolderDirs[2]=&g_Session.NewDiffFolderDir2;

    Req.Type=e_NewDiff_File;
    Req.ThreeWay=false;
    for(r=0;r<3;r++)
    {
        Req.LastFileDirs[r]=*FileDirs[r];
        Req.LastFolderDirs[r]=*FolderDirs[r];
    }
    Req.LastVCDir=g_Session.NewDiffVCDir;
    Req.LastPatchFolderDir=g_Session.NewDiffPatchFolderDir;
    Req.LastPatchFileDir=g_Session.NewDiffPatchFileDir;

    Accepted=RunNewDiffDialog(UIWin,Req);

    /* Remember where the "..." buttons were last used (even if the user
       cancelled) */
    Changed=false;
    for(r=0;r<3;r++)
    {
        if(*FileDirs[r]!=Req.LastFileDirs[r] ||
                *FolderDirs[r]!=Req.LastFolderDirs[r])
        {
            Changed=true;
        }
        *FileDirs[r]=Req.LastFileDirs[r];
        *FolderDirs[r]=Req.LastFolderDirs[r];
    }
    if(g_Session.NewDiffVCDir!=Req.LastVCDir ||
            g_Session.NewDiffPatchFolderDir!=Req.LastPatchFolderDir ||
            g_Session.NewDiffPatchFileDir!=Req.LastPatchFileDir)
    {
        Changed=true;
    }
    g_Session.NewDiffVCDir=Req.LastVCDir;
    g_Session.NewDiffPatchFolderDir=Req.LastPatchFolderDir;
    g_Session.NewDiffPatchFileDir=Req.LastPatchFileDir;
    if(Changed)
        SaveSession();

    if(!Accepted)
        return;

    Count=Req.ThreeWay?3:2;
    switch(Req.Type)
    {
        case e_NewDiff_File:
            for(r=0;r<Count;r++)
                Paths.push_back(Req.Paths[r]);
            OpenFileDiff(Paths,NULL);
        break;
        case e_NewDiff_Folder:
            for(r=0;r<Count;r++)
                Paths.push_back(Req.Paths[r]);
            OpenDirDiff(Paths);
        break;
        case e_NewDiff_VC:
            OpenVCView(Req.Paths[0]);
        break;
        case e_NewDiff_Patch:
            OpenPatchDiff(Req.Paths[0],Req.Paths[1]);
        break;
        case e_NewDiffMAX:
        default:
        break;
    }
}

/*******************************************************************************
 * NAME:
 *    MainWindow::GetCurrentDoc
 *
 * SYNOPSIS:
 *    Doc *MainWindow::GetCurrentDoc(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets the document in the current tab.
 *
 * RETURNS:
 *    The current document or NULL if there are no tabs.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
Doc *MainWindow::GetCurrentDoc(void)
{
    return CurrentDoc;
}

/*******************************************************************************
 * NAME:
 *    MainWindow::HandleEvent
 *
 * SYNOPSIS:
 *    bool MainWindow::HandleEvent(const struct UIMWEvent *Event);
 *
 * PARAMETERS:
 *    Event [I] -- The event from the UI
 *
 * FUNCTION:
 *    Handles an event from the UI main window.
 *
 * RETURNS:
 *    For e_UIMWEvent_CloseRequest: true to allow the window to close.
 *    Otherwise true if the event was handled.
 *
 * SEE ALSO:
 *    MW_Event()
 ******************************************************************************/
bool MainWindow::HandleEvent(const struct UIMWEvent *Event)
{
    unsigned int r;
    std::vector<FilterDef> *List;

    if(ShuttingDown)
        return false;

    switch(Event->EventType)
    {
        case e_UIMWEvent_Command:
            if(!HandleGlobalCmd(Event->Info.Cmd.Cmd) && CurrentDoc!=NULL)
                CurrentDoc->HandleCmd(Event->Info.Cmd.Cmd);
            UpdateCmdStates();
        break;
        case e_UIMWEvent_DynMenuToggled:
            if(Event->Info.DynMenu.Menu==e_DynMenu_TextFilters)
                List=&g_Settings.TextFilters;
            else
                List=&g_Settings.FilenameFilters;
            if(Event->Info.DynMenu.Index>=0 &&
                    Event->Info.DynMenu.Index<(int)List->size())
            {
                (*List)[Event->Info.DynMenu.Index].Active=
                        Event->Info.DynMenu.Checked;
                SaveSettings();
                if(Event->Info.DynMenu.Menu==e_DynMenu_TextFilters)
                    ApplySettingsToAll(SETTINGS_CHANGED_TEXT_FILTERS);
                else
                    ApplySettingsToAll(SETTINGS_CHANGED_FOLDER_COMPARE);
            }
        break;
        case e_UIMWEvent_TabChanged:
            CurrentDoc=NULL;
            for(r=0;r<Docs.size();r++)
                if(Docs[r]->GetTabContent()==Event->Info.Tab.Content)
                    CurrentDoc=Docs[r];
            if(CurrentDoc!=NULL)
            {
                CurrentDoc->Activated();
                UIMW_SetTitle(UIWin,(CurrentDoc->GetLabel()+" - "+
                        WIN_TITLE_NAME).c_str());
            }
            else
            {
                UIMW_SetTitle(UIWin,WIN_TITLE_NAME);
            }
            UpdateCmdStates();
        break;
        case e_UIMWEvent_TabCloseRequest:
            for(r=0;r<Docs.size();r++)
            {
                if(Docs[r]->GetTabContent()==Event->Info.Tab.Content)
                {
                    CloseDoc(Docs[r]);
                    break;
                }
            }
        break;
        case e_UIMWEvent_CloseRequest:
            if(!CloseAll())
                return false;
            SaveWindowGeometry();
            return true;
        case e_UIMWEvent_FilesDropped:
            OpenPaths(*Event->Info.Files.Paths);
        break;
        case e_UIMWEventMAX:
        default:
            return false;
    }
    return true;
}

/*******************************************************************************
 * NAME:
 *    MainWindow::HandleGlobalCmd
 *
 * SYNOPSIS:
 *    bool MainWindow::HandleGlobalCmd(e_CmdType Cmd);
 *
 * PARAMETERS:
 *    Cmd [I] -- The command
 *
 * FUNCTION:
 *    Handles the commands that don't depend on the current document.
 *
 * RETURNS:
 *    true -- The command was handled
 *    false -- The command should be passed to the current document
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool MainWindow::HandleGlobalCmd(e_CmdType Cmd)
{
    switch(Cmd)
    {
        case e_Cmd_NewComparison:
            NewComparison();
        break;
        case e_Cmd_Quit:
            if(CloseAll())
            {
                SaveWindowGeometry();
                UIQuitApplication();
            }
        break;
        case e_Cmd_CloseTab:
            if(CurrentDoc!=NULL)
                CloseDoc(CurrentDoc);
        break;
        case e_Cmd_Preferences:
            DoPreferences(e_UIPRD_Page_Editor);
        break;
        case e_Cmd_ShowToolbar:
            ShowToolbar=!ShowToolbar;
            UIMW_ShowToolbar(UIWin,ShowToolbar);
        break;
        case e_Cmd_ShowStatusbar:
            ShowStatusbar=!ShowStatusbar;
            UIMW_ShowStatusbar(UIWin,ShowStatusbar);
        break;
        case e_Cmd_Fullscreen:
            Fullscreen=!Fullscreen;
            UIMW_SetFullscreen(UIWin,Fullscreen);
        break;
        case e_Cmd_ShowOverviewMap:
            g_Settings.ShowOverviewMap=!g_Settings.ShowOverviewMap;
            SaveSettings();
            ApplySettingsToAll(SETTINGS_CHANGED_DISPLAY);
        break;
        case e_Cmd_ShowLineNumbers:
            g_Settings.ShowLineNumbers=!g_Settings.ShowLineNumbers;
            SaveSettings();
            ApplySettingsToAll(SETTINGS_CHANGED_DISPLAY);
        break;
        case e_Cmd_ShowWhitespace:
            g_Settings.ShowWhitespace=!g_Settings.ShowWhitespace;
            SaveSettings();
            ApplySettingsToAll(SETTINGS_CHANGED_DISPLAY);
        break;
        case e_Cmd_HighlightCurrentLine:
            g_Settings.HighlightCurrentLine=!g_Settings.HighlightCurrentLine;
            SaveSettings();
            ApplySettingsToAll(SETTINGS_CHANGED_DISPLAY);
        break;
        case e_Cmd_WrapLines:
            g_Settings.WrapLines=!g_Settings.WrapLines;
            SaveSettings();
            ApplySettingsToAll(SETTINGS_CHANGED_DISPLAY);
        break;
        case e_Cmd_LockScrolling:
            LockScrolling=!LockScrolling;
        break;
        case e_Cmd_PrevTab:
            UIMW_SwitchTab(UIWin,-1);
        break;
        case e_Cmd_NextTab:
            UIMW_SwitchTab(UIWin,1);
        break;
        case e_Cmd_NewVersionCheck:
            RunNewVersionCheckDialog(UIWin,false);
        break;
        case e_Cmd_About:
            UIShowAboutDialog(UIWin,m_AboutText);
        break;
        default:
            return false;
    }
    return true;
}

/*******************************************************************************
 * NAME:
 *    MainWindow::DoPreferences
 *
 * SYNOPSIS:
 *    void MainWindow::DoPreferences(e_UIPRD_PageType Page);
 *
 * PARAMETERS:
 *    Page [I] -- The page to open the dialog to
 *
 * FUNCTION:
 *    Shows the preferences dialog and applies the changes.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void MainWindow::DoPreferences(e_UIPRD_PageType Page)
{
    struct Settings NewSettings;
    unsigned int What;

    NewSettings=g_Settings;
    if(!RunPrefsDialog(UIWin,NewSettings,Page))
        return;
    What=SettingsDifferences(g_Settings,NewSettings);
    g_Settings=NewSettings;
    SaveSettings();
    NewVersionCheck_ApplySettings();
    if(What!=0)
        ApplySettingsToAll(What);
}

/*******************************************************************************
 * NAME:
 *    MainWindow::ApplySettingsToAll
 *
 * SYNOPSIS:
 *    void MainWindow::ApplySettingsToAll(unsigned int What);
 *
 * PARAMETERS:
 *    What [I] -- What kind of settings changed (SETTINGS_CHANGED_xxx bits)
 *
 * FUNCTION:
 *    Tells all documents that the settings changed.  Each document only
 *    redoes the work needed for what changed (a display change doesn't
 *    rescan folders or compare files again).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void MainWindow::ApplySettingsToAll(unsigned int What)
{
    unsigned int r;

    /* The cache of folder compare results depends on how things compare */
    if(What&(SETTINGS_CHANGED_FILE_COMPARE|SETTINGS_CHANGED_TEXT_FILTERS|
            SETTINGS_CHANGED_FOLDER_COMPARE))
    {
        DirCmp_ClearCache();
    }
    if(What&(SETTINGS_CHANGED_TEXT_FILTERS|SETTINGS_CHANGED_FOLDER_COMPARE))
        RebuildFilterMenus();
    for(r=0;r<Docs.size();r++)
        Docs[r]->SettingsChanged(What);
    UpdateCmdStates();
}

/*******************************************************************************
 * NAME:
 *    MainWindow::RebuildFilterMenus
 *
 * SYNOPSIS:
 *    void MainWindow::RebuildFilterMenus(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Fills in the text filter and file filter menus from the settings.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void MainWindow::RebuildFilterMenus(void)
{
    std::vector<struct UIDynMenuItem> Items;
    struct UIDynMenuItem Item;
    unsigned int r;

    for(r=0;r<g_Settings.TextFilters.size();r++)
    {
        Item.Label=g_Settings.TextFilters[r].Label;
        Item.Checked=g_Settings.TextFilters[r].Active;
        Item.Enabled=CheckFilterPattern(g_Settings.TextFilters[r].Pattern,
                e_FilterKind_Regex);
        Items.push_back(Item);
    }
    UIMW_SetDynMenu(UIWin,e_DynMenu_TextFilters,Items);

    Items.clear();
    for(r=0;r<g_Settings.FilenameFilters.size();r++)
    {
        Item.Label=g_Settings.FilenameFilters[r].Label;
        Item.Checked=g_Settings.FilenameFilters[r].Active;
        Item.Enabled=CheckFilterPattern(
                g_Settings.FilenameFilters[r].Pattern,e_FilterKind_Shell);
        Items.push_back(Item);
    }
    UIMW_SetDynMenu(UIWin,e_DynMenu_FileFilters,Items);
}

/*******************************************************************************
 * NAME:
 *    MainWindow::UpdateCmdStates
 *
 * SYNOPSIS:
 *    void MainWindow::UpdateCmdStates(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Updates the enabled / checked state of all the commands.  Document
 *    commands are turned off and then the current document turns on the
 *    ones it supports.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    Doc::UpdateCmdStates()
 ******************************************************************************/
void MainWindow::UpdateCmdStates(void)
{
    int c;
    unsigned int r;
    bool Global;

    for(c=0;c<e_CmdMAX;c++)
    {
        Global=false;
        for(r=0;r<sizeof(m_GlobalCmds)/sizeof(m_GlobalCmds[0]);r++)
            if(m_GlobalCmds[r]==c)
                Global=true;
        UIMW_EnableCmd(UIWin,(e_CmdType)c,Global);
    }

    UIMW_EnableCmd(UIWin,e_Cmd_CloseTab,!Docs.empty());
    UIMW_EnableCmd(UIWin,e_Cmd_PrevTab,Docs.size()>1);
    UIMW_EnableCmd(UIWin,e_Cmd_NextTab,Docs.size()>1);

    UIMW_CheckCmd(UIWin,e_Cmd_ShowToolbar,ShowToolbar);
    UIMW_CheckCmd(UIWin,e_Cmd_ShowStatusbar,ShowStatusbar);
    UIMW_CheckCmd(UIWin,e_Cmd_Fullscreen,Fullscreen);
    UIMW_CheckCmd(UIWin,e_Cmd_ShowOverviewMap,g_Settings.ShowOverviewMap);
    UIMW_CheckCmd(UIWin,e_Cmd_ShowLineNumbers,g_Settings.ShowLineNumbers);
    UIMW_CheckCmd(UIWin,e_Cmd_ShowWhitespace,g_Settings.ShowWhitespace);
    UIMW_CheckCmd(UIWin,e_Cmd_HighlightCurrentLine,
            g_Settings.HighlightCurrentLine);
    UIMW_CheckCmd(UIWin,e_Cmd_WrapLines,g_Settings.WrapLines);
    UIMW_CheckCmd(UIWin,e_Cmd_LockScrolling,LockScrolling);
    UIMW_CheckCmd(UIWin,e_Cmd_IgnoreBlankLines,g_Settings.IgnoreBlankLines);
    UIMW_CheckCmd(UIWin,e_Cmd_FolderShowSame,g_Settings.FolderShowSame);
    UIMW_CheckCmd(UIWin,e_Cmd_FolderShowNew,g_Settings.FolderShowNew);
    UIMW_CheckCmd(UIWin,e_Cmd_FolderShowNewLeft,
            g_Settings.FolderShowNewLeft);
    UIMW_CheckCmd(UIWin,e_Cmd_FolderShowNewMiddle,
            g_Settings.FolderShowNewMiddle);
    UIMW_CheckCmd(UIWin,e_Cmd_FolderShowNewRight,
            g_Settings.FolderShowNewRight);
    UIMW_CheckCmd(UIWin,e_Cmd_FolderShowModified,
            g_Settings.FolderShowModified);
    UIMW_CheckCmd(UIWin,e_Cmd_FolderIgnoreCase,g_Settings.FolderIgnoreCase);
    UIMW_CheckCmd(UIWin,e_Cmd_VCShowModified,g_Settings.VCShowModified);
    UIMW_CheckCmd(UIWin,e_Cmd_VCShowNormal,g_Settings.VCShowNormal);
    UIMW_CheckCmd(UIWin,e_Cmd_VCShowUnversioned,
            g_Settings.VCShowUnversioned);
    UIMW_CheckCmd(UIWin,e_Cmd_VCShowIgnored,g_Settings.VCShowIgnored);
    UIMW_CheckCmd(UIWin,e_Cmd_VCFlatten,g_Settings.VCShowFlatten);
    UIMW_CheckCmd(UIWin,e_Cmd_VCConsole,g_Settings.VCConsoleVisible);

    if(CurrentDoc!=NULL)
    {
        CurrentDoc->UpdateCmdStates();
        UIMW_EnableCmd(UIWin,e_Cmd_Stop,CurrentDoc->IsBusy());
    }
}

/*******************************************************************************
 * NAME:
 *    MainWindow::UpdateTabLabel
 *
 * SYNOPSIS:
 *    void MainWindow::UpdateTabLabel(Doc *D);
 *
 * PARAMETERS:
 *    D [I] -- The document whose label changed
 *
 * FUNCTION:
 *    Updates a document's tab label (and the window title if it is the
 *    current document).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void MainWindow::UpdateTabLabel(Doc *D)
{
    UIMW_SetTabLabel(UIWin,D->GetTabContent(),D->GetLabel().c_str(),
            D->GetToolTip().c_str());
    if(D==CurrentDoc)
    {
        UIMW_SetTitle(UIWin,(D->GetLabel()+" - "+WIN_TITLE_NAME).c_str());
    }
}

/*******************************************************************************
 * NAME:
 *    MainWindow::SetStatus
 *
 * SYNOPSIS:
 *    void MainWindow::SetStatus(const std::string &Text);
 *
 * PARAMETERS:
 *    Text [I] -- The text to show
 *
 * FUNCTION:
 *    Shows text in the status bar.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void MainWindow::SetStatus(const std::string &Text)
{
    UIMW_SetStatusText(UIWin,Text.c_str());
}

/*******************************************************************************
 * NAME:
 *    MainWindow::NotifyFileChanged
 *
 * SYNOPSIS:
 *    void MainWindow::NotifyFileChanged(const std::string &Path,
 *          Doc *Source);
 *
 * PARAMETERS:
 *    Path [I] -- The file that was saved
 *    Source [I] -- The document that saved it
 *
 * FUNCTION:
 *    Tells the other documents that a file changed so they can update.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    Doc::FileChanged()
 ******************************************************************************/
void MainWindow::NotifyFileChanged(const std::string &Path,Doc *Source)
{
    unsigned int r;

    for(r=0;r<Docs.size();r++)
        if(Docs[r]!=Source)
            Docs[r]->FileChanged(Path);
}

/*******************************************************************************
 * NAME:
 *    MainWindow::CloseDoc
 *
 * SYNOPSIS:
 *    void MainWindow::CloseDoc(Doc *D);
 *
 * PARAMETERS:
 *    D [I] -- The document to close
 *
 * FUNCTION:
 *    Closes a document (after asking it if it is OK to close).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    MainWindow::CloseAll()
 ******************************************************************************/
void MainWindow::CloseDoc(Doc *D)
{
    std::vector<Doc *>::iterator i;

    if(!D->RequestClose())
        return;
    i=std::find(Docs.begin(),Docs.end(),D);
    if(i==Docs.end())
        return;
    Docs.erase(i);
    if(CurrentDoc==D)
        CurrentDoc=NULL;
    UIMW_RemoveTab(UIWin,D->GetTabContent());
    delete D;
    if(CurrentDoc==NULL && !Docs.empty())
    {
        CurrentDoc=GetCurrentDoc();
        if(CurrentDoc==NULL)
        {
            t_UITabContent *Cur=UIMW_GetCurrentTab(UIWin);
            for(Doc *Other : Docs)
                if(Other->GetTabContent()==Cur)
                    CurrentDoc=Other;
        }
    }
    if(Docs.empty())
        UIMW_SetTitle(UIWin,WIN_TITLE_NAME);
    UpdateCmdStates();
}

/*******************************************************************************
 * NAME:
 *    MainWindow::CloseAll
 *
 * SYNOPSIS:
 *    bool MainWindow::CloseAll(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Asks every document if it can close (giving the user a chance to
 *    save).
 *
 * RETURNS:
 *    true -- All documents can close
 *    false -- The user cancelled
 *
 * SEE ALSO:
 *    MainWindow::CloseDoc()
 ******************************************************************************/
bool MainWindow::CloseAll(void)
{
    unsigned int r;
    int Pass;

    /* Do the folder comparisons last.  Saving a file from a patch only saves
       it to memory, so the folder needs to see that it isn't on the disk. */
    for(Pass=0;Pass<2;Pass++)
    {
        for(r=0;r<Docs.size();r++)
        {
            if((Docs[r]->GetDocType()==e_DocType_DirDiff)!=(Pass==1))
                continue;
            UIMW_SetCurrentTab(UIWin,Docs[r]->GetTabContent());
            if(!Docs[r]->RequestClose())
                return false;
        }
    }
    return true;
}

/*******************************************************************************
 * NAME:
 *    MainWindow::SaveWindowGeometry
 *
 * SYNOPSIS:
 *    void MainWindow::SaveWindowGeometry(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Saves the window's size in the settings.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void MainWindow::SaveWindowGeometry(void)
{
    UIMW_GetGeometry(UIWin,g_Settings.WindowWidth,g_Settings.WindowHeight,
            g_Settings.WindowMaximized);
    SaveSettings();
}
