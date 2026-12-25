/*******************************************************************************
 * FILENAME:
 *    VCView.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the version control document.  It is a port of the non
 *    GUI parts of Meld's vcview.py.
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
#include "App/VCView.h"
#include "App/Dialogs/Dialog_Commit.h"
#include "App/FileDiff.h"
#include "DirCompare/DirCompare.h"
#include "OS/OSFile.h"
#include "Settings/Settings.h"
#include "UI/UISystem.h"
#include <algorithm>
#include <filesystem>
#include <functional>
#include <set>

/*** DEFINES                  ***/
/* Message bar IDs */
#define MSG_NO_VC                   1

/* How many old commit messages to remember */
#define MAX_COMMIT_HISTORY          10

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/

/*** VARIABLE DEFINITIONS     ***/
static std::vector<std::string> m_CommitHistory;

/*******************************************************************************
 * NAME:
 *    VCV_Event
 *
 * SYNOPSIS:
 *    bool VCV_Event(const struct UIVCVEvent *Event);
 *
 * PARAMETERS:
 *    Event [I] -- The event from the UI
 *
 * FUNCTION:
 *    Handles events from the UI's version control views.  The event is
 *    passed to the VCView object whose pointer is in 'Event->ID'.
 *
 * RETURNS:
 *    true -- The event was handled
 *    false -- The event was not handled
 *
 * SEE ALSO:
 *    VCView::HandleEvent()
 ******************************************************************************/
bool VCV_Event(const struct UIVCVEvent *Event)
{
    VCView *VCV;

    VCV=(VCView *)Event->ID;
    if(VCV==NULL)
        return false;
    return VCV->HandleEvent(Event);
}

/*******************************************************************************
 * NAME:
 *    VCView::VCView
 *
 * SYNOPSIS:
 *    VCView::VCView(MainWindow *Owner);
 *    VCView::~VCView();
 *
 * PARAMETERS:
 *    Owner [I] -- The main window
 *
 * FUNCTION:
 *    Constructor / destructor.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    VCView::Init()
 ******************************************************************************/
VCView::VCView(MainWindow *Owner) : Doc(Owner)
{
    View=NULL;
    VC=NULL;
}

VCView::~VCView()
{
    ClearNodes();
    if(View!=NULL)
        UIVCV_Free(View);
    delete VC;
}

/*******************************************************************************
 * NAME:
 *    VCView::Init
 *
 * SYNOPSIS:
 *    bool VCView::Init(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Makes the UI view.
 *
 * RETURNS:
 *    true -- The view was made
 *    false -- There was an error
 *
 * SEE ALSO:
 *    VCView::SetLocation()
 ******************************************************************************/
bool VCView::Init(void)
{
    View=UIVCV_Alloc(MW->GetUIWindow(),(uintptr_t)this);
    if(View==NULL)
        return false;
    UIVCV_ShowConsole(View,g_Settings.VCConsoleVisible);
    return true;
}

/*******************************************************************************
 * NAME:
 *    VCView::GetTabContent
 *
 * SYNOPSIS:
 *    t_UITabContent *VCView::GetTabContent(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets the UI content to put in the tab.
 *
 * RETURNS:
 *    The tab content.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
t_UITabContent *VCView::GetTabContent(void)
{
    return UIVCV_GetTabContent(View);
}

/*******************************************************************************
 * NAME:
 *    VCView::GetLabel
 *
 * SYNOPSIS:
 *    std::string VCView::GetLabel(void);
 *    std::string VCView::GetToolTip(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets the tab label / tool tip.
 *
 * RETURNS:
 *    The label / tool tip.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
std::string VCView::GetLabel(void)
{
    std::string Ret;

    Ret=DirCmp_BaseName(Location);
    if(VC!=NULL)
        Ret+=" ("+std::string(VC->GetName())+")";
    return Ret;
}

std::string VCView::GetToolTip(void)
{
    return OS_ToNativePath(Location);
}

/*******************************************************************************
 * NAME:
 *    VCView::SetLocation
 *
 * SYNOPSIS:
 *    void VCView::SetLocation(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The folder (or a file in the folder) to show
 *
 * FUNCTION:
 *    Finds the version control system for a folder and shows its files.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    VCView::Refresh()
 ******************************************************************************/
void VCView::SetLocation(const std::string &Path)
{
    struct UIMessage Msg;
    OSStatInfo Info;
    unsigned int r;
    int Current;

    Location=VC_NormPath(Path);
    if(!(OS_Stat(Location,Info) && Info.IsDir))
        Location=DirCmp_DirName(Location);

    delete VC;
    VC=VC_FindForLocation(Location,VCNames);
    UIVCV_SetLocation(View,OS_ToNativePath(Location).c_str());
    Current=-1;
    for(r=0;r<VCNames.size();r++)
        if(VC!=NULL && VCNames[r]==VC->GetName())
            Current=r;
    UIVCV_SetVCList(View,VCNames,Current);
    LabelChanged();

    if(VC==NULL)
    {
        ClearNodes();
        Msg.MsgID=MSG_NO_VC;
        Msg.Level=e_UIMsgLevel_Warning;
        Msg.Primary="No valid version control system found in this folder";
        Msg.Secondary=OS_ToNativePath(Location);
        UIVCV_ShowMessage(View,Msg);
        CmdStatesChanged();
        return;
    }
    UIVCV_ClearMessage(View,MSG_NO_VC);
    Refresh();
}

/*******************************************************************************
 * NAME:
 *    VCView::UseVC
 *
 * SYNOPSIS:
 *    void VCView::UseVC(const std::string &Name);
 *
 * PARAMETERS:
 *    Name [I] -- The version control system to use
 *
 * FUNCTION:
 *    Switches to a different version control system (when a folder is in
 *    more than one).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void VCView::UseVC(const std::string &Name)
{
    VCBase *New;

    New=VC_NewByName(Name);
    if(New==NULL)
        return;
    if(!New->Init(Location))
    {
        delete New;
        return;
    }
    delete VC;
    VC=New;
    LabelChanged();
    Refresh();
}

/*******************************************************************************
 * NAME:
 *    VCView::ClearNodes
 *
 * SYNOPSIS:
 *    void VCView::ClearNodes(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Removes all the rows.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void VCView::ClearNodes(void)
{
    unsigned int r;

    if(View!=NULL)
        UIVCV_ClearRows(View);
    for(r=0;r<Nodes.size();r++)
        delete Nodes[r];
    Nodes.clear();
}

/*******************************************************************************
 * NAME:
 *    VCView::Refresh
 *
 * SYNOPSIS:
 *    void VCView::Refresh(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets the state of all files again and shows them.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    VCView::Populate()
 ******************************************************************************/
void VCView::Refresh(void)
{
    if(VC==NULL)
        return;
    MW->SetStatus("Scanning repository...");
    UIMW_SetBusy(MW->GetUIWindow(),true);
    VC->RefreshState("");
    Populate();
    UIMW_SetBusy(MW->GetUIWindow(),false);
    MW->SetStatus("");
}

/*******************************************************************************
 * NAME:
 *    VCView::PassesFilters
 *
 * SYNOPSIS:
 *    bool VCView::PassesFilters(const VCEntry &Entry);
 *
 * PARAMETERS:
 *    Entry [I] -- The entry to check
 *
 * FUNCTION:
 *    Checks if an entry should be shown with the current status filters.
 *
 * RETURNS:
 *    true -- Show it
 *    false -- Hide it
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool VCView::PassesFilters(const VCEntry &Entry)
{
    if(g_Settings.VCShowModified && VC_IsModified(Entry))
        return true;
    if(g_Settings.VCShowNormal && VC_IsNormal(Entry))
        return true;
    if(g_Settings.VCShowUnversioned && VC_IsNonVC(Entry))
        return true;
    if(g_Settings.VCShowIgnored && VC_IsIgnored(Entry))
        return true;
    return false;
}

/*******************************************************************************
 * NAME:
 *    VCView::AddNodeRow
 *
 * SYNOPSIS:
 *    t_UIVCVRow *VCView::AddNodeRow(t_UIVCVRow *Parent,
 *          const VCEntry &Entry,bool Placeholder,const std::string &Root);
 *
 * PARAMETERS:
 *    Parent [I] -- The parent row (NULL for a top level row)
 *    Entry [I] -- The entry to show
 *    Placeholder [I] -- This is an "(Empty)" / error row
 *    Root [I] -- The root folder (used to show the location column)
 *
 * FUNCTION:
 *    Adds a row for an entry.
 *
 * RETURNS:
 *    The new row.
 *
 * SEE ALSO:
 *    VCView::Populate()
 ******************************************************************************/
t_UIVCVRow *VCView::AddNodeRow(t_UIVCVRow *Parent,const VCEntry &Entry,
        bool Placeholder,const std::string &Root)
{
    struct UIVCVRowInfo Info;
    t_UIVCVRow *Row;
    VCNode *Node;
    std::string Dir;

    Node=new VCNode;
    Node->Entry=Entry;
    Node->Placeholder=Placeholder;
    Nodes.push_back(Node);

    Row=UIVCV_AddRow(View,Parent,(uintptr_t)Node);
    Node->Row=Row;
    Info.Name=OS_ToNativePath(Entry.Name);  // The root's name is its path
    Info.State=Entry.State;
    Info.IsDir=Entry.IsDir;
    Info.IsPlaceholder=Placeholder;
    Info.Status=Placeholder?"":VC_StateName(Entry.State);
    Info.Extra=Entry.Options;
    Info.Location="";
    if(!Placeholder && Parent!=NULL)
    {
        /* Renamed files have their old and new paths in 'Options' (the root
           has a message about commits instead) */
        Info.Extra=OS_ToNativePath(Entry.Options);
        Dir=DirCmp_DirName(Entry.Path);
        if(Dir!=Root && Dir.size()>Root.size())
            Info.Location=OS_ToNativePath(Dir.substr(Root.size()+1));
    }
    UIVCV_SetRow(View,Row,Info);
    return Row;
}

/*******************************************************************************
 * NAME:
 *    VCView::Populate
 *
 * SYNOPSIS:
 *    void VCView::Populate(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Fills in the tree from the cached version control state.  In
 *    "flatten" mode all files are shown under the root.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    VCView::Refresh()
 ******************************************************************************/
void VCView::Populate(void)
{
    VCEntry RootEntry;
    t_UIVCVRow *RootRow;
    std::set<std::pair<uint64_t,uint64_t> > Followed;
    bool Flatten;
    std::string Root;

    ClearNodes();
    if(VC==NULL)
        return;

    Root=VC->Location;
    Flatten=g_Settings.VCShowFlatten;
    RootEntry=VC->GetEntry(Root);
    RootEntry.Name=Root;
    RootEntry.State=e_FileState_Normal;
    RootEntry.IsDir=true;
    RootEntry.Options=VC->GetCommitsToPushSummary();
    RootRow=AddNodeRow(NULL,RootEntry,false,Root);

    std::function<void(t_UIVCVRow *,const std::string &)> Walk;
    Walk=[&](t_UIVCVRow *Parent,const std::string &Dir)
    {
        std::vector<VCEntry> Entries;
        std::vector<VCEntry> All;
        OSStatInfo Info;
        VCEntry Empty;
        t_UIVCVRow *Child;
        unsigned int r;
        bool AnyChanged;

        All=VC->GetEntries(Dir);
        for(r=0;r<All.size();r++)
            if(PassesFilters(All[r]))
                Entries.push_back(All[r]);
        std::stable_sort(Entries.begin(),Entries.end(),[](const VCEntry &a,
                const VCEntry &b){return a.Name<b.Name;});
        std::stable_sort(Entries.begin(),Entries.end(),[](const VCEntry &a,
                const VCEntry &b){return a.IsDir && !b.IsDir;});

        AnyChanged=false;
        for(r=0;r<Entries.size();r++)
        {
            const VCEntry &E=Entries[r];
            if(E.State!=e_FileState_Normal)
                AnyChanged=true;
            if(E.IsDir && E.State!=e_FileState_Removed &&
                    E.State!=e_FileState_Missing)
            {
                if(OS_LStat(E.Path,Info) && Info.IsLink)
                {
                    if(Followed.count(std::make_pair(Info.Dev,Info.Inode)))
                        continue;
                    Followed.insert(std::make_pair(Info.Dev,Info.Inode));
                }
                if(Flatten)
                {
                    if(E.State!=e_FileState_Ignored)
                    {
                        if(E.State!=e_FileState_Normal)
                            AddNodeRow(RootRow,E,false,Root);
                        Walk(RootRow,E.Path);
                    }
                    continue;
                }
            }
            Child=AddNodeRow(Parent,E,false,Root);
            if(E.IsDir && E.State!=e_FileState_Ignored && !Flatten)
                Walk(Child,E.Path);
        }

        if(!Flatten)
        {
            if(Entries.empty())
            {
                Empty.Name="(Empty)";
                Empty.State=e_FileState_Empty;
                Empty.IsDir=false;
                AddNodeRow(Parent,Empty,true,Root);
            }
            else if(AnyChanged)
            {
                UIVCV_ExpandRow(View,Parent,true);
            }
        }
    };
    Walk(RootRow,Root);

    UIVCV_ExpandRow(View,RootRow,true);
    UIVCV_SetCurrentRow(View,RootRow);
    CmdStatesChanged();
}

/*******************************************************************************
 * NAME:
 *    VCView::SelectedNodes
 *
 * SYNOPSIS:
 *    std::vector<VCView::VCNode *> VCView::SelectedNodes(void);
 *    std::vector<std::string> VCView::SelectedPaths(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets the selected rows / their paths (placeholder rows are skipped).
 *
 * RETURNS:
 *    The list.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
std::vector<VCView::VCNode *> VCView::SelectedNodes(void)
{
    std::vector<uintptr_t> IDs;
    std::vector<VCNode *> Ret;
    unsigned int r;
    VCNode *Node;

    IDs=UIVCV_GetSelectedRows(View);
    for(r=0;r<IDs.size();r++)
    {
        Node=(VCNode *)IDs[r];
        if(std::find(Nodes.begin(),Nodes.end(),Node)==Nodes.end())
            continue;
        if(Node->Placeholder)
            continue;
        Ret.push_back(Node);
    }
    return Ret;
}

std::vector<std::string> VCView::SelectedPaths(void)
{
    std::vector<VCNode *> Sel;
    std::vector<std::string> Ret;
    unsigned int r;

    Sel=SelectedNodes();
    for(r=0;r<Sel.size();r++)
        Ret.push_back(Sel[r]->Entry.Path);
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    VCView::RunDiff
 *
 * SYNOPSIS:
 *    void VCView::RunDiff(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The working copy file to compare
 *
 * FUNCTION:
 *    Opens a file comparison of a file against the repository version.
 *    Conflicted files are opened as a 3 way merge.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void VCView::RunDiff(const std::string &Path)
{
    struct FileDiffOptions Opts;
    std::vector<std::string> Paths;
    std::string Base;
    std::string Repo;
    std::string Error;
    std::string Out;
    std::string LocalLabel;
    std::string RemoteLabel;
    e_VCConflictType Order[3];
    VCEntry Entry;
    OSStatInfo Info;
    bool IsTemp;
    bool OK;
    int r;

    if(VC==NULL)
        return;
    if(OS_Stat(Path,Info) && Info.IsDir)
        return;

    Base=DirCmp_BaseName(Path);
    Opts.AutoMerge=false;
    Opts.PromptResolve=false;
    Opts.ParentVC=this;

    Entry=VC->GetEntry(Path);
    OK=false;
    if(Entry.State==e_FileState_Conflict)
    {
        LocalLabel=Base+" \xE2\x80\x94 local";
        RemoteLabel=Base+" \xE2\x80\x94 remote";
        if(g_Settings.VCMergeFileOrder==e_MergeOrder_LocalMergeRemote)
        {
            Order[0]=e_VCConflict_Local;
            Order[2]=e_VCConflict_Remote;
            Opts.Labels[0]=LocalLabel;
            Opts.Labels[2]=RemoteLabel;
            Opts.TabLabel=Base+" (local, merge, remote)";
        }
        else
        {
            Order[0]=e_VCConflict_Remote;
            Order[2]=e_VCConflict_Local;
            Opts.Labels[0]=RemoteLabel;
            Opts.Labels[2]=LocalLabel;
            Opts.TabLabel=Base+" (remote, merge, local)";
        }
        Order[1]=e_VCConflict_Merged;
        OK=true;
        for(r=0;r<3 && OK;r++)
        {
            if(!VC->GetPathForConflict(Path,Order[r],Out,IsTemp,Error))
            {
                OK=false;
                break;
            }
            Paths.push_back(Out);
            if(IsTemp)
                Opts.TempFiles.push_back(Out);
        }
        if(OK)
        {
            Opts.MergeOutput=Path;
            Opts.PromptResolve=true;
        }
        else
        {
            Paths.clear();
            Opts.TempFiles.clear();
        }
    }

    if(!OK)
    {
        if(!VC->GetPathForRepoFile(Path,Repo,Error))
        {
            UIMsgBox(e_UIMsgBox_Error,"Could not get the repository file",
                    Error.c_str());
            return;
        }
        Opts.TempFiles.push_back(Repo);
        RemoteLabel=Base+" \xE2\x80\x94 repository";
        if(g_Settings.VCLeftIsLocal)
        {
            Paths.push_back(Path);
            Paths.push_back(Repo);
            Opts.Labels[1]=RemoteLabel;
            Opts.TabLabel=Base+" (working, repository)";
        }
        else
        {
            Paths.push_back(Repo);
            Paths.push_back(Path);
            Opts.Labels[0]=RemoteLabel;
            Opts.TabLabel=Base+" (repository, working)";
        }
    }

    for(r=0;r<(int)Opts.TempFiles.size();r++)
        OS_SetReadOnly(Opts.TempFiles[r]);
    MW->OpenFileDiff(Paths,&Opts);
}

/*******************************************************************************
 * NAME:
 *    VCView::RunCommands
 *
 * SYNOPSIS:
 *    void VCView::RunCommands(const std::vector<VCCommand> &Cmds);
 *
 * PARAMETERS:
 *    Cmds [I] -- The commands to run
 *
 * FUNCTION:
 *    Runs version control commands, showing them and their output in the
 *    console, then refreshes the view.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void VCView::RunCommands(const std::vector<VCCommand> &Cmds)
{
    std::vector<std::string> Args;
    std::vector<std::string> ShownArgs;     // 'Args' as shown to the user
    std::string File;
    std::string Line;
    OSProcessResult Res;
    unsigned int c;
    unsigned int a;
    bool Failed;

    Failed=false;
    UIMW_SetBusy(MW->GetUIWindow(),true);
    for(c=0;c<Cmds.size();c++)
    {
        Args=Cmds[c].Args;
        ShownArgs=Args;
        for(a=0;a<Cmds[c].Files.size();a++)
        {
            File=OS_RelPath(Cmds[c].Files[a],Cmds[c].WorkingDir);
            Args.push_back(File);
            ShownArgs.push_back(OS_ToNativePath(File));
        }
        Line="";
        for(a=0;a<ShownArgs.size();a++)
        {
            if(a>0)
                Line+=" ";
            if(ShownArgs[a].find_first_of(" \t")!=std::string::npos)
                Line+="\""+ShownArgs[a]+"\"";
            else
                Line+=ShownArgs[a];
        }
        UIVCV_AddConsoleText(View,e_UIVCVConsole_Command,
                Line+" (in "+OS_ToNativePath(Cmds[c].WorkingDir)+")\n");
        Res=OS_RunProcess(Args,Cmds[c].WorkingDir);
        if(!Res.Started)
        {
            UIVCV_AddConsoleText(View,e_UIVCVConsole_Error,
                    "Could not run "+Args[0]+"\n");
            Failed=true;
            continue;
        }
        if(!Res.StdOut.empty())
            UIVCV_AddConsoleText(View,e_UIVCVConsole_Output,Res.StdOut);
        if(!Res.StdErr.empty())
            UIVCV_AddConsoleText(View,e_UIVCVConsole_Error,Res.StdErr);
        if(Res.ExitCode!=0)
            Failed=true;
    }
    UIMW_SetBusy(MW->GetUIWindow(),false);
    if(Failed)
    {
        g_Settings.VCConsoleVisible=true;
        UIVCV_ShowConsole(View,true);
    }
    Refresh();
}

/*******************************************************************************
 * NAME:
 *    VCView::ResolveConflict
 *
 * SYNOPSIS:
 *    void VCView::ResolveConflict(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The file to mark as resolved
 *
 * FUNCTION:
 *    Marks a conflicted file as resolved.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void VCView::ResolveConflict(const std::string &Path)
{
    std::vector<std::string> Files;

    if(VC==NULL)
        return;
    Files.push_back(Path);
    RunCommands(VC->MakeCommand(e_VCAction_Resolve,Files,""));
}

/*******************************************************************************
 * NAME:
 *    VCView::DoCommit
 *
 * SYNOPSIS:
 *    void VCView::DoCommit(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Shows the commit dialog and commits the selected files.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void VCView::DoCommit(void)
{
    struct CommitRequest Req;
    std::vector<std::string> Paths;

    Paths=SelectedPaths();
    if(Paths.empty())
        Paths.push_back(VC->Location);
    Req.Files=VC->GetFilesToCommit(Paths);
    Req.Message=VC->GetCommitMessagePrefill();
    Req.History=m_CommitHistory;
    Req.ShowMargin=g_Settings.VCShowCommitMargin;
    Req.Margin=g_Settings.VCCommitMargin;
    if(!RunCommitDialog(MW->GetUIWindow(),Req))
        return;
    m_CommitHistory.insert(m_CommitHistory.begin(),Req.Message);
    if(m_CommitHistory.size()>MAX_COMMIT_HISTORY)
        m_CommitHistory.resize(MAX_COMMIT_HISTORY);
    RunCommands(VC->MakeCommand(e_VCAction_Commit,Paths,Req.Message));
}

/*******************************************************************************
 * NAME:
 *    VCView::DoAction
 *
 * SYNOPSIS:
 *    void VCView::DoAction(e_VCActionType Action);
 *
 * PARAMETERS:
 *    Action [I] -- The action to do on the selected files
 *
 * FUNCTION:
 *    Does a version control action (asking first where needed).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void VCView::DoAction(e_VCActionType Action)
{
    std::vector<std::string> Paths;
    std::string Summary;

    if(VC==NULL)
        return;
    Paths=SelectedPaths();
    switch(Action)
    {
        case e_VCAction_Commit:
            DoCommit();
            return;
        case e_VCAction_Push:
            Summary=VC->GetCommitsToPushSummary();
            if(!UIAskYesNo("Push local commits to remote?",
                    ("The commits to be pushed are determined by your "
                    "version control system.\n\n"+Summary).c_str()))
            {
                return;
            }
        break;
        case e_VCAction_Remove:
            if(!UIAskYesNo("Remove files?","Remove the selected files from "
                    "version control?"))
            {
                return;
            }
        break;
        case e_VCAction_Revert:
            if(!UIAskYesNo("Revert files?","Discard the changes to the "
                    "selected files?"))
            {
                return;
            }
        break;
        case e_VCAction_Compare:
        case e_VCAction_Update:
        case e_VCAction_Add:
        case e_VCAction_Resolve:
        case e_VCAction_Unstage:
        case e_VCActionMAX:
        default:
        break;
    }
    RunCommands(VC->MakeCommand(Action,Paths,""));
}

/*******************************************************************************
 * NAME:
 *    VCView::MoveToChange
 *
 * SYNOPSIS:
 *    void VCView::MoveToChange(int Direction);
 *
 * PARAMETERS:
 *    Direction [I] -- 1 = next change, -1 = previous change
 *
 * FUNCTION:
 *    Selects the next / previous file that has a version control change.
 *    Beeps if there are no more.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void VCView::MoveToChange(int Direction)
{
    VCNode *Current;
    int i;

    /* If there isn't a current row then start before the first row */
    Current=(VCNode *)UIVCV_GetCurrentRow(View);
    i=std::find(Nodes.begin(),Nodes.end(),Current)-Nodes.begin();
    if(i==(int)Nodes.size())
        i=-1;
    for(i+=Direction;i>=0 && i<(int)Nodes.size();i+=Direction)
    {
        if(Nodes[i]->Entry.State<e_FileState_New)
            continue;
        UIVCV_GoToRow(View,Nodes[i]->Row);
        return;
    }
    UIBeep();
}

/*******************************************************************************
 * NAME:
 *    VCView::BrowseForLocation
 *
 * SYNOPSIS:
 *    void VCView::BrowseForLocation(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Asks the user for a new folder and shows it.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    VCView::SetLocation()
 ******************************************************************************/
void VCView::BrowseForLocation(void)
{
    std::string Path;

    Path=Location;
    if(UIOpenDirReq("Select Folder",Path))
        SetLocation(Path);
}

/*******************************************************************************
 * NAME:
 *    VCView::HandleCmd
 *
 * SYNOPSIS:
 *    void VCView::HandleCmd(e_CmdType Cmd);
 *
 * PARAMETERS:
 *    Cmd [I] -- The command
 *
 * FUNCTION:
 *    Does a command.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    Doc::HandleCmd()
 ******************************************************************************/
void VCView::HandleCmd(e_CmdType Cmd)
{
    std::vector<VCNode *> Sel;
    unsigned int r;

    switch(Cmd)
    {
        case e_Cmd_VCCompare:
            Sel=SelectedNodes();
            for(r=0;r<Sel.size();r++)
                RunDiff(Sel[r]->Entry.Path);
        break;
        case e_Cmd_VCCommit:
            DoAction(e_VCAction_Commit);
        break;
        case e_Cmd_VCUpdate:
            DoAction(e_VCAction_Update);
        break;
        case e_Cmd_VCPush:
            DoAction(e_VCAction_Push);
        break;
        case e_Cmd_VCAdd:
            DoAction(e_VCAction_Add);
        break;
        case e_Cmd_VCRemove:
            DoAction(e_VCAction_Remove);
        break;
        case e_Cmd_VCRevert:
            DoAction(e_VCAction_Revert);
        break;
        case e_Cmd_VCResolve:
            DoAction(e_VCAction_Resolve);
        break;
        case e_Cmd_VCUnstage:
            DoAction(e_VCAction_Unstage);
        break;
        case e_Cmd_Refresh:
            Refresh();
        break;
        case e_Cmd_PrevChange:
            MoveToChange(-1);
        break;
        case e_Cmd_NextChange:
            MoveToChange(1);
        break;
        case e_Cmd_OpenExternal:
            Sel=SelectedNodes();
            for(r=0;r<Sel.size();r++)
                UIOpenExternal(Sel[r]->Entry.Path);
        break;
        case e_Cmd_CopyFullPath:
            Sel=SelectedNodes();
            if(!Sel.empty())
                UICopyToClipboard(OS_ToNativePath(Sel[0]->Entry.Path));
        break;
        case e_Cmd_VCShowModified:
            g_Settings.VCShowModified=!g_Settings.VCShowModified;
            SaveSettings();
            MW->ApplySettingsToAll(SETTINGS_CHANGED_VC);
        break;
        case e_Cmd_VCShowNormal:
            g_Settings.VCShowNormal=!g_Settings.VCShowNormal;
            SaveSettings();
            MW->ApplySettingsToAll(SETTINGS_CHANGED_VC);
        break;
        case e_Cmd_VCShowUnversioned:
            g_Settings.VCShowUnversioned=!g_Settings.VCShowUnversioned;
            SaveSettings();
            MW->ApplySettingsToAll(SETTINGS_CHANGED_VC);
        break;
        case e_Cmd_VCShowIgnored:
            g_Settings.VCShowIgnored=!g_Settings.VCShowIgnored;
            SaveSettings();
            MW->ApplySettingsToAll(SETTINGS_CHANGED_VC);
        break;
        case e_Cmd_VCFlatten:
            g_Settings.VCShowFlatten=!g_Settings.VCShowFlatten;
            SaveSettings();
            MW->ApplySettingsToAll(SETTINGS_CHANGED_VC);
        break;
        case e_Cmd_VCConsole:
            g_Settings.VCConsoleVisible=!g_Settings.VCConsoleVisible;
            SaveSettings();
            MW->ApplySettingsToAll(SETTINGS_CHANGED_VC);
        break;
        default:
        break;
    }
}

/*******************************************************************************
 * NAME:
 *    VCView::UpdateCmdStates
 *
 * SYNOPSIS:
 *    void VCView::UpdateCmdStates(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Enables the commands that can be used on the selected files.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    Doc::UpdateCmdStates()
 ******************************************************************************/
void VCView::UpdateCmdStates(void)
{
    std::map<std::string,e_FileStateType> States;
    std::set<e_VCActionType> Valid;
    std::vector<VCNode *> Sel;
    unsigned int r;
    bool HaveFile;

    EnableCmd(e_Cmd_Refresh,VC!=NULL);
    EnableCmd(e_Cmd_PrevChange,true);
    EnableCmd(e_Cmd_NextChange,true);
    EnableCmd(e_Cmd_VCShowModified,true);
    EnableCmd(e_Cmd_VCShowNormal,true);
    EnableCmd(e_Cmd_VCShowUnversioned,true);
    EnableCmd(e_Cmd_VCShowIgnored,true);
    EnableCmd(e_Cmd_VCFlatten,true);
    EnableCmd(e_Cmd_VCConsole,true);
    if(VC==NULL)
        return;

    Sel=SelectedNodes();
    HaveFile=false;
    for(r=0;r<Sel.size();r++)
    {
        States[Sel[r]->Entry.Path]=Sel[r]->Entry.State;
        if(!Sel[r]->Entry.IsDir)
            HaveFile=true;
    }
    Valid=VC->GetValidActions(States);

    EnableCmd(e_Cmd_VCCompare,HaveFile);
    EnableCmd(e_Cmd_OpenExternal,!Sel.empty());
    EnableCmd(e_Cmd_CopyFullPath,!Sel.empty());
    EnableCmd(e_Cmd_VCCommit,Valid.count(e_VCAction_Commit) &&
            VC->SupportsAction(e_VCAction_Commit));
    EnableCmd(e_Cmd_VCUpdate,Valid.count(e_VCAction_Update) &&
            VC->SupportsAction(e_VCAction_Update));
    EnableCmd(e_Cmd_VCPush,Valid.count(e_VCAction_Push) &&
            VC->SupportsAction(e_VCAction_Push));
    EnableCmd(e_Cmd_VCAdd,!Sel.empty() && Valid.count(e_VCAction_Add) &&
            VC->SupportsAction(e_VCAction_Add));
    EnableCmd(e_Cmd_VCRemove,!Sel.empty() && Valid.count(e_VCAction_Remove)
            && VC->SupportsAction(e_VCAction_Remove));
    EnableCmd(e_Cmd_VCRevert,!Sel.empty() && Valid.count(e_VCAction_Revert)
            && VC->SupportsAction(e_VCAction_Revert));
    EnableCmd(e_Cmd_VCResolve,!Sel.empty() &&
            Valid.count(e_VCAction_Resolve) &&
            VC->SupportsAction(e_VCAction_Resolve));
    EnableCmd(e_Cmd_VCUnstage,!Sel.empty() &&
            Valid.count(e_VCAction_Unstage) &&
            VC->SupportsAction(e_VCAction_Unstage));
}

/*******************************************************************************
 * NAME:
 *    VCView::RequestClose
 *
 * SYNOPSIS:
 *    bool VCView::RequestClose(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Version control views can always be closed.
 *
 * RETURNS:
 *    true
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool VCView::RequestClose(void)
{
    return true;
}

/*******************************************************************************
 * NAME:
 *    VCView::SettingsChanged
 *
 * SYNOPSIS:
 *    void VCView::SettingsChanged(unsigned int What);
 *
 * PARAMETERS:
 *    What [I] -- What kind of settings changed (SETTINGS_CHANGED_xxx bits)
 *
 * FUNCTION:
 *    Applies new settings (status filters, console).  Only version control
 *    settings matter here.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void VCView::SettingsChanged(unsigned int What)
{
    if(!(What&SETTINGS_CHANGED_VC))
        return;
    UIVCV_ShowConsole(View,g_Settings.VCConsoleVisible);
    Populate();
}

/*******************************************************************************
 * NAME:
 *    VCView::FileChanged
 *
 * SYNOPSIS:
 *    void VCView::FileChanged(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The file that was saved
 *
 * FUNCTION:
 *    Refreshes the view if a file in this working copy was saved.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void VCView::FileChanged(const std::string &Path)
{
    if(VC==NULL)
        return;
    if(Path.compare(0,VC->Root.size(),VC->Root)==0)
        Refresh();
}

/*******************************************************************************
 * NAME:
 *    VCView::HandleEvent
 *
 * SYNOPSIS:
 *    bool VCView::HandleEvent(const struct UIVCVEvent *Event);
 *
 * PARAMETERS:
 *    Event [I] -- The event from the UI
 *
 * FUNCTION:
 *    Handles an event from the UI view.
 *
 * RETURNS:
 *    true -- The event was handled
 *    false -- The event was not handled
 *
 * SEE ALSO:
 *    VCV_Event()
 ******************************************************************************/
bool VCView::HandleEvent(const struct UIVCVEvent *Event)
{
    VCNode *Node;

    switch(Event->EventType)
    {
        case e_UIVCVEvent_RowActivated:
            Node=(VCNode *)Event->Info.RowID;
            if(std::find(Nodes.begin(),Nodes.end(),Node)==Nodes.end())
                break;
            if(Node->Placeholder || Node->Entry.IsDir)
                break;
            RunDiff(Node->Entry.Path);
        break;
        case e_UIVCVEvent_SelectionChanged:
            CmdStatesChanged();
        break;
        case e_UIVCVEvent_BrowseClicked:
            BrowseForLocation();
        break;
        case e_UIVCVEvent_VCChanged:
            UseVC(Event->Info.Text);
        break;
        case e_UIVCVEvent_MessageButton:
            UIVCV_ClearMessage(View,Event->Info.Msg.MsgID);
        break;
        case e_UIVCVEvent_Command:
            HandleCmd(Event->Info.Cmd);
            MW->UpdateCmdStates();
        break;
        case e_UIVCVEventMAX:
        default:
            return false;
    }
    return true;
}
