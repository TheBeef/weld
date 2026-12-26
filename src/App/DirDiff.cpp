/*******************************************************************************
 * FILENAME:
 *    DirDiff.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the folder comparison document.  It is a port of the
 *    non GUI parts of Meld's dirdiff.py.
 *
 * COPYRIGHT:
 *    Copyright 2026 by Paul Hutchinson
 *    Derived from Meld, Copyright (C) 2002-2006 Stephen Kennedy,
 *    2009-2026 Kai Willadsen.
 *
 *    This program is free software; you can redistribute it and/or modify
 *    it under the terms of the GNU General Public License as published by
 *    the Free Software Foundation; either version 2 of the License, or (at
 *    your option) any later version.
 *
 ******************************************************************************/

/*** HEADER FILES TO INCLUDE  ***/
#include "App/DirDiff.h"
#include "OS/OSFile.h"
#include "Settings/Settings.h"
#include "VC/VC.h"
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <set>

/*** DEFINES                  ***/
/* How long to scan for before letting the UI run (ms) */
#define SCAN_SLICE_MS               30

/* Message bar IDs */
#define MSG_IDENTICAL               1
#define MSG_WARNINGS                2
#define MSG_PATCH                   3

/* The most problems to show in a message */
#define MAX_PROBLEMS                20

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/
static void ScanTimerCallback(uintptr_t UserData);

/*** VARIABLE DEFINITIONS     ***/
static std::string m_LastFindName;      // The last name the user looked for

/*******************************************************************************
 * NAME:
 *    DDV_Event
 *
 * SYNOPSIS:
 *    bool DDV_Event(const struct UIDDVEvent *Event);
 *
 * PARAMETERS:
 *    Event [I] -- The event from the UI
 *
 * FUNCTION:
 *    Handles events from the UI's folder comparison views.  The event is
 *    passed to the DirDiff object whose pointer is in 'Event->ID'.
 *
 * RETURNS:
 *    true -- The event was handled
 *    false -- The event was not handled
 *
 * SEE ALSO:
 *    DirDiff::HandleEvent()
 ******************************************************************************/
bool DDV_Event(const struct UIDDVEvent *Event)
{
    DirDiff *DD;

    DD=(DirDiff *)Event->ID;
    if(DD==NULL)
        return false;
    return DD->HandleEvent(Event);
}

/*******************************************************************************
 * NAME:
 *    ScanTimerCallback
 *
 * SYNOPSIS:
 *    static void ScanTimerCallback(uintptr_t UserData);
 *
 * PARAMETERS:
 *    UserData [I] -- The DirDiff object
 *
 * FUNCTION:
 *    Called by the UI timer to do the next part of the scan.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    DirDiff::ScanStep()
 ******************************************************************************/
static void ScanTimerCallback(uintptr_t UserData)
{
    ((DirDiff *)UserData)->ScanStep();
}

/*******************************************************************************
 * NAME:
 *    DirDiff::DirDiff
 *
 * SYNOPSIS:
 *    DirDiff::DirDiff(MainWindow *Owner,int Panes);
 *    DirDiff::~DirDiff();
 *
 * PARAMETERS:
 *    Owner [I] -- The main window
 *    Panes [I] -- The number of folders to compare
 *
 * FUNCTION:
 *    Constructor / destructor.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    DirDiff::Init()
 ******************************************************************************/
DirDiff::DirDiff(MainWindow *Owner,int Panes) : Doc(Owner)
{
    View=NULL;
    NumPanes=Panes;
    Root=NULL;
    Scanner=NULL;
    ScanTimer=NULL;
    Marked=NULL;
    MarkedPane=-1;
}

DirDiff::~DirDiff()
{
    int p;

    for(p=0;p<DIRCMP_MAX_PANES;p++)
        if(Holds[p]!=NULL && VFS_GetOwner(Holds[p])==this)
            VFS_SetOwner(Holds[p],NULL);
    StopScan();
    if(ScanTimer!=NULL)
        UIFreeTimer(ScanTimer);
    if(View!=NULL)
        UIDDV_Free(View);
    if(Root!=NULL)
        DirCmp_FreeNode(Root);
}

/*******************************************************************************
 * NAME:
 *    DirDiff::Init
 *
 * SYNOPSIS:
 *    bool DirDiff::Init(void);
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
 *    DirDiff::SetFolders()
 ******************************************************************************/
bool DirDiff::Init(void)
{
    View=UIDDV_Alloc(MW->GetUIWindow(),(uintptr_t)this);
    if(View==NULL)
        return false;
    ScanTimer=UIAllocTimer(ScanTimerCallback,(uintptr_t)this);
    if(ScanTimer==NULL)
        return false;
    UIDDV_SetNumPanes(View,NumPanes);
    UIDDV_SetColumns(View,g_Settings.FolderShowSize,
            g_Settings.FolderShowModTime,g_Settings.FolderShowPermissions);
    UIDDV_ApplySettings(View);
    MakeOptions();
    return true;
}

/*******************************************************************************
 * NAME:
 *    DirDiff::MakeOptions
 *
 * SYNOPSIS:
 *    void DirDiff::MakeOptions(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Builds the comparison options and filters from the settings.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void DirDiff::MakeOptions(void)
{
    int p;

    Opts.ShallowComparison=g_Settings.FolderShallowComparison;
    Opts.TimeResolutionNS=g_Settings.FolderTimeResolution;
    Opts.IgnoreBlankLines=g_Settings.IgnoreBlankLines;
    Opts.ApplyTextFilters=g_Settings.FolderFilterText;
    Opts.IgnoreSymlinks=g_Settings.FolderIgnoreSymlinks;
    Opts.IgnoreCase=g_Settings.FolderIgnoreCase;
    Opts.NormalizeEncoding=g_Settings.FolderNormalizeEncoding;
    Opts.ShowSame=g_Settings.FolderShowSame;
    Opts.ShowModified=g_Settings.FolderShowModified;

    /* The last pane is always the right one (there is only a middle one if
       we have 3 panes) */
    for(p=0;p<DIRCMP_MAX_PANES;p++)
    {
        if(p==0)
            Opts.ShowNew[p]=g_Settings.FolderShowNewLeft;
        else if(p==NumPanes-1)
            Opts.ShowNew[p]=g_Settings.FolderShowNewRight;
        else
            Opts.ShowNew[p]=g_Settings.FolderShowNewMiddle;
        if(!g_Settings.FolderShowNew)
            Opts.ShowNew[p]=false;
    }

    NameFilters=CompileFilters(g_Settings.FilenameFilters,
            e_FilterKind_Shell);
    TextFilters=CompileFilters(g_Settings.TextFilters,e_FilterKind_Regex);
}

/*******************************************************************************
 * NAME:
 *    DirDiff::GetTabContent
 *
 * SYNOPSIS:
 *    t_UITabContent *DirDiff::GetTabContent(void);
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
t_UITabContent *DirDiff::GetTabContent(void)
{
    return UIDDV_GetTabContent(View);
}

/*******************************************************************************
 * NAME:
 *    DirDiff::GetLabel
 *
 * SYNOPSIS:
 *    std::string DirDiff::GetLabel(void);
 *    std::string DirDiff::GetToolTip(void);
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
std::string DirDiff::GetLabel(void)
{
    std::string Ret;
    int p;

    for(p=0;p<NumPanes;p++)
    {
        if(p>0)
            Ret+=" \xE2\x80\x94 ";
        Ret+=VFS_DisplayName(Folders[p]);
    }
    return Ret;
}

std::string DirDiff::GetToolTip(void)
{
    std::string Ret;
    int p;

    for(p=0;p<NumPanes;p++)
    {
        if(p>0)
            Ret+="\n";
        Ret+=VFS_DisplayPath(Folders[p]);
    }
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    DirDiff::SetPatch
 *
 * SYNOPSIS:
 *    void DirDiff::SetPatch(const t_VFSHold &Folder,
 *          const std::vector<std::string> &Problems);
 *
 * PARAMETERS:
 *    Folder [I] -- The virtual folder with the patch applied to it
 *    Problems [I] -- What could not be applied (empty if it all was)
 *
 * FUNCTION:
 *    Says that this comparison is for a patch.  The user will be asked before
 *    this comparison is closed if they made changes to the virtual folder that
 *    are only in memory.  Any problems with the patch are shown.
 *
 *    Call this before SetFolders().
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    DirDiff::SetFolders(), MainWindow::OpenPatchDiff()
 ******************************************************************************/
void DirDiff::SetPatch(const t_VFSHold &Folder,
        const std::vector<std::string> &Problems)
{
    struct UIMessage Msg;
    unsigned int r;

    Holds[0]=Folder;
    VFS_SetOwner(Folder,this);
    if(Problems.empty())
        return;

    Msg.MsgID=MSG_PATCH;
    Msg.Level=e_UIMsgLevel_Warning;
    Msg.Primary="There were problems applying the patch";
    for(r=0;r<Problems.size() && r<MAX_PROBLEMS;r++)
        Msg.Secondary+=(r>0?"\n":"")+Problems[r];
    if(r<Problems.size())
    {
        Msg.Secondary+="\n(and "+std::to_string(Problems.size()-r)+
                " more)";
    }
    Msg.Buttons.push_back("Hide");
    UIDDV_ShowMessage(View,Msg);
}

/*******************************************************************************
 * NAME:
 *    DirDiff::SetFolders
 *
 * SYNOPSIS:
 *    void DirDiff::SetFolders(const std::vector<std::string> &Paths);
 *
 * PARAMETERS:
 *    Paths [I] -- The folders to compare
 *
 * FUNCTION:
 *    Sets the folders to compare and starts the scan.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    DirDiff::Refresh()
 ******************************************************************************/
void DirDiff::SetFolders(const std::vector<std::string> &Paths)
{
    t_VFSHold NewHolds[DIRCMP_MAX_PANES];
    bool AnyVirtual;
    int p;

    NumPanes=std::min((int)Paths.size(),DIRCMP_MAX_PANES);
    UIDDV_SetNumPanes(View,NumPanes);
    for(p=0;p<NumPanes;p++)
    {
        Folders[p]=VC_NormPath(Paths[p]);
        NewHolds[p]=VFS_Hold(Folders[p]);
        UIDDV_SetPaneLabel(View,p,VFS_DisplayPath(Folders[p]).c_str());
    }

    /* If we were the owner of a virtual folder that isn't shown any more then
       it doesn't have one now */
    AnyVirtual=false;
    for(p=0;p<DIRCMP_MAX_PANES;p++)
    {
        if(NewHolds[p]!=NULL)
            AnyVirtual=true;
        if(Holds[p]!=NULL && VFS_GetOwner(Holds[p])==this &&
                std::find(NewHolds,NewHolds+DIRCMP_MAX_PANES,Holds[p])==
                NewHolds+DIRCMP_MAX_PANES)
        {
            VFS_SetOwner(Holds[p],NULL);
        }
    }
    for(p=0;p<DIRCMP_MAX_PANES;p++)
        Holds[p]=NewHolds[p];
    if(!AnyVirtual)
        UIDDV_ClearMessage(View,MSG_PATCH);

    LabelChanged();
    MakeOptions();      // What pane is the right one may have changed
    Refresh();
}

/*******************************************************************************
 * NAME:
 *    DirDiff::StopScan
 *
 * SYNOPSIS:
 *    void DirDiff::StopScan(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Stops any scan that is running.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    DirDiff::Refresh()
 ******************************************************************************/
void DirDiff::StopScan(void)
{
    if(ScanTimer!=NULL)
        UITimerStop(ScanTimer);
    delete Scanner;
    Scanner=NULL;
}

/*******************************************************************************
 * NAME:
 *    DirDiff::IsBusy
 *
 * SYNOPSIS:
 *    bool DirDiff::IsBusy(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Checks if a scan is running.
 *
 * RETURNS:
 *    true -- A scan is running
 *    false -- Idle
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool DirDiff::IsBusy(void)
{
    return Scanner!=NULL;
}

/*******************************************************************************
 * NAME:
 *    DirDiff::Refresh
 *
 * SYNOPSIS:
 *    void DirDiff::Refresh(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Throws away the current results and starts a new scan.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    DirDiff::ScanStep()
 ******************************************************************************/
void DirDiff::Refresh(void)
{
    t_UIDDVRow *Row;
    int p;

    StopScan();
    UIDDV_ClearMessage(View,MSG_IDENTICAL);
    UIDDV_ClearMessage(View,MSG_WARNINGS);
    UIDDV_ClearRows(View);
    Rows.clear();
    UIChildren.clear();
    Marked=NULL;
    if(Root!=NULL)
        DirCmp_FreeNode(Root);

    Root=DirCmp_NewNode(NULL,e_DirNodeKind_Entry);
    for(p=0;p<NumPanes;p++)
        Root->Paths[p]=Folders[p];
    DirCmp_UpdateNodeState(Root,NumPanes,Opts,TextFilters,true);
    Row=UIDDV_AddRow(View,NULL,0,(uintptr_t)Root);
    Rows[Root]=Row;
    SyncRowCells(Root);

    Scanner=new DirScanner(Root,NumPanes,Opts,NameFilters,TextFilters);
    UITimerStart(ScanTimer,0,true);
    MW->SetStatus("Scanning...");
    CmdStatesChanged();
}

/*******************************************************************************
 * NAME:
 *    DirDiff::ScanStep
 *
 * SYNOPSIS:
 *    void DirDiff::ScanStep(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Does part of the scan and shows the new results.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    DirDiff::Refresh()
 ******************************************************************************/
void DirDiff::ScanStep(void)
{
    std::vector<DirNode *> Changed;
    std::string Status;
    unsigned int r;
    bool More;

    if(Scanner==NULL)
        return;

    auto Start=std::chrono::steady_clock::now();
    More=true;
    while(More)
    {
        More=Scanner->Step(Status);
        Changed=Scanner->TakeChangedNodes();
        for(r=0;r<Changed.size();r++)
            SyncNode(Changed[r]);
        if(std::chrono::steady_clock::now()-Start>
                std::chrono::milliseconds(SCAN_SLICE_MS))
        {
            break;
        }
    }
    MW->SetStatus(Status);
    if(!More)
        FinishScan();
}

/*******************************************************************************
 * NAME:
 *    DirDiff::FinishScan
 *
 * SYNOPSIS:
 *    void DirDiff::FinishScan(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Called when the scan is done.  Shows any warnings or the "no
 *    differences" message.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    DirDiff::ScanStep()
 ******************************************************************************/
void DirDiff::FinishScan(void)
{
    struct UIMessage Msg;
    unsigned int r;
    bool AnyDiff;
    std::vector<std::string> Warnings;

    if(Scanner!=NULL)
        Warnings=Scanner->Warnings;
    StopScan();
    MW->SetStatus("");

    if(!Warnings.empty())
    {
        Msg.MsgID=MSG_WARNINGS;
        Msg.Level=e_UIMsgLevel_Warning;
        Msg.Primary="Multiple errors occurred while scanning this folder";
        for(r=0;r<Warnings.size() && r<20;r++)
            Msg.Secondary+=(r>0?"\n":"")+Warnings[r];
        Msg.Buttons.push_back("Hide");
        UIDDV_ShowMessage(View,Msg);
    }
    else
    {
        AnyDiff=false;
        for(r=0;r<Root->Children.size();r++)
            if(Root->Children[r]->Different ||
                    Root->Children[r]->Kind==e_DirNodeKind_Error ||
                    Root->Children[r]->Expand)
            {
                AnyDiff=true;
            }
        if(!AnyDiff)
        {
            Msg.MsgID=MSG_IDENTICAL;
            Msg.Level=e_UIMsgLevel_Info;
            Msg.Primary="Folders have no differences";
            Msg.Secondary="Contents of scanned files in folders are "
                    "identical.";
            if(Opts.ShallowComparison)
            {
                Msg.Secondary="Scanned files in folders appear identical, "
                        "but contents have not been scanned.";
            }
            Msg.Buttons.push_back("Hide");
            UIDDV_ShowMessage(View,Msg);
        }
    }
    UIDDV_ExpandRow(View,Rows[Root],true);
    UIDDV_SetCurrentRow(View,Rows[Root]);
    CmdStatesChanged();
}

/*******************************************************************************
 * NAME:
 *    DirDiff::SyncNode
 *
 * SYNOPSIS:
 *    void DirDiff::SyncNode(DirNode *Node);
 *
 * PARAMETERS:
 *    Node [I] -- The folder node whose children changed
 *
 * FUNCTION:
 *    Makes the UI rows under a node match the node's children.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    DirDiff::SyncRowCells()
 ******************************************************************************/
void DirDiff::SyncNode(DirNode *Node)
{
    std::map<DirNode *,t_UIDDVRow *>::iterator RowIt;
    std::set<DirNode *> Now;
    std::vector<DirNode *> Old;
    unsigned int r;
    DirNode *Up;

    RowIt=Rows.find(Node);
    if(RowIt==Rows.end())
        return;

    Now.insert(Node->Children.begin(),Node->Children.end());
    Old=UIChildren[Node];
    for(r=0;r<Old.size();r++)
        if(!Now.count(Old[r]))
            RemoveUIRow(Old[r]);

    for(r=0;r<Node->Children.size();r++)
    {
        if(Rows.count(Node->Children[r]))
            continue;
        Rows[Node->Children[r]]=UIDDV_AddRow(View,RowIt->second,r,
                (uintptr_t)Node->Children[r]);
        SyncRowCells(Node->Children[r]);
    }
    UIChildren[Node]=Node->Children;

    if(Node->Expand)
    {
        for(Up=Node;Up!=NULL;Up=Up->Parent)
            if(Rows.count(Up))
                UIDDV_ExpandRow(View,Rows[Up],true);
    }
}

/*******************************************************************************
 * NAME:
 *    DirDiff::SyncRowCells
 *
 * SYNOPSIS:
 *    void DirDiff::SyncRowCells(DirNode *Node);
 *
 * PARAMETERS:
 *    Node [I] -- The node to show
 *
 * FUNCTION:
 *    Updates what a UI row shows from its node.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    DirDiff::SyncNode()
 ******************************************************************************/
void DirDiff::SyncRowCells(DirNode *Node)
{
    struct UIDDVCell Cell;
    int p;

    if(!Rows.count(Node))
        return;
    for(p=0;p<NumPanes;p++)
    {
        GetCell(Node,p,Cell);
        UIDDV_SetRowCell(View,Rows[Node],p,Cell);
    }
}

/*******************************************************************************
 * NAME:
 *    DirDiff::GetCell
 *
 * SYNOPSIS:
 *    void DirDiff::GetCell(DirNode *Node,int Pane,struct UIDDVCell &Cell);
 *
 * PARAMETERS:
 *    Node [I] -- The node
 *    Pane [I] -- The pane
 *    Cell [O] -- What the node's row shows in this pane
 *
 * FUNCTION:
 *    Works out what a row shows in one pane.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    DirDiff::SyncRowCells()
 ******************************************************************************/
void DirDiff::GetCell(DirNode *Node,int Pane,struct UIDDVCell &Cell)
{
    Cell.Text=Node->Names[Pane];
    Cell.State=Node->State[Pane];
    Cell.IsDir=Node->IsDir[Pane];
    Cell.IsLink=Node->IsLink[Pane];
    Cell.Marked=(Node==Marked && Pane==MarkedPane);
    Cell.Size=Node->Size[Pane];
    Cell.MTime=Node->MTime[Pane];
    Cell.Perms=Node->Perms[Pane];
    switch(Node->Kind)
    {
        case e_DirNodeKind_Empty:
            Cell.Kind=e_UIDDVRowKind_Empty;
            Cell.Text="(Empty)";
            Cell.State=e_FileState_Empty;
        break;
        case e_DirNodeKind_Error:
            Cell.Kind=e_UIDDVRowKind_Error;
            if(!Cell.Text.empty())
                Cell.State=e_FileState_Error;
        break;
        case e_DirNodeKind_Entry:
        case e_DirNodeKindMAX:
        default:
            Cell.Kind=e_UIDDVRowKind_Entry;
            /* The root's name is its path, and links show their target */
            Cell.Text=(Node==Root)?VFS_DisplayPath(Cell.Text):
                    OS_ToNativePath(Cell.Text);
        break;
    }
}

/*******************************************************************************
 * NAME:
 *    DirDiff::RemoveUIRow
 *
 * SYNOPSIS:
 *    void DirDiff::RemoveUIRow(DirNode *Node);
 *    void DirDiff::ForgetUIRows(DirNode *Node);
 *
 * PARAMETERS:
 *    Node [I] -- The node whose row to remove.  This may already be freed;
 *                it is only used as a key.
 *
 * FUNCTION:
 *    RemoveUIRow() removes a row (and its children) from the UI.
 *    ForgetUIRows() forgets the map entries for a node and its children.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    DirDiff::SyncNode()
 ******************************************************************************/
void DirDiff::RemoveUIRow(DirNode *Node)
{
    if(Rows.count(Node))
        UIDDV_RemoveRow(View,Rows[Node]);
    ForgetUIRows(Node);
}

void DirDiff::ForgetUIRows(DirNode *Node)
{
    std::vector<DirNode *> Kids;
    unsigned int r;

    Rows.erase(Node);
    if(UIChildren.count(Node))
    {
        Kids=UIChildren[Node];
        UIChildren.erase(Node);
        for(r=0;r<Kids.size();r++)
            ForgetUIRows(Kids[r]);
    }
    if(Node==Marked)
        Marked=NULL;
}

/*******************************************************************************
 * NAME:
 *    DirDiff::SelectedNodes
 *
 * SYNOPSIS:
 *    std::vector<DirNode *> DirDiff::SelectedNodes(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets the nodes for the selected rows.
 *
 * RETURNS:
 *    The selected nodes.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
std::vector<DirNode *> DirDiff::SelectedNodes(void)
{
    std::vector<uintptr_t> IDs;
    std::vector<DirNode *> Ret;
    unsigned int r;

    IDs=UIDDV_GetSelectedRows(View);
    for(r=0;r<IDs.size();r++)
        if(Rows.count((DirNode *)IDs[r]))
            Ret.push_back((DirNode *)IDs[r]);
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    DirDiff::RunDiffFromNode
 *
 * SYNOPSIS:
 *    void DirDiff::RunDiffFromNode(DirNode *Node);
 *
 * PARAMETERS:
 *    Node [I] -- The row to compare
 *
 * FUNCTION:
 *    Opens a file comparison (or sub folder comparison) for a row.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void DirDiff::RunDiffFromNode(DirNode *Node)
{
    std::vector<std::string> Paths;
    bool AnyDir;
    int p;

    if(Node==NULL || Node->Kind!=e_DirNodeKind_Entry)
        return;
    AnyDir=false;
    for(p=0;p<NumPanes;p++)
    {
        Paths.push_back(Node->Exists[p]?Node->Paths[p]:"");
        if(Node->Exists[p] && Node->IsDir[p])
            AnyDir=true;
    }
    if(AnyDir)
    {
        for(p=0;p<NumPanes;p++)
            Paths[p]=Node->Paths[p];
        MW->OpenDirDiff(Paths);
        return;
    }
    MW->OpenFileDiff(Paths,NULL);
}

/*******************************************************************************
 * NAME:
 *    DirDiff::RescanNode
 *
 * SYNOPSIS:
 *    void DirDiff::RescanNode(DirNode *Node);
 *
 * PARAMETERS:
 *    Node [I] -- The node to update
 *
 * FUNCTION:
 *    Updates a node after a file operation.  Folders are scanned again.
 *    Nodes that no longer exist in any pane are removed.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void DirDiff::RescanNode(DirNode *Node)
{
    std::vector<DirNode *> Changed;
    std::vector<DirNode *> &Kids=UIChildren[Node];
    std::string Status;
    DirNode *Parent;
    bool AnyExists;
    bool AnyDir;
    unsigned int r;
    int p;

    DirCmp_ClearCache();
    DirCmp_UpdateNodeState(Node,NumPanes,Opts,TextFilters,Node==Root);
    AnyExists=false;
    AnyDir=false;
    for(p=0;p<NumPanes;p++)
    {
        if(Node->Exists[p])
            AnyExists=true;
        if(Node->Exists[p] && Node->IsDir[p])
            AnyDir=true;
    }

    if(!AnyExists && Node!=Root)
    {
        Parent=Node->Parent;
        RemoveUIRow(Node);
        DirCmp_RemoveNode(Node);
        if(Parent!=NULL)
            UIChildren[Parent]=Parent->Children;
        return;
    }

    if(AnyDir)
    {
        for(r=0;r<Kids.size();r++)
            RemoveUIRow(Kids[r]);
        UIChildren[Node].clear();
        DirScanner Sub(Node,NumPanes,Opts,NameFilters,TextFilters);
        while(Sub.Step(Status))
        {
            Changed=Sub.TakeChangedNodes();
            for(r=0;r<Changed.size();r++)
                SyncNode(Changed[r]);
        }
        Changed=Sub.TakeChangedNodes();
        for(r=0;r<Changed.size();r++)
            SyncNode(Changed[r]);
    }
    SyncRowCells(Node);
}

/*******************************************************************************
 * NAME:
 *    DirDiff::CopySelected
 *
 * SYNOPSIS:
 *    void DirDiff::CopySelected(int Direction);
 *
 * PARAMETERS:
 *    Direction [I] -- -1 to copy to the left, 1 to copy to the right
 *
 * FUNCTION:
 *    Copies the selected files / folders from the focused pane to the next
 *    pane.  Does nothing if a scan is running.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    DirDiff::DeleteSelected()
 ******************************************************************************/
void DirDiff::CopySelected(int Direction)
{
    std::vector<DirNode *> Sel;
    OSStatInfo Info;
    std::string Question;
    std::string Error;
    std::string Src;
    std::string Dst;
    bool Ok;
    int SrcPane;
    int DstPane;
    int r;

    /* The scanner may still be using the nodes we would free */
    if(Scanner!=NULL)
        return;

    SrcPane=UIDDV_GetFocusedPane(View);
    if(SrcPane<0)
        return;
    DstPane=SrcPane+Direction;
    if(DstPane<0 || DstPane>=NumPanes)
        return;

    Sel=SelectedNodes();
    for(r=Sel.size()-1;r>=0;r--)
    {
        if(Sel[r]->Kind!=e_DirNodeKind_Entry || !Sel[r]->Exists[SrcPane])
            continue;
        Src=Sel[r]->Paths[SrcPane];
        Dst=Sel[r]->Paths[DstPane];
        Ok=true;
        if(VFS_Stat(Src,Info) && Info.IsReg)
        {
            Ok=VFS_CopyFile(Src,Dst,Error);
        }
        else if(VFS_Stat(Src,Info) && Info.IsDir)
        {
            if(VFS_Stat(Dst,Info))
            {
                Question="Another folder with the same name already exists:\n"+
                        VFS_DisplayPath(Dst)+"\n\n";
                if(VFS_IsVirtual(Src) || VFS_IsVirtual(Dst))
                {
                    Question+="Do you want to make it the same as the folder "
                            "you are copying?  Files that are different will "
                            "be replaced, and files that are not in the "
                            "folder you are copying will be deleted.";
                }
                else
                {
                    Question+="If you replace the existing folder, all files "
                            "in it will be lost.";
                }
                if(!UIAskYesNo("Replace folder?",Question.c_str()))
                    continue;
            }
            Ok=VFS_CopyDir(Src,Dst,Error);
        }
        if(!Ok)
        {
            UIMsgBox(e_UIMsgBox_Error,"Error copying file",("Couldn't copy "+
                    VFS_DisplayPath(Src)+"\nto "+VFS_DisplayPath(Dst)+
                    ".\n\n"+Error).c_str());
        }
        RescanNode(Sel[r]);
    }
    MW->NotifyFileChanged(Dst,this);
}

/*******************************************************************************
 * NAME:
 *    DirDiff::RenameSelected
 *
 * SYNOPSIS:
 *    void DirDiff::RenameSelected(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Asks for a new name for the selected file / folder and renames it in
 *    the focused pane.  The other panes are not changed.  It will not
 *    replace a file / folder that already exists.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    DirDiff::DeleteSelected()
 ******************************************************************************/
void DirDiff::RenameSelected(void)
{
    std::vector<DirNode *> Sel;
    std::error_code EC;
    OSStatInfo Info;
    std::string OldName;
    std::string Name;
    std::string Src;
    std::string Dst;
    std::string Error;
    DirNode *Parent;
    DirNode *Node;
    bool CaseOnly;
    bool SameFile;
    int Pane;

    Pane=UIDDV_GetFocusedPane(View);
    Sel=SelectedNodes();
    if(Scanner!=NULL || Pane<0 || Sel.size()!=1 || Sel[0]==Root ||
            Sel[0]->Kind!=e_DirNodeKind_Entry || !Sel[0]->Exists[Pane])
    {
        return;
    }

    Parent=Sel[0]->Parent;
    Src=Sel[0]->Paths[Pane];
    OldName=DirCmp_BaseName(Src);
    Name=OldName;
    if(!UIAskString("Rename",("New name for:\n"+VFS_DisplayPath(Src)).
            c_str(),Name) || Name.empty() || Name==OldName)
    {
        return;
    }

    /* It must be just a name (filename() removes any folders) */
    if(Name=="." || Name==".." || OS_PathStr(OS_Path(Name).filename())!=Name)
    {
        UIMsgBox(e_UIMsgBox_Error,"Error renaming",("\""+Name+"\" is not a "
                "valid name.").c_str());
        return;
    }

    /* If only the case is changing then on some file systems the new name
       is found, but it's the file we are renaming */
    Dst=DirCmp_JoinPath(DirCmp_DirName(Src),Name);
    CaseOnly=UITextContains(Name,OldName) && UITextContains(OldName,Name);
    SameFile=false;
    if(CaseOnly && VFS_IsVirtual(Dst))
        SameFile=!VFS_NameExists(Dst);
    else if(CaseOnly)
        SameFile=std::filesystem::equivalent(OS_Path(Src),OS_Path(Dst),EC);
    if(VFS_LStat(Dst,Info) && !SameFile)
    {
        UIMsgBox(e_UIMsgBox_Error,"Error renaming",("There is already a file "
                "or folder named:\n"+VFS_DisplayPath(Dst)).c_str());
        return;
    }

    if(!VFS_Rename(Src,Dst,Error))
    {
        UIMsgBox(e_UIMsgBox_Error,"Error renaming",("Couldn't rename "+
                VFS_DisplayPath(Src)+"\nto "+VFS_DisplayPath(Dst)+".\n\n"+
                Error).c_str());
        return;
    }

    if(Opts.IgnoreCase || CaseOnly)
    {
        /* What rows match up depends on the case of all the names */
        DirCmp_ClearCache();
        Refresh();
        return;
    }

    Node=AddEntryNode(Parent,Name);
    if(Sel[0]==Marked && Pane==MarkedPane)
        Marked=Node;
    RescanNode(Node);
    RescanNode(Sel[0]);
    if(NodeExists(Root,Sel[0]))
        RemoveIfFiltered(Sel[0]);
    UIDDV_GoToRow(View,Rows[Node]);
    CmdStatesChanged();
}

/*******************************************************************************
 * NAME:
 *    DirDiff::AddEntryNode
 *
 * SYNOPSIS:
 *    DirNode *DirDiff::AddEntryNode(DirNode *Parent,
 *          const std::string &Name);
 *
 * PARAMETERS:
 *    Parent [I] -- The folder node the entry is in
 *    Name [I] -- The name of the entry
 *
 * FUNCTION:
 *    Gets the node for an entry in a folder.  If there isn't one then it is
 *    added (with a row in the UI) in the same place a scan would put it.
 *
 * RETURNS:
 *    The node.
 *
 * NOTES:
 *    The node's children are not scanned.  Use RescanNode() for that.
 *
 * SEE ALSO:
 *    DirDiff::RescanNode()
 ******************************************************************************/
DirNode *DirDiff::AddEntryNode(DirNode *Parent,const std::string &Name)
{
    std::vector<DirNode *> &Kids=Parent->Children;
    std::string KidName;
    DirNode *Node;
    bool NodeIsDir;
    bool KidIsDir;
    unsigned int r;
    int p;

    for(r=0;r<Kids.size();r++)
    {
        if(Kids[r]->Kind==e_DirNodeKind_Entry &&
                DirCmp_BaseName(Kids[r]->Paths[0])==Name)
        {
            return Kids[r];
        }
    }

    Node=DirCmp_NewNode(Parent,e_DirNodeKind_Entry);
    for(p=0;p<NumPanes;p++)
        Node->Paths[p]=DirCmp_JoinPath(Parent->Paths[p],Name);
    DirCmp_UpdateNodeState(Node,NumPanes,Opts,TextFilters,false);

    /* Folders are first and then files, both sorted by name.  (If any pane
       has a folder then 'IsDir' is also set for panes without the entry). */
    Kids.pop_back();
    NodeIsDir=false;
    for(p=0;p<NumPanes;p++)
        if(Node->IsDir[p])
            NodeIsDir=true;
    for(r=0;r<Kids.size();r++)
    {
        if(Kids[r]->Kind!=e_DirNodeKind_Entry)
            continue;
        KidIsDir=false;
        for(p=0;p<NumPanes;p++)
            if(Kids[r]->IsDir[p])
                KidIsDir=true;
        KidName=DirCmp_BaseName(Kids[r]->Paths[0]);
        if((NodeIsDir && !KidIsDir) ||
                (NodeIsDir==KidIsDir && Name<KidName))
        {
            break;
        }
    }
    Kids.insert(Kids.begin()+r,Node);
    SyncNode(Parent);
    return Node;
}

/*******************************************************************************
 * NAME:
 *    DirDiff::RemoveIfFiltered
 *
 * SYNOPSIS:
 *    void DirDiff::RemoveIfFiltered(DirNode *Node);
 *
 * PARAMETERS:
 *    Node [I] -- The node to check.  It is freed if it's removed.
 *
 * FUNCTION:
 *    Removes a node that is no longer in all the panes (because it was
 *    renamed or deleted in one) if the file status settings say that the
 *    panes that still have it are not showing new entries.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    DirDiff::RenameSelected(), DirDiff::DeleteSelected()
 ******************************************************************************/
void DirDiff::RemoveIfFiltered(DirNode *Node)
{
    DirNode *Parent;
    bool InAll;
    int p;

    if(Node==Root)
        return;
    InAll=true;
    for(p=0;p<NumPanes;p++)
    {
        if(!Node->Exists[p])
        {
            InAll=false;
            continue;
        }
        if(Opts.ShowNew[p] || Node->State[p]==e_FileState_Error ||
                (Node->State[p]==e_FileState_Modified && Opts.ShowModified))
        {
            return;
        }
    }
    if(InAll)
        return;

    Parent=Node->Parent;
    RemoveUIRow(Node);
    DirCmp_RemoveNode(Node);
    UIChildren[Parent]=Parent->Children;
}

/*******************************************************************************
 * NAME:
 *    DirDiff::DeleteSelected
 *
 * SYNOPSIS:
 *    void DirDiff::DeleteSelected(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Deletes the selected files / folders from the focused pane (after
 *    asking).  Does nothing if a scan is running.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    DirDiff::CopySelected()
 ******************************************************************************/
void DirDiff::DeleteSelected(void)
{
    std::vector<DirNode *> Sel;
    std::vector<DirNode *> ToDo;
    std::string Question;
    std::string Error;
    std::string List;
    unsigned int r;
    int Pane;

    /* The scanner may still be using the nodes we would free */
    if(Scanner!=NULL)
        return;

    Pane=UIDDV_GetFocusedPane(View);
    if(Pane<0)
        return;
    Sel=SelectedNodes();
    for(r=0;r<Sel.size();r++)
    {
        if(Sel[r]->Kind==e_DirNodeKind_Entry && Sel[r]->Exists[Pane] &&
                Sel[r]!=Root)
        {
            ToDo.push_back(Sel[r]);
            if(ToDo.size()<=10)
                List+="\n    "+VFS_DisplayPath(Sel[r]->Paths[Pane]);
        }
    }
    if(ToDo.empty())
        return;
    if(ToDo.size()>10)
        List+="\n    ...";
    Question="Permanently delete these items?";
    if(VFS_IsVirtual(ToDo[0]->Paths[Pane]))
    {
        Question="Remove these items from the patched copy?  This is only in "
                "memory, nothing on the disk is deleted.";
    }
    if(!UIAskYesNo("Delete?",(Question+List).c_str()))
        return;
    for(r=0;r<ToDo.size();r++)
    {
        if(!VFS_RemoveAll(ToDo[r]->Paths[Pane],Error))
        {
            UIMsgBox(e_UIMsgBox_Error,"Error deleting",(VFS_DisplayPath(
                    ToDo[r]->Paths[Pane])+"\n\n"+Error).c_str());
        }
    }
    for(r=0;r<ToDo.size();r++)
    {
        if(NodeExists(Root,ToDo[r]))
            RescanNode(ToDo[r]);
        if(NodeExists(Root,ToDo[r]))
            RemoveIfFiltered(ToDo[r]);
    }
}

/*******************************************************************************
 * NAME:
 *    DirDiff::NodeExists
 *
 * SYNOPSIS:
 *    bool DirDiff::NodeExists(DirNode *Node,DirNode *Find);
 *
 * PARAMETERS:
 *    Node [I] -- The node to search under
 *    Find [I] -- The node to look for (may be a freed pointer)
 *
 * FUNCTION:
 *    Checks if a node is still in the tree.
 *
 * RETURNS:
 *    true -- The node is in the tree
 *    false -- It's not
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool DirDiff::NodeExists(DirNode *Node,DirNode *Find)
{
    unsigned int r;

    if(Node==Find)
        return true;
    for(r=0;r<Node->Children.size();r++)
        if(NodeExists(Node->Children[r],Find))
            return true;
    return false;
}

/*******************************************************************************
 * NAME:
 *    DirDiff::MarkSelected
 *
 * SYNOPSIS:
 *    void DirDiff::MarkSelected(void);
 *    void DirDiff::CompareMarked(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    MarkSelected() remembers the selected entry in the focused pane.
 *    CompareMarked() compares the marked entry with the selected entry in
 *    the focused pane (so files with different names can be compared).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void DirDiff::MarkSelected(void)
{
    std::vector<DirNode *> Sel;
    DirNode *Old;
    int Pane;

    Pane=UIDDV_GetFocusedPane(View);
    Sel=SelectedNodes();
    if(Pane<0 || Sel.empty() || !Sel[0]->Exists[Pane])
        return;
    Old=Marked;
    Marked=Sel[0];
    MarkedPane=Pane;
    if(Old!=NULL)
        SyncRowCells(Old);
    SyncRowCells(Marked);
}

void DirDiff::CompareMarked(void)
{
    std::vector<DirNode *> Sel;
    std::vector<std::string> Paths;
    int Pane;

    Pane=UIDDV_GetFocusedPane(View);
    Sel=SelectedNodes();
    if(Marked==NULL || Pane<0 || Sel.empty() || !Sel[0]->Exists[Pane])
        return;
    Paths.push_back(Marked->Paths[MarkedPane]);
    Paths.push_back(Sel[0]->Paths[Pane]);
    if(Marked->IsDir[MarkedPane] && Sel[0]->IsDir[Pane])
        MW->OpenDirDiff(Paths);
    else if(!Marked->IsDir[MarkedPane] && !Sel[0]->IsDir[Pane])
        MW->OpenFileDiff(Paths,NULL);
}

/*******************************************************************************
 * NAME:
 *    DirDiff::OpenExternal
 *
 * SYNOPSIS:
 *    void DirDiff::OpenExternal(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Opens the selected entries in the focused pane with the system's
 *    default program.  Virtual files are opened as a read only temp copy.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void DirDiff::OpenExternal(void)
{
    std::vector<DirNode *> Sel;
    std::string Path;
    unsigned int r;
    int Pane;

    Pane=UIDDV_GetFocusedPane(View);
    if(Pane<0)
        Pane=0;
    Sel=SelectedNodes();
    for(r=0;r<Sel.size();r++)
    {
        if(!Sel[r]->Exists[Pane])
            continue;
        Path=VFS_OpenablePath(Sel[r]->Paths[Pane]);
        if(Path.empty())
        {
            UIMsgBox(e_UIMsgBox_Error,"Could not open",(VFS_DisplayPath(
                    Sel[r]->Paths[Pane])+" is only in memory.").c_str());
            continue;
        }
        UIOpenExternal(Path);
    }
}

/*******************************************************************************
 * NAME:
 *    DirDiff::FindNode
 *
 * SYNOPSIS:
 *    DirNode *DirDiff::FindNode(DirNode *Node,const std::string &Path);
 *
 * PARAMETERS:
 *    Node [I] -- The node to search under
 *    Path [I] -- The path to look for
 *
 * FUNCTION:
 *    Finds the node that has a path in any pane.
 *
 * RETURNS:
 *    The node or NULL.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
DirNode *DirDiff::FindNode(DirNode *Node,const std::string &Path)
{
    DirNode *Found;
    unsigned int r;
    int p;

    for(p=0;p<NumPanes;p++)
        if(Node->Paths[p]==Path)
            return Node;
    for(r=0;r<Node->Children.size();r++)
    {
        Found=FindNode(Node->Children[r],Path);
        if(Found!=NULL)
            return Found;
    }
    return NULL;
}

/*******************************************************************************
 * NAME:
 *    DirDiff::FileChanged
 *
 * SYNOPSIS:
 *    void DirDiff::FileChanged(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The file that changed
 *
 * FUNCTION:
 *    Updates the row for a file that was saved in another tab.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void DirDiff::FileChanged(const std::string &Path)
{
    DirNode *Node;

    if(Root==NULL || Scanner!=NULL)
        return;
    Node=FindNode(Root,Path);
    if(Node==NULL)
        return;
    DirCmp_ClearCache();
    DirCmp_UpdateNodeState(Node,NumPanes,Opts,TextFilters,Node==Root);
    SyncRowCells(Node);
}

/*******************************************************************************
 * NAME:
 *    DirDiff::ListShownNodes
 *
 * SYNOPSIS:
 *    void DirDiff::ListShownNodes(DirNode *Node,
 *          std::vector<DirNode *> &List);
 *
 * PARAMETERS:
 *    Node [I] -- The node to start at
 *    List [I/O] -- The nodes are added to the end of this
 *
 * FUNCTION:
 *    Lists a node and everything under it that has a row in the UI, in the
 *    order the rows are shown.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void DirDiff::ListShownNodes(DirNode *Node,std::vector<DirNode *> &List)
{
    std::map<DirNode *,std::vector<DirNode *> >::iterator Kids;
    unsigned int r;

    if(!Rows.count(Node))
        return;
    List.push_back(Node);
    Kids=UIChildren.find(Node);
    if(Kids==UIChildren.end())
        return;
    for(r=0;r<Kids->second.size();r++)
        ListShownNodes(Kids->second[r],List);
}

/*******************************************************************************
 * NAME:
 *    DirDiff::MoveToChange
 *
 * SYNOPSIS:
 *    void DirDiff::MoveToChange(int Direction);
 *
 * PARAMETERS:
 *    Direction [I] -- 1 for the next changed row, -1 for the previous
 *
 * FUNCTION:
 *    Selects the next / previous row that is different.  Beeps if there are no
 *    more.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void DirDiff::MoveToChange(int Direction)
{
    std::vector<DirNode *> All;
    struct UIDDVCell Cell;
    DirNode *Current;
    int Pane;
    int i;

    ListShownNodes(Root,All);
    Pane=UIDDV_GetFocusedPane(View);
    Current=(DirNode *)UIDDV_GetCurrentRow(View);

    /* If there isn't a current row then start before the first row */
    i=std::find(All.begin(),All.end(),Current)-All.begin();
    if(i==(int)All.size())
        i=-1;
    for(i+=Direction;i>=0 && i<(int)All.size();i+=Direction)
    {
        GetCell(All[i],Pane,Cell);
        if(Cell.State==e_FileState_Normal ||
                Cell.State==e_FileState_NoChange ||
                Cell.State==e_FileState_Empty)
        {
            continue;
        }
        UIDDV_GoToRow(View,Rows[All[i]]);
        return;
    }
    UIBeep();
}

/*******************************************************************************
 * NAME:
 *    DirDiff::FindName
 *
 * SYNOPSIS:
 *    void DirDiff::FindName(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Asks for a name and selects the next row that contains it.  Beeps if
 *    there isn't one.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void DirDiff::FindName(void)
{
    std::vector<DirNode *> All;
    struct UIDDVCell Cell;
    std::string Name;
    DirNode *Current;
    unsigned int Start;
    unsigned int n;
    unsigned int i;
    int Pane;

    Name=m_LastFindName;
    if(!UIAskString("Find","Find file name:",Name) || Name.empty())
        return;
    m_LastFindName=Name;

    ListShownNodes(Root,All);
    Pane=UIDDV_GetFocusedPane(View);
    Current=(DirNode *)UIDDV_GetCurrentRow(View);

    /* Start at the row after the current one and wrap around.  If there
       isn't a current row then start at the first row. */
    Start=std::find(All.begin(),All.end(),Current)-All.begin();
    if(Start<All.size())
        Start++;
    for(n=0;n<All.size();n++)
    {
        i=(Start+n)%All.size();
        GetCell(All[i],Pane,Cell);
        if(!UITextContains(Cell.Text,Name))
            continue;
        UIDDV_GoToRow(View,Rows[All[i]]);
        return;
    }
    UIBeep();
}

/*******************************************************************************
 * NAME:
 *    DirDiff::BrowseForFolder
 *
 * SYNOPSIS:
 *    void DirDiff::BrowseForFolder(int Pane);
 *
 * PARAMETERS:
 *    Pane [I] -- The pane to change
 *
 * FUNCTION:
 *    Asks the user for a new folder for a pane and compares it.  If this
 *    replaces the folder from a patch the user is asked before any changes
 *    are lost.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    DirDiff::SetFolders()
 ******************************************************************************/
void DirDiff::BrowseForFolder(int Pane)
{
    std::vector<std::string> Paths;
    std::string Path;
    int p;

    if(Pane<0 || Pane>=NumPanes)
        return;
    Path=VFS_BasePath(Folders[Pane]);
    if(!UIOpenDirReq("Select Folder",Path) || !AskLoseChanges(Pane))
        return;
    for(p=0;p<NumPanes;p++)
        Paths.push_back(p==Pane?Path:Folders[p]);
    SetFolders(Paths);
}

/*******************************************************************************
 * NAME:
 *    DirDiff::AskLoseChanges
 *
 * SYNOPSIS:
 *    bool DirDiff::AskLoseChanges(int Pane);
 *
 * PARAMETERS:
 *    Pane [I] -- The pane that is about to go away
 *
 * FUNCTION:
 *    If the pane is a virtual folder that has changes made by the user that
 *    are only in memory, asks if it's ok to lose them.  If another tab is the
 *    owner of the virtual folder then it does the asking.
 *
 * RETURNS:
 *    true -- It's OK to continue
 *    false -- The user wants to keep the changes
 *
 * SEE ALSO:
 *    DirDiff::SetPatch(), DirDiff::RequestClose()
 ******************************************************************************/
bool DirDiff::AskLoseChanges(int Pane)
{
    std::vector<std::string> Unsaved;
    std::string List;
    std::string Path;
    unsigned int r;

    if(Holds[Pane]==NULL)
        return true;
    Path=Folders[Pane];
    if(VFS_GetOwner(Holds[Pane])==this)
        Path=VFS_GetRoot(Holds[Pane]);      // Look at all of it
    else if(VFS_GetOwner(Holds[Pane])!=NULL)
        return true;

    Unsaved=VFS_GetUnsaved(Path);
    if(Unsaved.empty())
        return true;
    for(r=0;r<Unsaved.size() && r<10;r++)
        List+="\n    "+Unsaved[r];
    if(r<Unsaved.size())
        List+="\n    ...";
    return UIAskYesNo("Lose changes?",("The changes you made to the patched "
            "copy of these files are only in memory.  To keep them copy the "
            "files to the left before closing."+List+"\n\nClose anyway and "
            "lose the changes?").c_str());
}

/*******************************************************************************
 * NAME:
 *    DirDiff::HandleCmd
 *
 * SYNOPSIS:
 *    void DirDiff::HandleCmd(e_CmdType Cmd);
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
void DirDiff::HandleCmd(e_CmdType Cmd)
{
    std::vector<DirNode *> Sel;
    std::vector<std::string> Paths;
    std::string Tmp;
    int Pane;
    unsigned int r;

    switch(Cmd)
    {
        case e_Cmd_FolderCompare:
            Sel=SelectedNodes();
            for(r=0;r<Sel.size();r++)
                RunDiffFromNode(Sel[r]);
        break;
        case e_Cmd_FolderMark:
            MarkSelected();
        break;
        case e_Cmd_FolderCompareMarked:
            CompareMarked();
        break;
        case e_Cmd_FolderCopyLeft:
        case e_Cmd_PushLeft:        // Alt+Left (the same keys as Meld)
            CopySelected(-1);
        break;
        case e_Cmd_FolderCopyRight:
        case e_Cmd_PushRight:       // Alt+Right
            CopySelected(1);
        break;
        case e_Cmd_FolderRename:
            RenameSelected();
        break;
        case e_Cmd_FolderDelete:
            DeleteSelected();
        break;
        case e_Cmd_FolderExpandAll:
            UIDDV_ExpandAll(View,true);
        break;
        case e_Cmd_FolderCollapseAll:
            UIDDV_ExpandAll(View,false);
        break;
        case e_Cmd_Refresh:
            DirCmp_ClearCache();
            Refresh();
        break;
        case e_Cmd_Stop:
            FinishScan();
        break;
        case e_Cmd_PrevChange:
            MoveToChange(-1);
        break;
        case e_Cmd_NextChange:
            MoveToChange(1);
        break;
        case e_Cmd_Find:
            FindName();
        break;
        case e_Cmd_OpenExternal:
            OpenExternal();
        break;
        case e_Cmd_CopyFullPath:
            Pane=UIDDV_GetFocusedPane(View);
            Sel=SelectedNodes();
            if(Pane>=0 && !Sel.empty())
            {
                UICopyToClipboard(OS_ToNativePath(VFS_BasePath(
                        Sel[0]->Paths[Pane])));
            }
        break;
        case e_Cmd_SwapPanes:
            if(NumPanes==2)
            {
                Paths.push_back(Folders[1]);
                Paths.push_back(Folders[0]);
                SetFolders(Paths);
            }
        break;
        case e_Cmd_FolderShowSame:
            g_Settings.FolderShowSame=!g_Settings.FolderShowSame;
            SaveSettings();
            MW->ApplySettingsToAll(SETTINGS_CHANGED_FOLDER_COMPARE);
        break;
        case e_Cmd_FolderShowNew:
            g_Settings.FolderShowNew=!g_Settings.FolderShowNew;
            SaveSettings();
            MW->ApplySettingsToAll(SETTINGS_CHANGED_FOLDER_COMPARE);
        break;
        case e_Cmd_FolderShowNewLeft:
            g_Settings.FolderShowNewLeft=!g_Settings.FolderShowNewLeft;
            SaveSettings();
            MW->ApplySettingsToAll(SETTINGS_CHANGED_FOLDER_COMPARE);
        break;
        case e_Cmd_FolderShowNewMiddle:
            g_Settings.FolderShowNewMiddle=!g_Settings.FolderShowNewMiddle;
            SaveSettings();
            MW->ApplySettingsToAll(SETTINGS_CHANGED_FOLDER_COMPARE);
        break;
        case e_Cmd_FolderShowNewRight:
            g_Settings.FolderShowNewRight=!g_Settings.FolderShowNewRight;
            SaveSettings();
            MW->ApplySettingsToAll(SETTINGS_CHANGED_FOLDER_COMPARE);
        break;
        case e_Cmd_FolderShowModified:
            g_Settings.FolderShowModified=!g_Settings.FolderShowModified;
            SaveSettings();
            MW->ApplySettingsToAll(SETTINGS_CHANGED_FOLDER_COMPARE);
        break;
        case e_Cmd_FolderIgnoreCase:
            g_Settings.FolderIgnoreCase=!g_Settings.FolderIgnoreCase;
            SaveSettings();
            MW->ApplySettingsToAll(SETTINGS_CHANGED_FOLDER_COMPARE);
        break;
        case e_Cmd_IgnoreBlankLines:
            g_Settings.IgnoreBlankLines=!g_Settings.IgnoreBlankLines;
            SaveSettings();
            MW->ApplySettingsToAll(SETTINGS_CHANGED_FILE_COMPARE);
        break;
        default:
        break;
    }
}

/*******************************************************************************
 * NAME:
 *    DirDiff::UpdateCmdStates
 *
 * SYNOPSIS:
 *    void DirDiff::UpdateCmdStates(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Enables the commands that can be used right now.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    Doc::UpdateCmdStates()
 ******************************************************************************/
void DirDiff::UpdateCmdStates(void)
{
    std::vector<DirNode *> Sel;
    bool HaveEntry;
    bool InPane;
    bool CanCopy;
    unsigned int r;
    int Pane;

    Pane=UIDDV_GetFocusedPane(View);
    Sel=SelectedNodes();
    HaveEntry=false;
    InPane=false;
    for(r=0;r<Sel.size();r++)
    {
        if(Sel[r]->Kind!=e_DirNodeKind_Entry)
            continue;
        HaveEntry=true;
        if(Pane>=0 && Sel[r]->Exists[Pane] && Sel[r]!=Root)
            InPane=true;
    }

    CanCopy=InPane && Scanner==NULL;

    EnableCmd(e_Cmd_FolderCompare,HaveEntry);
    EnableCmd(e_Cmd_FolderMark,InPane);
    EnableCmd(e_Cmd_FolderCompareMarked,InPane && Marked!=NULL);
    EnableCmd(e_Cmd_FolderCopyLeft,CanCopy && Pane>0);
    EnableCmd(e_Cmd_FolderCopyRight,CanCopy && Pane<NumPanes-1);
    EnableCmd(e_Cmd_PushLeft,CanCopy && Pane>0);
    EnableCmd(e_Cmd_PushRight,CanCopy && Pane<NumPanes-1);
    EnableCmd(e_Cmd_FolderRename,InPane && Sel.size()==1 && Scanner==NULL);
    EnableCmd(e_Cmd_FolderDelete,InPane && Scanner==NULL);
    EnableCmd(e_Cmd_FolderExpandAll,true);
    EnableCmd(e_Cmd_FolderCollapseAll,true);
    EnableCmd(e_Cmd_Refresh,true);
    EnableCmd(e_Cmd_PrevChange,true);
    EnableCmd(e_Cmd_NextChange,true);
    EnableCmd(e_Cmd_Find,true);
    EnableCmd(e_Cmd_OpenExternal,HaveEntry);
    EnableCmd(e_Cmd_CopyFullPath,InPane);
    EnableCmd(e_Cmd_SwapPanes,NumPanes==2);
    EnableCmd(e_Cmd_FolderShowSame,true);
    EnableCmd(e_Cmd_FolderShowNew,true);
    EnableCmd(e_Cmd_FolderShowNewLeft,g_Settings.FolderShowNew);
    EnableCmd(e_Cmd_FolderShowNewMiddle,g_Settings.FolderShowNew &&
            NumPanes==3);
    EnableCmd(e_Cmd_FolderShowNewRight,g_Settings.FolderShowNew);
    EnableCmd(e_Cmd_FolderShowModified,true);
    EnableCmd(e_Cmd_FolderIgnoreCase,true);
    EnableCmd(e_Cmd_IgnoreBlankLines,true);
}

/*******************************************************************************
 * NAME:
 *    DirDiff::RequestClose
 *
 * SYNOPSIS:
 *    bool DirDiff::RequestClose(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Asks before losing changes to the files from a patch (other folder
 *    comparisons can always be closed).  Any scan is stopped.
 *
 * RETURNS:
 *    true -- OK to close
 *    false -- Don't close
 *
 * SEE ALSO:
 *    DirDiff::AskLoseChanges()
 ******************************************************************************/
bool DirDiff::RequestClose(void)
{
    int p;

    for(p=0;p<NumPanes;p++)
        if(!AskLoseChanges(p))
            return false;
    StopScan();
    return true;
}

/*******************************************************************************
 * NAME:
 *    DirDiff::SettingsChanged
 *
 * SYNOPSIS:
 *    void DirDiff::SettingsChanged(unsigned int What);
 *
 * PARAMETERS:
 *    What [I] -- What kind of settings changed (SETTINGS_CHANGED_xxx bits)
 *
 * FUNCTION:
 *    Applies new settings.  The folders are only scanned again if the
 *    change affects how folders or files compare (text filters only
 *    matter if "apply text filters" is on).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void DirDiff::SettingsChanged(unsigned int What)
{
    unsigned int Rescan;

    if(What&SETTINGS_CHANGED_DISPLAY)
    {
        UIDDV_SetColumns(View,g_Settings.FolderShowSize,
                g_Settings.FolderShowModTime,
                g_Settings.FolderShowPermissions);
        UIDDV_ApplySettings(View);
    }

    Rescan=SETTINGS_CHANGED_FILE_COMPARE|SETTINGS_CHANGED_FOLDER_COMPARE;
    if(g_Settings.FolderFilterText)
        Rescan|=SETTINGS_CHANGED_TEXT_FILTERS;
    if(What&Rescan)
    {
        MakeOptions();
        Refresh();
    }
}

/*******************************************************************************
 * NAME:
 *    DirDiff::HandleEvent
 *
 * SYNOPSIS:
 *    bool DirDiff::HandleEvent(const struct UIDDVEvent *Event);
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
 *    DDV_Event()
 ******************************************************************************/
bool DirDiff::HandleEvent(const struct UIDDVEvent *Event)
{
    DirNode *Node;
    int p;

    switch(Event->EventType)
    {
        case e_UIDDVEvent_RowActivated:
            Node=(DirNode *)Event->Info.RowID;
            if(!Rows.count(Node))
                break;
            for(p=0;p<NumPanes;p++)
                if(Node->Exists[p] && Node->IsDir[p])
                    return true;    // The UI expands / collapses folders
            RunDiffFromNode(Node);
        break;
        case e_UIDDVEvent_SelectionChanged:
        case e_UIDDVEvent_FocusChanged:
            CmdStatesChanged();
        break;
        case e_UIDDVEvent_MessageButton:
            UIDDV_ClearMessage(View,Event->Info.Msg.MsgID);
        break;
        case e_UIDDVEvent_BrowseClicked:
            BrowseForFolder(Event->Pane);
        break;
        case e_UIDDVEvent_Command:
            HandleCmd(Event->Info.Cmd);
            MW->UpdateCmdStates();
        break;
        case e_UIDDVEventMAX:
        default:
            return false;
    }
    return true;
}
