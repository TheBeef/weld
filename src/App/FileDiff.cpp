/*******************************************************************************
 * FILENAME:
 *    FileDiff.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the file comparison document.  It is a port of the non
 *    GUI parts of Meld's filediff.py.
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
#include "App/FileDiff.h"
#include "App/Dialogs/Dialog_Patch.h"
#include "App/VCView.h"
#include "VC/VC.h"
#include "DirCompare/DirCompare.h"
#include "Diff/Merger.h"
#include "Diff/Myers.h"
#include "Diff/UnifiedDiff.h"
#include "OS/OSFile.h"
#include "OS/OSProcess.h"
#include "Settings/Settings.h"
#include "UI/UISystem.h"
#include "VFS/VFS.h"
#include <algorithm>
#include <math.h>
#include <sstream>

/*** DEFINES                  ***/
/* Don't do inline highlighting on chunks bigger than this */
#define INLINE_LIMIT                20000
/* Forget cached inline results when there are more than this many */
#define INLINE_CACHE_MAX            2000

/* Message bar IDs */
#define MSG_IDENTICAL               1
#define MSG_DUPLICATE               2
#define MSG_SYNCPOINTS              3
#define MSG_LOAD_ERROR              4
#define MSG_FILE_CHANGED            10      // + pane
#define MSG_FILE_DELETED            20      // + pane

/* How often (ms) the files are checked for changes on disk.  A change is
   acted on once the file has stayed the same for 2 checks (so we don't
   load a file that is still being written). */
#define DISK_CHECK_MS               750

/* The index of each action in the ActionSensitivity() array */
#define ACT_PUSH_LEFT               0
#define ACT_PUSH_RIGHT              1
#define ACT_PULL_LEFT               2
#define ACT_PULL_RIGHT              3
#define ACT_DELETE                  4
#define ACT_COPY_LEFT               5
#define ACT_COPY_RIGHT              6
#define ACT_MAX                     7

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/
static void DiskTimerCallback(uintptr_t UserData);
static void GetDiskState(const std::string &Path,
        struct FileDiff::DiskState &State);
static bool SameDiskState(const struct FileDiff::DiskState &A,
        const struct FileDiff::DiskState &B);
static std::vector<std::string> SplitKeepEnds(const std::string &Text);
static void AddCharRanges(std::vector<struct UIFDVCharRange> &Out,
        const std::u32string &Text,int FirstLine,int Start,int End);

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    FDV_Event
 *
 * SYNOPSIS:
 *    bool FDV_Event(const struct UIFDVEvent *Event);
 *
 * PARAMETERS:
 *    Event [I] -- The event from the UI
 *
 * FUNCTION:
 *    Handles events from the UI's file comparison views.  The event is
 *    passed to the FileDiff object whose pointer is in 'Event->ID'.
 *
 * RETURNS:
 *    true -- The event was handled
 *    false -- The event was not handled
 *
 * SEE ALSO:
 *    FileDiff::HandleEvent()
 ******************************************************************************/
bool FDV_Event(const struct UIFDVEvent *Event)
{
    FileDiff *FD;

    FD=(FileDiff *)Event->ID;
    if(FD==NULL)
        return false;
    return FD->HandleEvent(Event);
}

/*******************************************************************************
 * NAME:
 *    FileDiffLines::FileDiffLines
 *
 * SYNOPSIS:
 *    FileDiffLines::FileDiffLines();
 *    void FileDiffLines::Setup(FileDiff *NewOwner,int NewPane,
 *          bool NewFiltered);
 *
 * PARAMETERS:
 *    NewOwner [I] -- The file comparison that owns these lines
 *    NewPane [I] -- The pane to get lines from
 *    NewFiltered [I] -- Apply the text filters to the lines
 *
 * FUNCTION:
 *    Makes / sets up a line source for one pane.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    FileDiffLines::Reset()
 ******************************************************************************/
FileDiffLines::FileDiffLines()
{
    Owner=NULL;
    Pane=0;
    Filtered=false;
}

void FileDiffLines::Setup(FileDiff *NewOwner,int NewPane,bool NewFiltered)
{
    Owner=NewOwner;
    Pane=NewPane;
    Filtered=NewFiltered;
}

/*******************************************************************************
 * NAME:
 *    FileDiffLines::Reset
 *
 * SYNOPSIS:
 *    void FileDiffLines::Reset(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Throws away all the cached lines.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    FileDiffLines::Changed()
 ******************************************************************************/
void FileDiffLines::Reset(void)
{
    int Count;

    Count=UIFDV_GetLineCount(Owner->View,Pane);
    Cache.assign(Count,std::string());
    Dims.assign(Count,t_FilterRanges());
    Valid.assign(Count,0);
}

/*******************************************************************************
 * NAME:
 *    FileDiffLines::Changed
 *
 * SYNOPSIS:
 *    void FileDiffLines::Changed(int StartLine,int Added,int Removed);
 *
 * PARAMETERS:
 *    StartLine [I] -- The first line that changed
 *    Added [I] -- The number of lines added after it
 *    Removed [I] -- The number of lines removed after it
 *
 * FUNCTION:
 *    Updates the cache after the text was edited.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    FileDiffLines::Reset()
 ******************************************************************************/
void FileDiffLines::Changed(int StartLine,int Added,int Removed)
{
    int Count;
    int End;
    int l;

    Count=Cache.size();
    if(StartLine<0 || StartLine>=Count)
    {
        Reset();
        return;
    }
    End=std::min(StartLine+1+Removed,Count);
    Cache.erase(Cache.begin()+StartLine+1,Cache.begin()+End);
    Dims.erase(Dims.begin()+StartLine+1,Dims.begin()+End);
    Valid.erase(Valid.begin()+StartLine+1,Valid.begin()+End);
    Cache.insert(Cache.begin()+StartLine+1,Added,std::string());
    Dims.insert(Dims.begin()+StartLine+1,Added,t_FilterRanges());
    Valid.insert(Valid.begin()+StartLine+1,Added,0);
    for(l=StartLine;l<=StartLine+Added && l<(int)Valid.size();l++)
        Valid[l]=0;

    if((int)Cache.size()!=UIFDV_GetLineCount(Owner->View,Pane))
        Reset();
}

/*******************************************************************************
 * NAME:
 *    FileDiffLines::LineCount
 *
 * SYNOPSIS:
 *    int FileDiffLines::LineCount(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets the number of lines in the pane.
 *
 * RETURNS:
 *    The number of lines.
 *
 * SEE ALSO:
 *    FileDiffLines::Line()
 ******************************************************************************/
int FileDiffLines::LineCount(void)
{
    return Cache.size();
}

/*******************************************************************************
 * NAME:
 *    FileDiffLines::Fill
 *
 * SYNOPSIS:
 *    void FileDiffLines::Fill(int Index);
 *
 * PARAMETERS:
 *    Index [I] -- The line to fill in
 *
 * FUNCTION:
 *    Gets a line from the UI and filters it (if needed).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    FileDiffLines::Line()
 ******************************************************************************/
void FileDiffLines::Fill(int Index)
{
    std::string Raw;

    Raw=UIFDV_GetLineText(Owner->View,Pane,Index);
    Dims[Index].clear();
    if(Filtered && !Owner->IgnoreFilters &&
            HaveActiveFilters(Owner->TextFilters))
    {
        Cache[Index]=ApplyTextFilters(Raw,Owner->TextFilters,&Dims[Index]);
    }
    else
    {
        Cache[Index]=Raw;
    }
    Valid[Index]=1;
}

/*******************************************************************************
 * NAME:
 *    FileDiffLines::Line
 *
 * SYNOPSIS:
 *    const std::string &FileDiffLines::Line(int Index);
 *
 * PARAMETERS:
 *    Index [I] -- The line to get
 *
 * FUNCTION:
 *    Gets a line of (possibly filtered) text.
 *
 * RETURNS:
 *    The line.
 *
 * SEE ALSO:
 *    FileDiffLines::LineCount()
 ******************************************************************************/
const std::string &FileDiffLines::Line(int Index)
{
    if(Index<0 || Index>=(int)Cache.size())
        return Empty;
    if(!Valid[Index])
        Fill(Index);
    return Cache[Index];
}

/*******************************************************************************
 * NAME:
 *    FileDiffLines::DimRanges
 *
 * SYNOPSIS:
 *    const t_FilterRanges &FileDiffLines::DimRanges(int Index);
 *
 * PARAMETERS:
 *    Index [I] -- The line
 *
 * FUNCTION:
 *    Gets the byte ranges of a line that were removed by the filters.
 *
 * RETURNS:
 *    The ranges.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
const t_FilterRanges &FileDiffLines::DimRanges(int Index)
{
    static const t_FilterRanges None;

    if(Index<0 || Index>=(int)Cache.size())
        return None;
    if(!Valid[Index])
        Fill(Index);
    return Dims[Index];
}

/*******************************************************************************
 * NAME:
 *    FileDiff::FileDiff
 *
 * SYNOPSIS:
 *    FileDiff::FileDiff(MainWindow *Owner,int Panes);
 *    FileDiff::~FileDiff();
 *
 * PARAMETERS:
 *    Owner [I] -- The main window
 *    Panes [I] -- The number of panes (1-3)
 *
 * FUNCTION:
 *    Constructor / destructor.  The destructor deletes any temp files.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    FileDiff::Init()
 ******************************************************************************/
FileDiff::FileDiff(MainWindow *Owner,int NewNumPanes) : Doc(Owner)
{
    int p;

    View=NULL;
    DiskTimer=NULL;
    NumPanes=NewNumPanes;
    for(p=0;p<3;p++)
    {
        DefaultTextFileInfo(Panes[p].Info);
        Panes[p].Loaded=false;
        Panes[p].Watching=false;
        FilteredLines[p].Setup(this,p,true);
        RawLines[p].Setup(this,p,false);
    }
    Cursor.Pane=-1;
    Cursor.Line=-1;
    Cursor.Chunk=-1;
    Cursor.Prev=-1;
    Cursor.Next=-1;
    Cursor.PrevConflict=-1;
    Cursor.NextConflict=-1;
    LastFocusedPane=-1;
    AutoMerge=false;
    PromptResolve=false;
    InScrollSync=false;
    Loading=false;
    InChunkAction=false;
    ShowedIdentical=false;
    IgnoreFilters=false;
    ParentVC=NULL;
    TheDiffer.DiffsChanged=[this]() {OnDiffsChanged();};
}

FileDiff::~FileDiff()
{
    unsigned int r;

    TheDiffer.DiffsChanged=nullptr;
    if(DiskTimer!=NULL)
        UIFreeTimer(DiskTimer);
    if(View!=NULL)
        UIFDV_Free(View);
    for(r=0;r<TempFiles.size();r++)
        OS_DeleteFile(TempFiles[r]);
}

/*******************************************************************************
 * NAME:
 *    FileDiff::Init
 *
 * SYNOPSIS:
 *    bool FileDiff::Init(void);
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
 *    FileDiff::SetFiles()
 ******************************************************************************/
bool FileDiff::Init(void)
{
    View=UIFDV_Alloc(MW->GetUIWindow(),(uintptr_t)this);
    if(View==NULL)
        return false;
    UIFDV_SetNumPanes(View,NumPanes);
    ApplyViewSettings();
    CompileTextFilters();

    DiskTimer=UIAllocTimer(DiskTimerCallback,(uintptr_t)this);
    if(DiskTimer!=NULL)
        UITimerStart(DiskTimer,DISK_CHECK_MS,true);
    return true;
}

/*******************************************************************************
 * NAME:
 *    FileDiff::GetTabContent
 *
 * SYNOPSIS:
 *    t_UITabContent *FileDiff::GetTabContent(void);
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
t_UITabContent *FileDiff::GetTabContent(void)
{
    return UIFDV_GetTabContent(View);
}

/*******************************************************************************
 * NAME:
 *    FileDiff::SetFiles
 *
 * SYNOPSIS:
 *    void FileDiff::SetFiles(const std::vector<std::string> &Paths,
 *          const struct FileDiffOptions *Opts);
 *
 * PARAMETERS:
 *    Paths [I] -- The files to compare ("" for a blank pane)
 *    Opts [I] -- Extra options (NULL for none)
 *
 * FUNCTION:
 *    Loads the files and compares them.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    FileDiff::LoadPane()
 ******************************************************************************/
void FileDiff::SetFiles(const std::vector<std::string> &Paths,
        const struct FileDiffOptions *Opts)
{
    std::vector<int> Unresolved;
    std::string Merged;
    int p;

    NumPanes=std::min(3,(int)Paths.size());
    UIFDV_SetNumPanes(View,NumPanes);
    for(p=0;p<NumPanes;p++)
    {
        Panes[p].Path=Paths[p].empty()?"":VC_NormPath(Paths[p]);
        Panes[p].Label="";
    }
    if(Opts!=NULL)
    {
        for(p=0;p<NumPanes;p++)
            Panes[p].Label=Opts->Labels[p];
        MergeOutput=Opts->MergeOutput;
        AutoMerge=Opts->AutoMerge;
        PromptResolve=Opts->PromptResolve;
        TempFiles=Opts->TempFiles;
        TabLabel=Opts->TabLabel;
        ParentVC=Opts->ParentVC;
    }

    Loading=true;
    for(p=0;p<NumPanes;p++)
        LoadPane(p);
    Loading=false;
    ResetLineCaches();

    if(AutoMerge && NumPanes==3)
    {
        Merged=AutoMerge3Files(FilteredTexts(),RawTexts(),Unresolved);
        Loading=true;
        UIFDV_SetText(View,1,Merged);
        Loading=false;
        ResetLineCaches();
        UIFDV_SetPaneModified(View,1,true);
    }

    DoFullDiff();
    TheDiffer.Unresolved=Unresolved;

    /* Go to the first conflict / change */
    if(!TheDiffer.Conflicts.empty())
    {
        GoToChunk(TheDiffer.Conflicts[0],-1,true);
    }
    else
    {
        ChunkLocation Loc=TheDiffer.LocateChunk(NumPanes>1?1:0,0);
        GoToChunk(Loc.Cur>=0?Loc.Cur:Loc.Next,-1,true);
    }

    UIFDV_FocusPane(View,NumPanes<2?0:1);
    RecomputeLabels();
}

/*******************************************************************************
 * NAME:
 *    FileDiff::LoadPane
 *
 * SYNOPSIS:
 *    bool FileDiff::LoadPane(int Pane);
 *
 * PARAMETERS:
 *    Pane [I] -- The pane to load
 *
 * FUNCTION:
 *    Loads the file for a pane into the UI.
 *
 * RETURNS:
 *    true -- The file was loaded
 *    false -- There was an error (the pane is left empty)
 *
 * SEE ALSO:
 *    FileDiff::SetFiles()
 ******************************************************************************/
bool FileDiff::LoadPane(int Pane)
{
    std::string Text;
    std::string Error;
    struct UIMessage Msg;
    OSStatInfo Info;
    bool ReadOnly;
    bool WasLoading;

    WasLoading=Loading;
    Loading=true;
    Panes[Pane].Loaded=false;
    Panes[Pane].Hold=VFS_Hold(Panes[Pane].Path);
    ReadOnly=false;
    if(Panes[Pane].Path.empty())
    {
        DefaultTextFileInfo(Panes[Pane].Info);
        UIFDV_SetText(View,Pane,"");
    }
    else if(!LoadTextFile(Panes[Pane].Path,Text,Panes[Pane].Info,Error))
    {
        UIFDV_SetText(View,Pane,"");
        Msg.MsgID=MSG_LOAD_ERROR;
        Msg.Level=e_UIMsgLevel_Error;
        Msg.Primary="Could not read file "+VFS_DisplayPath(
                Panes[Pane].Path);
        Msg.Secondary=Error;
        Msg.Buttons.push_back("Hide");
        UIFDV_ShowMessage(View,Msg);
    }
    else
    {
        UIFDV_SetText(View,Pane,Text);
        Panes[Pane].Loaded=true;
        if(Panes[Pane].Info.Binary)
        {
            Msg.MsgID=MSG_LOAD_ERROR;
            Msg.Level=e_UIMsgLevel_Warning;
            Msg.Primary="File "+PaneDisplayName(Pane)+
                    " appears to be a binary file";
            Msg.Secondary="The comparison may not be useful.";
            Msg.Buttons.push_back("Hide");
            UIFDV_ShowMessage(View,Msg);
        }
        /* A virtual file can always be changed (it's only in memory) */
        if(!VFS_IsVirtual(Panes[Pane].Path) &&
                OS_Stat(Panes[Pane].Path,Info) && !(Info.Mode&0200))
        {
            ReadOnly=true;
        }
        if(std::find(TempFiles.begin(),TempFiles.end(),Panes[Pane].Path)!=
                TempFiles.end())
        {
            ReadOnly=true;
        }
    }
    UIFDV_SetPaneReadOnly(View,Pane,ReadOnly);
    UIFDV_SetPaneModified(View,Pane,false);
    UIFDV_ClearMessage(View,MSG_FILE_CHANGED+Pane);
    UIFDV_ClearMessage(View,MSG_FILE_DELETED+Pane);
    RememberDiskState(Pane);
    UIFDV_SetPaneInfo(View,Pane,(std::string(EncodingName(
            Panes[Pane].Info.Encoding))+", "+NewlineName(
            Panes[Pane].Info.Newline)+(Panes[Pane].Info.MixedNewlines?
            " (mixed)":"")).c_str());
    Loading=WasLoading;
    return Panes[Pane].Loaded;
}

/*******************************************************************************
 * NAME:
 *    FileDiff::OpenInPane
 *
 * SYNOPSIS:
 *    bool FileDiff::OpenInPane(int Pane,const std::string &Path);
 *
 * PARAMETERS:
 *    Pane [I] -- The pane to open the file in
 *    Path [I] -- The file to open
 *
 * FUNCTION:
 *    Replaces the file in a pane with another one and compares again.  If
 *    the pane has unsaved changes the user is asked first.
 *
 * RETURNS:
 *    true -- The pane was changed to the new file.  If the file could not be
 *            read the pane is empty and the user has been told.
 *    false -- The user cancelled (nothing was changed)
 *
 * SEE ALSO:
 *    FileDiff::LoadPane(), FileDiff::PathEntered()
 ******************************************************************************/
bool FileDiff::OpenInPane(int Pane,const std::string &Path)
{
    if(UIFDV_GetPaneModified(View,Pane) && !UIAskYesNo(
            "Discard unsaved changes?","This pane has unsaved "
            "changes.  Open a new file anyway?"))
    {
        return false;
    }
    Panes[Pane].Path=VC_NormPath(Path);
    Panes[Pane].Label="";
    TabLabel="";
    LoadPane(Pane);
    ResetLineCaches();
    ShowedIdentical=false;
    DoFullDiff();
    RecomputeLabels();
    return true;
}

/*******************************************************************************
 * NAME:
 *    FileDiff::PathEntered
 *
 * SYNOPSIS:
 *    void FileDiff::PathEntered(int Pane,const std::string &Path);
 *
 * PARAMETERS:
 *    Pane [I] -- The pane the path was entered for
 *    Path [I] -- What the user entered (with the OS's separators).  If this
 *                isn't a full path then it is from the folder of the file
 *                that is in the pane now.
 *
 * FUNCTION:
 *    Handles the user pressing enter in the path box above a pane.  Opens
 *    the file as if it was picked with the open button.  If there is no such
 *    file the user is told and the pane is left alone.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    FileDiff::OpenInPane()
 ******************************************************************************/
void FileDiff::PathEntered(int Pane,const std::string &Path)
{
    std::string FullPath;
    std::string VirtualPath;
    OSStatInfo Info;

    /* A custom label isn't a path, so there is nothing to open if the user
       didn't change it */
    if(Path.empty() || Path==Panes[Pane].Label)
    {
        UIFDV_FocusPane(View,Pane);
        return;
    }

    FullPath=OS_FromNativePath(Path);
    if(VFS_FromDisplayPath(Path,Panes[Pane].Path,VirtualPath))
    {
        FullPath=VirtualPath;
    }
    else if(!Panes[Pane].Path.empty() && !OS_IsAbsPath(FullPath))
    {
        /* Don't do this with a full path, the MinGW std::filesystem doesn't
           know "//server/share" is one and would add our drive to it */
        FullPath=OS_PathStr(OS_Path(OS_DirName(Panes[Pane].Path))/
                OS_Path(FullPath));
    }
    FullPath=VC_NormPath(FullPath);

    if(!VFS_Stat(FullPath,Info))
    {
        UIMsgBox(e_UIMsgBox_Error,"Open File",
                ("Could not find the file "+VFS_DisplayPath(FullPath)).
                c_str());
        return;
    }
    if(Info.IsDir)
    {
        UIMsgBox(e_UIMsgBox_Error,"Open File",
                (VFS_DisplayPath(FullPath)+" is a folder, not a file.").
                c_str());
        return;
    }
    if(OpenInPane(Pane,FullPath))
        UIFDV_FocusPane(View,Pane);
}

/*******************************************************************************
 * NAME:
 *    FileDiff::PaneDisplayName
 *
 * SYNOPSIS:
 *    std::string FileDiff::PaneDisplayName(int Pane);
 *
 * PARAMETERS:
 *    Pane [I] -- The pane
 *
 * FUNCTION:
 *    Gets the short name to show for a pane.
 *
 * RETURNS:
 *    The custom label, the file name or "<unnamed>".
 *
 * SEE ALSO:
 *    FileDiff::RecomputeLabels()
 ******************************************************************************/
std::string FileDiff::PaneDisplayName(int Pane)
{
    if(!Panes[Pane].Label.empty())
        return Panes[Pane].Label;
    if(Panes[Pane].Path.empty())
        return "<unnamed>";
    return VFS_DisplayName(Panes[Pane].Path);
}

/*******************************************************************************
 * NAME:
 *    FileDiff::RecomputeLabels
 *
 * SYNOPSIS:
 *    void FileDiff::RecomputeLabels(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Updates the pane headers and the tab label.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    FileDiff::GetLabel()
 ******************************************************************************/
void FileDiff::RecomputeLabels(void)
{
    std::string Label;
    std::string Tip;
    int p;

    for(p=0;p<NumPanes;p++)
    {
        if(!Panes[p].Label.empty())
            Label=Panes[p].Label;
        else
            Label=VFS_DisplayPath(Panes[p].Path);
        Tip=VFS_DisplayPath(Panes[p].Path);
        if(p==1 && !MergeOutput.empty())
            Tip+="\nSaves to: "+OS_ToNativePath(MergeOutput);
        UIFDV_SetPaneLabel(View,p,Label.c_str(),Tip.c_str());
    }
    LabelChanged();
}

/*******************************************************************************
 * NAME:
 *    FileDiff::GetLabel
 *
 * SYNOPSIS:
 *    std::string FileDiff::GetLabel(void);
 *    std::string FileDiff::GetToolTip(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets the tab label / tool tip.  Modified files are marked with '*'.
 *
 * RETURNS:
 *    The label / tool tip.
 *
 * SEE ALSO:
 *    FileDiff::RecomputeLabels()
 ******************************************************************************/
std::string FileDiff::GetLabel(void)
{
    std::string Ret;
    int p;

    if(View==NULL)
        return "";
    if(!TabLabel.empty())
        return TabLabel;
    for(p=0;p<NumPanes;p++)
    {
        if(p>0)
            Ret+=" \xE2\x80\x94 ";
        Ret+=PaneDisplayName(p);
        if(UIFDV_GetPaneModified(View,p))
            Ret+="*";
    }
    return Ret;
}

std::string FileDiff::GetToolTip(void)
{
    std::string Ret;
    int p;

    for(p=0;p<NumPanes;p++)
    {
        if(p>0)
            Ret+="\n";
        Ret+=Panes[p].Path.empty()?PaneDisplayName(p):
                VFS_DisplayPath(Panes[p].Path);
    }
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    FileDiff::CompileTextFilters
 *
 * SYNOPSIS:
 *    void FileDiff::CompileTextFilters(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Compiles the text filters from the settings.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void FileDiff::CompileTextFilters(void)
{
    TextFilters=CompileFilters(g_Settings.TextFilters,e_FilterKind_Regex);
}

/*******************************************************************************
 * NAME:
 *    FileDiff::ResetLineCaches
 *
 * SYNOPSIS:
 *    void FileDiff::ResetLineCaches(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Throws away all cached lines (after loading, filter changes, etc).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void FileDiff::ResetLineCaches(void)
{
    int p;

    for(p=0;p<NumPanes;p++)
    {
        FilteredLines[p].Reset();
        RawLines[p].Reset();
    }
}

/*******************************************************************************
 * NAME:
 *    FileDiff::FilteredTexts
 *
 * SYNOPSIS:
 *    DiffLineSource **FileDiff::FilteredTexts(void);
 *    DiffLineSource **FileDiff::RawTexts(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets an array of line sources (one per pane) to give to the Differ.
 *
 * RETURNS:
 *    The array (valid until the next call).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
DiffLineSource **FileDiff::FilteredTexts(void)
{
    static DiffLineSource *Texts[3];

    Texts[0]=&FilteredLines[0];
    Texts[1]=&FilteredLines[1];
    Texts[2]=&FilteredLines[2];
    return Texts;
}

DiffLineSource **FileDiff::RawTexts(void)
{
    static DiffLineSource *Texts[3];

    Texts[0]=&RawLines[0];
    Texts[1]=&RawLines[1];
    Texts[2]=&RawLines[2];
    return Texts;
}

/*******************************************************************************
 * NAME:
 *    FileDiff::DoFullDiff
 *
 * SYNOPSIS:
 *    void FileDiff::DoFullDiff(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Compares all the panes from scratch.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    FileDiff::OnTextChanged()
 ******************************************************************************/
void FileDiff::DoFullDiff(void)
{
    TheDiffer.IgnoreBlanks=g_Settings.IgnoreBlankLines;
    RefreshSyncPoints();
    TheDiffer.SetSequences(FilteredTexts(),NumPanes);
}

/*******************************************************************************
 * NAME:
 *    FileDiff::OnTextChanged
 *
 * SYNOPSIS:
 *    void FileDiff::OnTextChanged(int Pane,int StartLine,int Added,
 *          int Removed);
 *
 * PARAMETERS:
 *    Pane [I] -- The pane that was edited
 *    StartLine [I] -- The first line that changed
 *    Added [I] -- The number of line breaks added
 *    Removed [I] -- The number of line breaks removed
 *
 * FUNCTION:
 *    Updates the comparison after the user (or a chunk action) edited a
 *    pane.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    Differ::ChangeSequence()
 ******************************************************************************/
void FileDiff::OnTextChanged(int Pane,int StartLine,int Added,int Removed)
{
    unsigned int r;
    int Delta;

    if(Loading || Pane<0 || Pane>=NumPanes)
        return;

    FilteredLines[Pane].Changed(StartLine,Added,Removed);
    RawLines[Pane].Changed(StartLine,Added,Removed);

    /* Keep the sync points in step with the text */
    Delta=Added-Removed;
    for(r=0;r<SyncPoints.size();r++)
    {
        if(SyncPoints[r].Lines[Pane]>StartLine)
        {
            SyncPoints[r].Lines[Pane]=std::max(StartLine,
                    SyncPoints[r].Lines[Pane]+Delta);
        }
    }

    if(NumPanes>1)
    {
        if(!SyncPoints.empty())
        {
            /* Live updating is turned off when there are sync points */
        }
        else if(Added>0 && Removed>0)
        {
            DoFullDiff();
        }
        else
        {
            TheDiffer.ChangeSequence(Pane,StartLine,Delta,FilteredTexts());
        }
    }
    UpdateCursor(FocusedPane(true),true);
}

/*******************************************************************************
 * NAME:
 *    FileDiff::OnDiffsChanged
 *
 * SYNOPSIS:
 *    void FileDiff::OnDiffsChanged(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Called by the Differ when the differences change.  Updates all the
 *    highlighting and messages.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    FileDiff::PushHighlights()
 ******************************************************************************/
void FileDiff::OnDiffsChanged(void)
{
    if(View==NULL)
        return;
    PushHighlights();
    PushInlineHighlights();
    PushDimmedRanges();
    ShowStatusMessages();
    CmdStatesChanged();
}

/*******************************************************************************
 * NAME:
 *    FileDiff::PushHighlights
 *
 * SYNOPSIS:
 *    void FileDiff::PushHighlights(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Tells the UI which lines to highlight in each pane and what to draw
 *    in the link maps.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    FileDiff::PushInlineHighlights()
 ******************************************************************************/
void FileDiff::PushHighlights(void)
{
    std::vector<struct UIFDVLineHighlight> HL;
    std::vector<struct UIFDVLink> Links;
    std::vector<DiffChunk> Chunks;
    struct UIFDVLineHighlight H;
    struct UIFDVLink L;
    unsigned int r;
    int p;
    int Left;

    for(p=0;p<NumPanes;p++)
    {
        HL.clear();
        if(NumPanes>1)
            Chunks=TheDiffer.SingleChanges(p);
        else
            Chunks.clear();
        for(r=0;r<Chunks.size();r++)
        {
            if(!Chunks[r].Valid)
                continue;
            H.StartLine=Chunks[r].StartA;
            H.EndLine=Chunks[r].EndA;
            H.Tag=Chunks[r].Tag;
            H.Current=(Cursor.Chunk>=0 && TheDiffer.LocateChunk(p,
                    Chunks[r].StartA).Cur==Cursor.Chunk);
            HL.push_back(H);
        }
        UIFDV_SetLineHighlights(View,p,HL);
    }

    for(Left=0;Left<NumPanes-1;Left++)
    {
        Links.clear();
        Chunks=TheDiffer.PairChanges(Left,Left+1);
        for(r=0;r<Chunks.size();r++)
        {
            L.Tag=Chunks[r].Tag;
            L.StartA=Chunks[r].StartA;
            L.EndA=Chunks[r].EndA;
            L.StartB=Chunks[r].StartB;
            L.EndB=Chunks[r].EndB;
            L.Current=(Cursor.Chunk>=0 && TheDiffer.LocateChunk(Left,
                    Chunks[r].StartA).Cur==Cursor.Chunk);
            Links.push_back(L);
        }
        UIFDV_SetLinks(View,Left,Links);
    }
    UIFDV_Redraw(View);
}

/*******************************************************************************
 * NAME:
 *    FileDiff::ChunkText
 *
 * SYNOPSIS:
 *    std::string FileDiff::ChunkText(int Pane,int Start,int End);
 *
 * PARAMETERS:
 *    Pane [I] -- The pane
 *    Start [I] -- The first line
 *    End [I] -- One past the last line
 *
 * FUNCTION:
 *    Gets the raw text of some lines, including the line breaks (the last
 *    line of the file has no line break).
 *
 * RETURNS:
 *    The text.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
std::string FileDiff::ChunkText(int Pane,int Start,int End)
{
    std::string Ret;
    int Count;
    int l;

    Count=RawLines[Pane].LineCount();
    for(l=Start;l<End && l<Count;l++)
    {
        Ret+=RawLines[Pane].Line(l);
        if(l<Count-1)
            Ret+="\n";
    }
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    FileDiff::PushInlineHighlights
 *
 * SYNOPSIS:
 *    void FileDiff::PushInlineHighlights(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Works out the character level differences inside 'replace' chunks
 *    and tells the UI to highlight them.  Results are cached so editing
 *    doesn't recompute every chunk.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    FileDiff::PushHighlights()
 ******************************************************************************/
void FileDiff::PushInlineHighlights(void)
{
    const std::vector<MergedChunk> &All=TheDiffer.AllChanges();
    std::vector<struct UIFDVCharRange> Ranges[3];
    std::map<std::string,std::vector<DiffChunk> >::iterator Cached;
    std::vector<DiffChunk> Matches;
    std::vector<DiffChunk> Ops;
    std::string Text1;
    std::string TextN;
    std::string Key;
    std::u32string U1;
    std::u32string UN;
    t_MyersSeq S1;
    t_MyersSeq SN;
    unsigned int r;
    unsigned int m;
    int Side;
    int ToPane;
    bool IsStart;
    bool IsEnd;
    bool TooShort;
    int p;

    if(InlineCache.size()>INLINE_CACHE_MAX)
        InlineCache.clear();

    for(r=0;r<All.size() && NumPanes>1;r++)
    {
        for(Side=0;Side<2;Side++)
        {
            const DiffChunk &C=All[r].C[Side];
            if(!C.Valid || C.Tag!=e_ChunkTag_Replace)
                continue;
            ToPane=(Side==1)?2:0;
            Text1=ChunkText(1,C.StartA,C.EndA);
            TextN=ChunkText(ToPane,C.StartB,C.EndB);
            if(Text1.size()+TextN.size()>INLINE_LIMIT)
                continue;

            U1=UTF8ToUTF32(Text1);
            UN=UTF8ToUTF32(TextN);
            Key=Text1;
            Key+='\0';
            Key+=TextN;
            Cached=InlineCache.find(Key);
            if(Cached!=InlineCache.end())
            {
                Matches=Cached->second;
            }
            else
            {
                S1.assign(U1.begin(),U1.end());
                SN.assign(UN.begin(),UN.end());
                MyersMatcher Matcher(S1,SN,e_MyersMode_Inline);
                Ops=Matcher.GetOpcodes();
                Matches.clear();
                for(m=0;m<Ops.size();m++)
                {
                    if(Ops[m].Tag!=e_ChunkTag_Equal)
                    {
                        Matches.push_back(Ops[m]);
                        continue;
                    }
                    /* Always keep matches occurring at the start or end */
                    IsStart=(Ops[m].StartA==0 && Ops[m].StartB==0);
                    IsEnd=(Ops[m].EndA==(int)U1.size() &&
                            Ops[m].EndB==(int)UN.size());
                    if(IsStart || IsEnd)
                        continue;
                    /* Remove equal matches of size less than 3 */
                    TooShort=(Ops[m].EndA-Ops[m].StartA<3 ||
                            Ops[m].EndB-Ops[m].StartB<3);
                    if(TooShort)
                        Matches.push_back(Ops[m]);
                }
                InlineCache[Key]=Matches;
            }

            for(m=0;m<Matches.size();m++)
            {
                AddCharRanges(Ranges[1],U1,C.StartA,Matches[m].StartA,
                        Matches[m].EndA);
                AddCharRanges(Ranges[ToPane],UN,C.StartB,Matches[m].StartB,
                        Matches[m].EndB);
            }
        }
    }

    for(p=0;p<NumPanes;p++)
        UIFDV_SetInlineHighlights(View,p,Ranges[p]);
}

/*******************************************************************************
 * NAME:
 *    AddCharRanges
 *
 * SYNOPSIS:
 *    static void AddCharRanges(std::vector<struct UIFDVCharRange> &Out,
 *          const std::u32string &Text,int FirstLine,int Start,int End);
 *
 * PARAMETERS:
 *    Out [I/O] -- The list of ranges to add to
 *    Text [I] -- The text of the chunk
 *    FirstLine [I] -- The line the chunk starts on
 *    Start [I] -- The first char (offset into 'Text')
 *    End [I] -- One past the last char
 *
 * FUNCTION:
 *    Converts a range of chars in a chunk into line / column ranges
 *    (splitting it at line breaks).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    FileDiff::PushInlineHighlights()
 ******************************************************************************/
static void AddCharRanges(std::vector<struct UIFDVCharRange> &Out,
        const std::u32string &Text,int FirstLine,int Start,int End)
{
    struct UIFDVCharRange R;
    int Line;
    int LineStart;
    int Pos;

    if(Start>=End)
        return;
    Line=FirstLine;
    LineStart=0;
    for(Pos=0;Pos<=(int)Text.size();Pos++)
    {
        if(Pos==(int)Text.size() || Text[Pos]=='\n')
        {
            /* Line runs from LineStart to Pos */
            R.Line=Line;
            R.StartCol=std::max(Start,LineStart)-LineStart;
            R.EndCol=std::min(End,Pos)-LineStart;
            if(R.EndCol>R.StartCol)
                Out.push_back(R);
            if(Pos>=End)
                break;
            Line++;
            LineStart=Pos+1;
        }
    }
}

/*******************************************************************************
 * NAME:
 *    FileDiff::PushDimmedRanges
 *
 * SYNOPSIS:
 *    void FileDiff::PushDimmedRanges(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Tells the UI which text was removed by the text filters (so it can be
 *    shown dimmed).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void FileDiff::PushDimmedRanges(void)
{
    std::vector<struct UIFDVCharRange> Ranges;
    struct UIFDVCharRange R;
    unsigned int d;
    int p;
    int l;
    int Count;
    bool Active;

    Active=!IgnoreFilters && HaveActiveFilters(TextFilters);
    for(p=0;p<NumPanes;p++)
    {
        Ranges.clear();
        if(Active)
        {
            Count=FilteredLines[p].LineCount();
            for(l=0;l<Count;l++)
            {
                const t_FilterRanges &Dims=FilteredLines[p].DimRanges(l);
                if(Dims.empty())
                    continue;
                const std::string &Raw=RawLines[p].Line(l);
                for(d=0;d<Dims.size();d++)
                {
                    R.Line=l;
                    R.StartCol=UTF8CharCount(Raw,Dims[d].first);
                    R.EndCol=UTF8CharCount(Raw,Dims[d].second);
                    Ranges.push_back(R);
                }
            }
        }
        UIFDV_SetDimmedRanges(View,p,Ranges);
    }
}

/*******************************************************************************
 * NAME:
 *    FileDiff::ShowStatusMessages
 *
 * SYNOPSIS:
 *    void FileDiff::ShowStatusMessages(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Shows / hides the "Files are identical" and "File compared to itself"
 *    messages.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void FileDiff::ShowStatusMessages(void)
{
    struct UIMessage Msg;
    std::string Dup;
    bool Filters;
    bool Newlines;
    int p;
    int q;

    if(NumPanes<2)
        return;

    for(p=0;p<NumPanes && Dup.empty();p++)
        for(q=p+1;q<NumPanes;q++)
            if(!Panes[p].Path.empty() && Panes[p].Path==Panes[q].Path)
                Dup=PaneDisplayName(p);
    if(!Dup.empty())
    {
        Msg.MsgID=MSG_DUPLICATE;
        Msg.Level=e_UIMsgLevel_Warning;
        Msg.Primary="File "+Dup+" is being compared to itself";
        Msg.Buttons.push_back("Hide");
        UIFDV_ShowMessage(View,Msg);
        return;
    }

    if(!TheDiffer.SequencesIdentical())
    {
        UIFDV_ClearMessage(View,MSG_IDENTICAL);
        ShowedIdentical=false;
        return;
    }
    if(ShowedIdentical)
        return;
    ShowedIdentical=true;

    Filters=!IgnoreFilters && HaveActiveFilters(TextFilters);
    Newlines=false;
    for(p=1;p<NumPanes;p++)
        if(Panes[p].Info.Newline!=Panes[0].Info.Newline)
            Newlines=true;

    Msg.MsgID=MSG_IDENTICAL;
    Msg.Level=e_UIMsgLevel_Info;
    Msg.Primary="Files are identical";
    if(Filters)
    {
        Msg.Secondary="Text filters are being used, and may be masking "
                "differences between files. Would you like to compare the "
                "unfiltered files?";
    }
    else if(Newlines)
    {
        Msg.Primary="Files differ in line endings only";
        Msg.Secondary="Files are identical except for differing line "
                "endings:";
        for(p=0;p<NumPanes;p++)
        {
            Msg.Secondary+="\n    "+PaneDisplayName(p)+": "+
                    NewlineName(Panes[p].Info.Newline);
        }
    }
    Msg.Buttons.push_back("Hide");
    if(Filters)
        Msg.Buttons.push_back("Show without filters");
    UIFDV_ShowMessage(View,Msg);
}

/*******************************************************************************
 * NAME:
 *    FileDiff::FocusedPane
 *
 * SYNOPSIS:
 *    int FileDiff::FocusedPane(bool UseLast);
 *
 * PARAMETERS:
 *    UseLast [I] -- If no pane has the focus, use the last one that did
 *
 * FUNCTION:
 *    Gets the pane with the keyboard focus.
 *
 * RETURNS:
 *    The pane or -1 if none.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
int FileDiff::FocusedPane(bool UseLast)
{
    int Pane;

    Pane=UIFDV_GetFocusedPane(View);
    if(Pane<0 && UseLast)
    {
        Pane=LastFocusedPane;
        if(Pane<0)
            Pane=Cursor.Pane;
    }
    if(Pane>=NumPanes)
        Pane=-1;
    return Pane;
}

/*******************************************************************************
 * NAME:
 *    FileDiff::UpdateCursor
 *
 * SYNOPSIS:
 *    void FileDiff::UpdateCursor(int Pane,bool Force);
 *
 * PARAMETERS:
 *    Pane [I] -- The pane the cursor is in
 *    Force [I] -- Update even if the cursor didn't move
 *
 * FUNCTION:
 *    Works out what chunk the cursor is in and the next / previous chunks
 *    and conflicts.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    FileDiff::ActionSensitivity()
 ******************************************************************************/
void FileDiff::UpdateCursor(int Pane,bool Force)
{
    ChunkLocation Loc;
    unsigned int r;
    int Line;
    int PrevConflict;
    int NextConflict;
    bool ChunkChanged;

    if(Pane<0 || Pane>=NumPanes)
        return;

    Line=UIFDV_GetCursorLine(View,Pane);
    if(Pane==Cursor.Pane && Line==Cursor.Line && !Force)
        return;

    Loc=TheDiffer.LocateChunk(Pane,Line);
    ChunkChanged=(Loc.Cur!=Cursor.Chunk);
    Cursor.Chunk=Loc.Cur;
    Cursor.Prev=Loc.Prev;
    Cursor.Next=Loc.Next;

    PrevConflict=-1;
    NextConflict=-1;
    for(r=0;r<TheDiffer.Conflicts.size();r++)
    {
        if(Loc.Prev>=0 && TheDiffer.Conflicts[r]<=Loc.Prev)
            PrevConflict=TheDiffer.Conflicts[r];
        if(Loc.Next>=0 && TheDiffer.Conflicts[r]>=Loc.Next)
        {
            NextConflict=TheDiffer.Conflicts[r];
            break;
        }
    }
    Cursor.PrevConflict=PrevConflict;
    Cursor.NextConflict=NextConflict;
    Cursor.Pane=Pane;
    Cursor.Line=Line;

    if(ChunkChanged || Force)
        PushHighlights();
    CmdStatesChanged();
}

/*******************************************************************************
 * NAME:
 *    FileDiff::ScrollToChunkIndex
 *
 * SYNOPSIS:
 *    void FileDiff::ScrollToChunkIndex(int Index);
 *
 * PARAMETERS:
 *    Index [I] -- The chunk to show
 *
 * FUNCTION:
 *    Scrolls all panes so a chunk is on screen.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    FileDiff::GoToChunk()
 ******************************************************************************/
void FileDiff::ScrollToChunkIndex(int Index)
{
    int Starts[3];
    int p;

    TheDiffer.GetChunkStarts(Index,Starts);
    InScrollSync=true;
    for(p=0;p<NumPanes;p++)
        if(Starts[p]>=0)
            UIFDV_ScrollToLine(View,p,Starts[p],true);
    InScrollSync=false;
}

/*******************************************************************************
 * NAME:
 *    FileDiff::GoToChunk
 *
 * SYNOPSIS:
 *    void FileDiff::GoToChunk(int Target,int Pane,bool Centered);
 *
 * PARAMETERS:
 *    Target [I] -- The chunk to go to (-1 beeps)
 *    Pane [I] -- The pane to put the cursor in (-1 for the focused pane)
 *    Centered [I] -- Center the chunk on screen
 *
 * FUNCTION:
 *    Moves the cursor to a chunk and scrolls it into view.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    FileDiff::NextDiff()
 ******************************************************************************/
void FileDiff::GoToChunk(int Target,int Pane,bool Centered)
{
    DiffChunk Chunk;

    (void)Centered;
    if(Target<0)
    {
        UIBeep();
        return;
    }
    if(Pane<0)
    {
        Pane=FocusedPane(true);
        if(Pane<0)
            Pane=(NumPanes>1)?1:0;
    }
    Chunk=TheDiffer.GetChunk(Target,Pane);
    if(!Chunk.Valid)
    {
        UIBeep();
        return;
    }

    if(UIFDV_GetCursorLine(View,Pane)!=Chunk.StartA)
        UIFDV_SetCursorLine(View,Pane,Chunk.StartA);
    ScrollToChunkIndex(Target);
    UIFDV_ScrollToLine(View,Pane,Chunk.StartA,true);
    UpdateCursor(Pane,true);
}

/*******************************************************************************
 * NAME:
 *    FileDiff::NextDiff
 *
 * SYNOPSIS:
 *    void FileDiff::NextDiff(int Direction);
 *
 * PARAMETERS:
 *    Direction [I] -- 1 for the next change, -1 for the previous one
 *
 * FUNCTION:
 *    Goes to the next / previous change.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    FileDiff::GoToChunk()
 ******************************************************************************/
void FileDiff::NextDiff(int Direction)
{
    if(Cursor.Pane<0)
        UpdateCursor(FocusedPane(true)<0?(NumPanes>1?1:0):FocusedPane(true),
                true);
    GoToChunk(Direction>0?Cursor.Next:Cursor.Prev,-1,false);
}

/*******************************************************************************
 * NAME:
 *    FileDiff::ActionSensitivity
 *
 * SYNOPSIS:
 *    void FileDiff::ActionSensitivity(bool *States);
 *
 * PARAMETERS:
 *    States [O] -- An array of ACT_MAX bools to fill in
 *
 * FUNCTION:
 *    Works out which chunk actions can be done on the current chunk.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    FileDiff::UpdateCmdStates()
 ******************************************************************************/
void FileDiff::ActionSensitivity(bool *States)
{
    DiffChunk Chunk;
    DiffChunk Chunk0;
    DiffChunk Chunk2;
    int Pane;
    int a;
    bool Editable;
    bool EditLeft;
    bool EditRight;
    bool IsInsert;
    bool IsDelete;
    bool ThreeWay;
    bool LeftMid;
    bool LeftExists;
    bool RightMid;
    bool RightExists;

    for(a=0;a<ACT_MAX;a++)
        States[a]=false;

    Pane=Cursor.Pane;
    if(Pane<0 || Pane>=NumPanes || Cursor.Chunk<0 || NumPanes<2)
        return;

    ThreeWay=(NumPanes==3);
    Editable=!UIFDV_GetPaneReadOnly(View,Pane);
    EditLeft=(Pane>0 && !UIFDV_GetPaneReadOnly(View,Pane-1));
    EditRight=(Pane<NumPanes-1 && !UIFDV_GetPaneReadOnly(View,Pane+1));

    if(Pane==0 || Pane==2)
    {
        Chunk=TheDiffer.GetChunk(Cursor.Chunk,Pane);
        if(!Chunk.Valid)
            return;
        IsInsert=(Chunk.StartA==Chunk.EndA);
        IsDelete=(Chunk.StartB==Chunk.EndB);
        States[ACT_PUSH_LEFT]=EditLeft;
        States[ACT_PUSH_RIGHT]=EditRight;
        States[ACT_PULL_LEFT]=(Pane==2 && Editable && !IsDelete);
        States[ACT_PULL_RIGHT]=(Pane==0 && Editable && !IsDelete);
        States[ACT_DELETE]=(Editable && !IsInsert);
        States[ACT_COPY_LEFT]=(EditLeft && !(IsInsert || IsDelete));
        States[ACT_COPY_RIGHT]=(EditRight && !(IsInsert || IsDelete));
    }
    else
    {
        Chunk0=TheDiffer.GetChunk(Cursor.Chunk,1,0);
        if(ThreeWay)
            Chunk2=TheDiffer.GetChunk(Cursor.Chunk,1,2);
        LeftMid=(Chunk0.Valid && Chunk0.StartA!=Chunk0.EndA);
        LeftExists=(Chunk0.Valid && Chunk0.StartB!=Chunk0.EndB);
        RightMid=(Chunk2.Valid && Chunk2.StartA!=Chunk2.EndA);
        RightExists=(Chunk2.Valid && Chunk2.StartB!=Chunk2.EndB);
        States[ACT_PUSH_LEFT]=(EditLeft && (!ThreeWay || Chunk0.Valid));
        States[ACT_PUSH_RIGHT]=(EditRight && (!ThreeWay || Chunk2.Valid));
        States[ACT_PULL_LEFT]=(Editable && LeftExists);
        States[ACT_PULL_RIGHT]=(Editable && RightExists);
        States[ACT_DELETE]=(Editable && (LeftMid || RightMid));
        States[ACT_COPY_LEFT]=(EditLeft && LeftMid && LeftExists);
        States[ACT_COPY_RIGHT]=(EditRight && RightMid && RightExists);
    }

    /* If there is a chunk and there are only two panes */
    if(NumPanes==2)
    {
        States[ACT_PUSH_LEFT]=!UIFDV_GetPaneReadOnly(View,0);
        States[ACT_PUSH_RIGHT]=!UIFDV_GetPaneReadOnly(View,1);
    }
}

/*******************************************************************************
 * NAME:
 *    FileDiff::UpdateCmdStates
 *
 * SYNOPSIS:
 *    void FileDiff::UpdateCmdStates(void);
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
void FileDiff::UpdateCmdStates(void)
{
    bool Acts[ACT_MAX];
    bool AnyModified;
    bool Left;
    bool Right;
    bool Editable;
    int Pane;
    int p;

    Pane=FocusedPane(true);
    AnyModified=false;
    for(p=0;p<NumPanes;p++)
        if(UIFDV_GetPaneModified(View,p))
            AnyModified=true;
    Editable=(Pane>=0 && !UIFDV_GetPaneReadOnly(View,Pane));

    EnableCmd(e_Cmd_Save,Pane>=0 && (UIFDV_GetPaneModified(View,Pane) ||
            Panes[Pane].Path.empty()));
    EnableCmd(e_Cmd_SaveAs,Pane>=0);
    EnableCmd(e_Cmd_SaveAll,AnyModified);
    EnableCmd(e_Cmd_Revert,true);
    EnableCmd(e_Cmd_OpenExternal,Pane>=0 && !Panes[Pane].Path.empty());
    EnableCmd(e_Cmd_FormatAsPatch,NumPanes>1);
    EnableCmd(e_Cmd_Undo,Pane>=0 && UIFDV_CanUndo(View,Pane));
    EnableCmd(e_Cmd_Redo,Pane>=0 && UIFDV_CanRedo(View,Pane));
    EnableCmd(e_Cmd_Cut,Editable);
    EnableCmd(e_Cmd_Copy,Pane>=0);
    EnableCmd(e_Cmd_Paste,Editable);
    EnableCmd(e_Cmd_SelectAll,Pane>=0);
    EnableCmd(e_Cmd_Find,true);
    EnableCmd(e_Cmd_FindNext,true);
    EnableCmd(e_Cmd_FindPrevious,true);
    EnableCmd(e_Cmd_Replace,true);
    EnableCmd(e_Cmd_GoToLine,true);
    EnableCmd(e_Cmd_ZoomIn,true);
    EnableCmd(e_Cmd_ZoomOut,true);
    EnableCmd(e_Cmd_ZoomReset,true);
    EnableCmd(e_Cmd_IgnoreBlankLines,true);
    EnableCmd(e_Cmd_Refresh,true);
    EnableCmd(e_Cmd_CopyFullPath,Pane>=0 && !Panes[Pane].Path.empty());
    EnableCmd(e_Cmd_OpenFolder,Pane>=0 && !Panes[Pane].Path.empty());

    EnableCmd(e_Cmd_PrevChange,Cursor.Prev>=0);
    EnableCmd(e_Cmd_NextChange,Cursor.Next>=0);
    EnableCmd(e_Cmd_PrevConflict,Cursor.PrevConflict>=0);
    EnableCmd(e_Cmd_NextConflict,Cursor.NextConflict>=0);

    ActionSensitivity(Acts);
    EnableCmd(e_Cmd_PushLeft,Acts[ACT_PUSH_LEFT]);
    EnableCmd(e_Cmd_PushRight,Acts[ACT_PUSH_RIGHT]);
    EnableCmd(e_Cmd_PullLeft,Acts[ACT_PULL_LEFT]);
    EnableCmd(e_Cmd_PullRight,Acts[ACT_PULL_RIGHT]);
    EnableCmd(e_Cmd_DeleteChange,Acts[ACT_DELETE]);
    EnableCmd(e_Cmd_CopyLeftUp,Acts[ACT_COPY_LEFT]);
    EnableCmd(e_Cmd_CopyLeftDown,Acts[ACT_COPY_LEFT]);
    EnableCmd(e_Cmd_CopyRightUp,Acts[ACT_COPY_RIGHT]);
    EnableCmd(e_Cmd_CopyRightDown,Acts[ACT_COPY_RIGHT]);
    EnableCmd(e_Cmd_PrevPane,Pane>0);
    EnableCmd(e_Cmd_NextPane,Pane>=0 && Pane<NumPanes-1);
    EnableCmd(e_Cmd_SwapPanes,NumPanes==2);
    EnableCmd(e_Cmd_EqualPaneWidths,NumPanes>1);
    EnableCmd(e_Cmd_AddSyncPoint,NumPanes>1);
    EnableCmd(e_Cmd_ClearSyncPoints,!SyncPoints.empty());

    if(Pane>=0 && Editable)
    {
        TheDiffer.HasMergeableChanges(Pane,&Left,&Right);
        EnableCmd(e_Cmd_MergeAllLeft,Left);
        EnableCmd(e_Cmd_MergeAllRight,Right);
    }
    if(NumPanes==3 && !UIFDV_GetPaneReadOnly(View,1))
    {
        TheDiffer.HasMergeableChanges(1,&Left,&Right);
        EnableCmd(e_Cmd_MergeAll,Left || Right);
    }
}

/*******************************************************************************
 * NAME:
 *    FileDiff::GetActionChunk
 *
 * SYNOPSIS:
 *    bool FileDiff::GetActionChunk(int Src,int Dst,DiffChunk &Chunk);
 *
 * PARAMETERS:
 *    Src [I] -- The pane to take the change from
 *    Dst [I] -- The pane to apply the change to
 *    Chunk [O] -- The current chunk between the panes
 *
 * FUNCTION:
 *    Gets the current chunk as seen from 'Src' going to 'Dst'.
 *
 * RETURNS:
 *    true -- There is a chunk
 *    false -- The panes are not valid or there is no chunk
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool FileDiff::GetActionChunk(int Src,int Dst,DiffChunk &Chunk)
{
    if(Src<0 || Src>=NumPanes || Dst<0 || Dst>=NumPanes)
        return false;
    if(Cursor.Chunk<0)
        return false;
    Chunk=TheDiffer.GetChunk(Cursor.Chunk,Src,Dst);
    return Chunk.Valid;
}

/*******************************************************************************
 * NAME:
 *    FileDiff::ReplaceChunk
 *
 * SYNOPSIS:
 *    void FileDiff::ReplaceChunk(int Src,int Dst,const DiffChunk &Chunk);
 *
 * PARAMETERS:
 *    Src [I] -- The pane to copy from
 *    Dst [I] -- The pane to copy to
 *    Chunk [I] -- The chunk (A is in Src, B is in Dst)
 *
 * FUNCTION:
 *    Replaces the chunk in 'Dst' with the text from 'Src'.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    FileDiff::CopyChunk(), FileDiff::DeleteChunk()
 ******************************************************************************/
void FileDiff::ReplaceChunk(int Src,int Dst,const DiffChunk &Chunk)
{
    std::string Text;

    if(UIFDV_GetPaneReadOnly(View,Dst))
        return;
    Text=UIFDV_GetLinesText(View,Src,Chunk.StartA,Chunk.EndA);
    InChunkAction=true;
    UIFDV_BeginUserAction(View,Dst);
    UIFDV_DeleteLines(View,Dst,Chunk.StartB,Chunk.EndB,false);
    UIFDV_InsertAtLine(View,Dst,Chunk.StartB,Text);
    UIFDV_EndUserAction(View,Dst);
    UIFDV_SetCursorLine(View,Dst,Chunk.StartB);
    InChunkAction=false;
}

/*******************************************************************************
 * NAME:
 *    FileDiff::CopyChunk
 *
 * SYNOPSIS:
 *    void FileDiff::CopyChunk(int Src,int Dst,const DiffChunk &Chunk,
 *          bool CopyUp);
 *
 * PARAMETERS:
 *    Src [I] -- The pane to copy from
 *    Dst [I] -- The pane to copy to
 *    Chunk [I] -- The chunk (A is in Src, B is in Dst)
 *    CopyUp [I] -- true = insert above the chunk in Dst, false = below
 *
 * FUNCTION:
 *    Inserts the text of a chunk into the other pane (without replacing).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    FileDiff::ReplaceChunk()
 ******************************************************************************/
void FileDiff::CopyChunk(int Src,int Dst,const DiffChunk &Chunk,bool CopyUp)
{
    std::string Text;

    if(UIFDV_GetPaneReadOnly(View,Dst))
        return;
    Text=UIFDV_GetLinesText(View,Src,Chunk.StartA,Chunk.EndA);
    InChunkAction=true;
    UIFDV_BeginUserAction(View,Dst);
    if(CopyUp)
    {
        if(Chunk.EndA>=UIFDV_GetLineCount(View,Src) &&
                Chunk.StartB<UIFDV_GetLineCount(View,Dst))
        {
            Text+="\n";
        }
        UIFDV_InsertAtLine(View,Dst,Chunk.StartB,Text);
    }
    else
    {
        UIFDV_InsertAtLine(View,Dst,Chunk.EndB,Text);
    }
    UIFDV_EndUserAction(View,Dst);
    InChunkAction=false;
}

/*******************************************************************************
 * NAME:
 *    FileDiff::DeleteChunk
 *
 * SYNOPSIS:
 *    void FileDiff::DeleteChunk(int Src,const DiffChunk &Chunk);
 *
 * PARAMETERS:
 *    Src [I] -- The pane to delete from
 *    Chunk [I] -- The chunk (A is in Src)
 *
 * FUNCTION:
 *    Deletes the lines of a chunk.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    FileDiff::ReplaceChunk()
 ******************************************************************************/
void FileDiff::DeleteChunk(int Src,const DiffChunk &Chunk)
{
    if(UIFDV_GetPaneReadOnly(View,Src))
        return;
    InChunkAction=true;
    UIFDV_BeginUserAction(View,Src);
    UIFDV_DeleteLines(View,Src,Chunk.StartA,Chunk.EndA,
            Chunk.EndA>=UIFDV_GetLineCount(View,Src));
    UIFDV_EndUserAction(View,Src);
    InChunkAction=false;
}

/*******************************************************************************
 * NAME:
 *    FileDiff::DoChunkAction
 *
 * SYNOPSIS:
 *    void FileDiff::DoChunkAction(const struct UIFDVEventChunk &Info,
 *          e_UIChunkActionType Action);
 *
 * PARAMETERS:
 *    Info [I] -- The chunk from the link map ('Action' is not used)
 *    Action [I] -- What to do with the chunk
 *
 * FUNCTION:
 *    Does an action on a chunk from a link map.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    FileDiff::ChunkClicked()
 ******************************************************************************/
void FileDiff::DoChunkAction(const struct UIFDVEventChunk &Info,
        e_UIChunkActionType Action)
{
    DiffChunk Chunk;

    Chunk=DiffChunk(e_ChunkTag_Replace,Info.StartA,Info.EndA,Info.StartB,
            Info.EndB);
    switch(Action)
    {
        case e_UIChunkAction_Replace:
            ReplaceChunk(Info.FromPane,Info.ToPane,Chunk);
        break;
        case e_UIChunkAction_Delete:
            DeleteChunk(Info.FromPane,Chunk);
        break;
        case e_UIChunkAction_CopyUp:
            CopyChunk(Info.FromPane,Info.ToPane,Chunk,true);
        break;
        case e_UIChunkAction_CopyDown:
            CopyChunk(Info.FromPane,Info.ToPane,Chunk,false);
        break;
        case e_UIChunkActionMAX:
        default:
        break;
    }
}

/*******************************************************************************
 * NAME:
 *    FileDiff::ChunkClicked
 *
 * SYNOPSIS:
 *    void FileDiff::ChunkClicked(const struct UIFDVEventChunkClick &Click);
 *
 * PARAMETERS:
 *    Click [I] -- The link map button that was clicked
 *
 * FUNCTION:
 *    Handles a link map button being clicked.  The keys held down pick what
 *    happens:
 *        None -- Replace the other side with this chunk
 *        Shift -- Delete this chunk
 *        Ctrl -- Copy above the other side's chunk
 *        Ctrl+Shift -- Copy below the other side's chunk
 *    A delete button always deletes.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    FileDiff::DoChunkAction()
 ******************************************************************************/
void FileDiff::ChunkClicked(const struct UIFDVEventChunkClick &Click)
{
    e_UIChunkActionType Action;
    bool Shift;
    bool Ctrl;

    Shift=(Click.Mods&UIFDV_MOD_SHIFT)!=0;
    Ctrl=(Click.Mods&UIFDV_MOD_CONTROL)!=0;
    if(Click.IsDelete)
        Action=e_UIChunkAction_Delete;
    else if(Ctrl && Shift)
        Action=e_UIChunkAction_CopyDown;
    else if(Ctrl)
        Action=e_UIChunkAction_CopyUp;
    else if(Shift)
        Action=e_UIChunkAction_Delete;
    else
        Action=e_UIChunkAction_Replace;
    DoChunkAction(Click.Chunk,Action);
}

/*******************************************************************************
 * NAME:
 *    FileDiff::PushChange
 *
 * SYNOPSIS:
 *    void FileDiff::PushChange(int Direction);
 *    void FileDiff::PullChange(int Direction);
 *    void FileDiff::CopyChange(int Direction,bool CopyUp);
 *    void FileDiff::DeleteChange(void);
 *
 * PARAMETERS:
 *    Direction [I] -- -1 for left, 1 for right
 *    CopyUp [I] -- Copy above (true) or below (false)
 *
 * FUNCTION:
 *    The chunk actions on the current chunk.  Push sends the current
 *    pane's change to the next pane, Pull takes the next pane's change into
 *    the current pane, Copy inserts without replacing and Delete removes
 *    the change from the current pane.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    FileDiff::ReplaceChunk()
 ******************************************************************************/
void FileDiff::PushChange(int Direction)
{
    DiffChunk Chunk;
    int Src;
    int Dst;

    if(NumPanes==2)
    {
        Src=(Direction<0)?1:0;
        Dst=(Direction<0)?0:1;
    }
    else
    {
        Src=FocusedPane(true);
        Dst=Src+Direction;
    }
    if(GetActionChunk(Src,Dst,Chunk))
        ReplaceChunk(Src,Dst,Chunk);
}

void FileDiff::PullChange(int Direction)
{
    DiffChunk Chunk;
    int Src;
    int Dst;

    Dst=FocusedPane(true);
    Src=Dst+Direction;
    if(GetActionChunk(Src,Dst,Chunk))
        ReplaceChunk(Src,Dst,Chunk);
}

void FileDiff::CopyChange(int Direction,bool CopyUp)
{
    DiffChunk Chunk;
    int Src;
    int Dst;

    Src=FocusedPane(true);
    Dst=Src+Direction;
    if(GetActionChunk(Src,Dst,Chunk))
        CopyChunk(Src,Dst,Chunk,CopyUp);
}

void FileDiff::DeleteChange(void)
{
    DiffChunk Chunk;
    int Pane;

    Pane=FocusedPane(true);
    if(Pane<0 || Cursor.Chunk<0)
        return;
    Chunk=TheDiffer.GetChunk(Cursor.Chunk,Pane);
    if(Chunk.Valid)
        DeleteChunk(Pane,Chunk);
}

/*******************************************************************************
 * NAME:
 *    FileDiff::MergeAllFrom
 *
 * SYNOPSIS:
 *    void FileDiff::MergeAllFrom(int Direction);
 *    void FileDiff::MergeAll(void);
 *
 * PARAMETERS:
 *    Direction [I] -- -1 to merge from the left pane, 1 from the right
 *
 * FUNCTION:
 *    MergeAllFrom() takes all the non-conflicting changes from the next
 *    pane into the current pane.  MergeAll() merges all non-conflicting
 *    changes from both sides into the middle pane.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    Merger.h
 ******************************************************************************/
void FileDiff::MergeAllFrom(int Direction)
{
    std::string Text;
    int Src;
    int Dst;

    Dst=FocusedPane(true);
    Src=Dst+Direction;
    if(Dst<0 || Src<0 || Src>=NumPanes || UIFDV_GetPaneReadOnly(View,Dst))
        return;
    Merger M(&TheDiffer,RawTexts());
    Text=M.Merge2Files(Src,Dst);
    UIFDV_ReplaceAllText(View,Dst,Text);
    SyncScroll(Src);
}

void FileDiff::MergeAll(void)
{
    std::string Text;

    if(NumPanes!=3 || UIFDV_GetPaneReadOnly(View,1))
        return;
    Merger M(&TheDiffer,RawTexts());
    Text=M.Merge3Files(false);
    UIFDV_ReplaceAllText(View,1,Text);
    SyncScroll(0);
}

/*******************************************************************************
 * NAME:
 *    FileDiff::SyncScroll
 *
 * SYNOPSIS:
 *    void FileDiff::SyncScroll(int Master);
 *
 * PARAMETERS:
 *    Master [I] -- The pane that was scrolled
 *
 * FUNCTION:
 *    Scrolls the other panes so the matching text lines up with the pane
 *    that was scrolled.  All influence flows through the middle pane in
 *    three way comparisons.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void FileDiff::SyncScroll(int Master)
{
    static const int Influence[3][2]={{1,2},{0,2},{1,0}};
    std::vector<DiffChunk> Chunks;
    double Top;
    double Page;
    double MaxTop;
    double OTop;
    double OPage;
    double OMax;
    double SyncPoint;
    double Half;
    double TargetLine;
    double Fraction;
    double OtherLine;
    double Val;
    int MBegin;
    int MEnd;
    int OBegin;
    int OEnd;
    int k;
    int i;
    unsigned int c;

    if(InScrollSync || NumPanes<2 || Master<0 || Master>=NumPanes)
        return;
    InScrollSync=true;

    UIFDV_GetScroll(View,Master,Top,Page,MaxTop);

    /* Our normal sync point is the middle of the screen.  Near the top
       and bottom of the document it moves to the top / bottom */
    SyncPoint=0.0;
    Half=Page/2;
    if(Half>0)
    {
        SyncPoint+=0.5*std::min(1.0,Top/Half);
        SyncPoint+=0.5*std::max(0.0,(Top-(MaxTop+Page-1.5*Page))/Half);
    }
    TargetLine=Top+Page*SyncPoint;

    for(k=0;k<NumPanes-1;k++)
    {
        i=Influence[Master][k];
        if(i>=NumPanes)
            continue;

        MBegin=0;
        MEnd=UIFDV_GetLineCount(View,Master);
        OBegin=0;
        OEnd=UIFDV_GetLineCount(View,i);
        Chunks=TheDiffer.PairChanges(Master,i);
        for(c=0;c<Chunks.size();c++)
        {
            if(Chunks[c].StartA>=TargetLine)
            {
                MEnd=Chunks[c].StartA;
                OEnd=Chunks[c].StartB;
                break;
            }
            else if(Chunks[c].EndA>=TargetLine)
            {
                MBegin=Chunks[c].StartA;
                MEnd=Chunks[c].EndA;
                OBegin=Chunks[c].StartB;
                OEnd=Chunks[c].EndB;
                break;
            }
            else
            {
                MBegin=Chunks[c].EndA;
                OBegin=Chunks[c].EndB;
            }
        }

        Fraction=(TargetLine-MBegin)/((MEnd-MBegin)?(MEnd-MBegin):1);
        OtherLine=OBegin+Fraction*(OEnd-OBegin);

        UIFDV_GetScroll(View,i,OTop,OPage,OMax);
        Val=OtherLine-OPage*SyncPoint;
        Val=std::min(std::max(Val,0.0),OMax);
        UIFDV_SetScroll(View,i,Val);

        /* If we just changed the central pane, make it the master */
        if(i==1)
        {
            Master=1;
            TargetLine=OtherLine;
        }
    }
    UIFDV_Redraw(View);
    InScrollSync=false;
}

/*******************************************************************************
 * NAME:
 *    FileDiff::RefreshSyncPoints
 *
 * SYNOPSIS:
 *    void FileDiff::RefreshSyncPoints(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gives the sync points to the Differ and the UI and shows / hides the
 *    "live updating disabled" message.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    FileDiff::AddSyncPoint()
 ******************************************************************************/
void FileDiff::RefreshSyncPoints(void)
{
    t_SyncPointList Pairs[2];
    std::vector<int> Lines[3];
    std::vector<struct SyncPoint> Sorted;
    struct UIMessage Msg;
    unsigned int r;
    int p;

    Sorted=SyncPoints;
    std::sort(Sorted.begin(),Sorted.end(),[](const struct SyncPoint &a,
            const struct SyncPoint &b){return a.Lines[1]<b.Lines[1];});
    for(r=0;r<Sorted.size();r++)
    {
        Pairs[0].push_back(std::make_pair(Sorted[r].Lines[1],
                Sorted[r].Lines[0]));
        if(NumPanes==3)
        {
            Pairs[1].push_back(std::make_pair(Sorted[r].Lines[1],
                    Sorted[r].Lines[2]));
        }
        for(p=0;p<NumPanes;p++)
            Lines[p].push_back(Sorted[r].Lines[p]);
    }
    TheDiffer.SetSyncPoints(0,Pairs[0]);
    TheDiffer.SetSyncPoints(1,Pairs[1]);
    for(p=0;p<NumPanes;p++)
        UIFDV_SetSyncPoints(View,p,Lines[p]);

    if(!SyncPoints.empty())
    {
        Msg.MsgID=MSG_SYNCPOINTS;
        Msg.Level=e_UIMsgLevel_Info;
        Msg.Primary="Live comparison updating disabled";
        Msg.Secondary="Live updating of comparisons is disabled when "
                "synchronization points are active. You can still manually "
                "refresh the comparison, and live updates will resume when "
                "synchronization points are cleared.";
        UIFDV_ShowMessage(View,Msg);
    }
    else
    {
        UIFDV_ClearMessage(View,MSG_SYNCPOINTS);
    }
}

/*******************************************************************************
 * NAME:
 *    FileDiff::AddSyncPoint
 *
 * SYNOPSIS:
 *    void FileDiff::AddSyncPoint(void);
 *    void FileDiff::ClearSyncPoints(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    AddSyncPoint() adds a synchronization point that joins the cursor
 *    line in each pane.  ClearSyncPoints() removes all sync points.  The
 *    comparison is redone after.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    FileDiff::RefreshSyncPoints()
 ******************************************************************************/
void FileDiff::AddSyncPoint(void)
{
    struct SyncPoint SP;
    int p;

    for(p=0;p<3;p++)
        SP.Lines[p]=(p<NumPanes)?UIFDV_GetCursorLine(View,p):0;
    SyncPoints.push_back(SP);
    ResetLineCaches();
    DoFullDiff();
}

void FileDiff::ClearSyncPoints(void)
{
    SyncPoints.clear();
    ResetLineCaches();
    DoFullDiff();
}

/*******************************************************************************
 * NAME:
 *    FileDiff::SavePane
 *
 * SYNOPSIS:
 *    bool FileDiff::SavePane(int Pane,bool SaveAs);
 *
 * PARAMETERS:
 *    Pane [I] -- The pane to save
 *    SaveAs [I] -- Ask for a new file name
 *
 * FUNCTION:
 *    Saves a pane to its file.  A file from a patch is only saved to memory
 *    (unless it's given a new name).
 *
 * RETURNS:
 *    true -- The pane was saved
 *    false -- There was an error or the user cancelled
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool FileDiff::SavePane(int Pane,bool SaveAs)
{
    std::string Path;
    std::string Error;
    std::string Text;
    bool UsingMergeOutput;

    if(Pane<0 || Pane>=NumPanes)
        return false;

    UsingMergeOutput=(Pane==1 && !MergeOutput.empty() && !SaveAs);
    Path=UsingMergeOutput?MergeOutput:Panes[Pane].Path;
    if(SaveAs || Path.empty())
    {
        Path=VFS_BasePath(Path);
        if(!UISaveFileReq("Save File",Path))
            return false;
    }

    Text=UIFDV_GetText(View,Pane);
    if(!SaveTextFile(Path,Text,Panes[Pane].Info,Error))
    {
        UIMsgBox(e_UIMsgBox_Error,"Could not save file",
                ("Couldn't save file due to:\n"+Error).c_str());
        return false;
    }

    if(!UsingMergeOutput)
    {
        Panes[Pane].Path=VC_NormPath(Path);
        Panes[Pane].Hold=VFS_Hold(Panes[Pane].Path);
        RememberDiskState(Pane);
    }
    UIFDV_ClearMessage(View,MSG_FILE_CHANGED+Pane);
    UIFDV_SetPaneModified(View,Pane,false);
    UIFDV_SetPaneReadOnly(View,Pane,false);
    RecomputeLabels();
    MW->NotifyFileChanged(VC_NormPath(Path),this);

    if(PromptResolve && Pane==1 && ParentVC!=NULL)
    {
        if(UIAskYesNo("Mark conflict as resolved?",
                "If the conflict was resolved successfully, you may mark "
                "it as resolved now."))
        {
            ParentVC->ResolveConflict(VC_NormPath(Path));
            PromptResolve=false;
        }
    }
    CmdStatesChanged();
    return true;
}

/*******************************************************************************
 * NAME:
 *    FileDiff::AskSaveModified
 *
 * SYNOPSIS:
 *    bool FileDiff::AskSaveModified(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    If any pane is modified, asks the user if they want to save.
 *
 * RETURNS:
 *    true -- It's OK to continue (saved or discarded)
 *    false -- The user cancelled (or a save failed)
 *
 * SEE ALSO:
 *    FileDiff::RequestClose()
 ******************************************************************************/
bool FileDiff::AskSaveModified(void)
{
    std::string Names;
    int p;

    for(p=0;p<NumPanes;p++)
    {
        if(UIFDV_GetPaneModified(View,p))
            Names+="\n    "+PaneDisplayName(p);
    }
    if(Names.empty())
        return true;

    switch(UIAskSaveDiscardCancel("Save changes?",("Save changes to "
            "documents before closing?\n\nIf you don't save, changes will be "
            "permanently lost:"+Names).c_str()))
    {
        case e_UISaveChoice_Save:
            for(p=0;p<NumPanes;p++)
            {
                if(UIFDV_GetPaneModified(View,p))
                    if(!SavePane(p,false))
                        return false;
            }
            return true;
        case e_UISaveChoice_Discard:
            return true;
        case e_UISaveChoice_Cancel:
        case e_UISaveChoiceMAX:
        default:
        break;
    }
    return false;
}

/*******************************************************************************
 * NAME:
 *    FileDiff::RequestClose
 *
 * SYNOPSIS:
 *    bool FileDiff::RequestClose(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Asks to save any changes before closing.  If the file is from a patch
 *    then it is only saved to memory, so if nothing else is going to ask the
 *    user about that we do.
 *
 * RETURNS:
 *    true -- OK to close
 *    false -- Don't close
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool FileDiff::RequestClose(void)
{
    return AskSaveModified() && AskLoseChanges();
}

/*******************************************************************************
 * NAME:
 *    FileDiff::AskLoseChanges
 *
 * SYNOPSIS:
 *    bool FileDiff::AskLoseChanges(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    If a file is from a patch, has changes that are only in memory, and the
 *    folder comparison for the patch has been closed, asks if it's ok to lose
 *    the changes.
 *
 * RETURNS:
 *    true -- It's OK to continue
 *    false -- The user wants to keep the changes
 *
 * SEE ALSO:
 *    DirDiff::AskLoseChanges()
 ******************************************************************************/
bool FileDiff::AskLoseChanges(void)
{
    int p;

    for(p=0;p<NumPanes;p++)
    {
        if(Panes[p].Hold==NULL || VFS_GetOwner(Panes[p].Hold)!=NULL ||
                VFS_GetUnsaved(Panes[p].Path).empty())
        {
            continue;
        }
        if(!UIAskYesNo("Lose changes?",("The changes you saved to "+
                PaneDisplayName(p)+" are only in memory.  To keep them use "
                "Save As or copy them to the other file.\n\nClose anyway "
                "and lose the changes?").c_str()))
        {
            return false;
        }
    }
    return true;
}

/*******************************************************************************
 * NAME:
 *    FileDiff::RevertAll
 *
 * SYNOPSIS:
 *    void FileDiff::RevertAll(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Reloads all the files from disk (after confirming if anything was
 *    changed).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void FileDiff::RevertAll(void)
{
    bool Modified;
    int p;

    Modified=false;
    for(p=0;p<NumPanes;p++)
        if(UIFDV_GetPaneModified(View,p))
            Modified=true;
    if(Modified && !UIAskYesNo("Discard unsaved changes?",
            "Reverting will discard any changes you have made since the "
            "files were last saved."))
    {
        return;
    }
    Loading=true;
    for(p=0;p<NumPanes;p++)
        LoadPane(p);
    Loading=false;
    ResetLineCaches();
    ShowedIdentical=false;
    DoFullDiff();
    RecomputeLabels();
}

/*******************************************************************************
 * NAME:
 *    FileDiff::SwapPanes
 *
 * SYNOPSIS:
 *    void FileDiff::SwapPanes(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Swaps the left and right panes of a two way comparison.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void FileDiff::SwapPanes(void)
{
    std::string Text0;
    std::string Text1;
    struct PaneInfo Tmp;
    bool Mod0;
    bool Mod1;
    bool RO0;
    bool RO1;

    if(NumPanes!=2)
        return;
    Text0=UIFDV_GetText(View,0);
    Text1=UIFDV_GetText(View,1);
    Mod0=UIFDV_GetPaneModified(View,0);
    Mod1=UIFDV_GetPaneModified(View,1);
    RO0=UIFDV_GetPaneReadOnly(View,0);
    RO1=UIFDV_GetPaneReadOnly(View,1);
    Tmp=Panes[0];
    Panes[0]=Panes[1];
    Panes[1]=Tmp;

    Loading=true;
    UIFDV_SetText(View,0,Text1);
    UIFDV_SetText(View,1,Text0);
    Loading=false;
    UIFDV_SetPaneModified(View,0,Mod1);
    UIFDV_SetPaneModified(View,1,Mod0);
    UIFDV_SetPaneReadOnly(View,0,RO1);
    UIFDV_SetPaneReadOnly(View,1,RO0);
    ResetLineCaches();
    DoFullDiff();
    RecomputeLabels();
}

/*******************************************************************************
 * NAME:
 *    FileDiff::FormatAsPatch
 *
 * SYNOPSIS:
 *    void FileDiff::FormatAsPatch(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Shows the "Format as Patch" dialog.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    UnifiedDiff.h/MakeUnifiedDiff()
 ******************************************************************************/
void FileDiff::FormatAsPatch(void)
{
    RunPatchDialog(MW->GetUIWindow(),NumPanes,[this](int Side,bool Reverse)
    {
        int A;
        int B;
        std::string NameA;
        std::string NameB;

        A=(Side==0)?0:1;
        B=A+1;
        if(B>=NumPanes)
            return std::string();
        if(Reverse)
            std::swap(A,B);
        NameA=Panes[A].Path.empty()?PaneDisplayName(A):
                VFS_BasePath(Panes[A].Path);
        NameB=Panes[B].Path.empty()?PaneDisplayName(B):
                VFS_BasePath(Panes[B].Path);
        return MakeUnifiedDiff(SplitKeepEnds(UIFDV_GetText(View,A)),
                SplitKeepEnds(UIFDV_GetText(View,B)),NameA,NameB,3);
    });
}

/*******************************************************************************
 * NAME:
 *    SplitKeepEnds
 *
 * SYNOPSIS:
 *    static std::vector<std::string> SplitKeepEnds(const std::string &Text);
 *
 * PARAMETERS:
 *    Text [I] -- The text to split
 *
 * FUNCTION:
 *    Splits text into lines, keeping the "\n" on each line.
 *
 * RETURNS:
 *    The lines.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static std::vector<std::string> SplitKeepEnds(const std::string &Text)
{
    std::vector<std::string> Ret;
    size_t Start;
    size_t End;

    Start=0;
    while(Start<Text.size())
    {
        End=Text.find('\n',Start);
        if(End==std::string::npos)
        {
            Ret.push_back(Text.substr(Start));
            break;
        }
        Ret.push_back(Text.substr(Start,End-Start+1));
        Start=End+1;
    }
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    FileDiff::OpenExternal
 *
 * SYNOPSIS:
 *    void FileDiff::OpenExternal(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Opens the focused pane's file in an external editor.  The custom
 *    editor command may use {file} and {line}.  A file from a patch is
 *    opened as a read only temp copy.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void FileDiff::OpenExternal(void)
{
    std::vector<std::string> Args;
    std::istringstream In(g_Settings.CustomEditorCommand);
    std::string Word;
    std::string Line;
    std::string Path;
    size_t Pos;
    int Pane;

    Pane=FocusedPane(true);
    if(Pane<0 || Panes[Pane].Path.empty())
        return;
    Path=VFS_OpenablePath(Panes[Pane].Path);
    if(Path.empty())
    {
        UIMsgBox(e_UIMsgBox_Error,"Could not open",("Could not make a copy "
                "of "+VFS_DisplayPath(Panes[Pane].Path)).c_str());
        return;
    }
    if(g_Settings.UseSystemEditor || g_Settings.CustomEditorCommand.empty())
    {
        UIOpenExternal(Path);
        return;
    }
    Line=std::to_string(UIFDV_GetCursorLine(View,Pane)+1);
    while(In>>Word)
    {
        while((Pos=Word.find("{file}"))!=std::string::npos)
            Word.replace(Pos,6,Path);
        while((Pos=Word.find("{line}"))!=std::string::npos)
            Word.replace(Pos,6,Line);
        Args.push_back(Word);
    }
    if(g_Settings.CustomEditorCommand.find("{file}")==std::string::npos)
        Args.push_back(Path);
    if(!OS_StartDetached(Args))
    {
        UIMsgBox(e_UIMsgBox_Error,"Could not open editor",
                g_Settings.CustomEditorCommand.c_str());
    }
}

/*******************************************************************************
 * NAME:
 *    FileDiff::GoToLine
 *
 * SYNOPSIS:
 *    void FileDiff::GoToLine(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Asks for a line number and moves the cursor there.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void FileDiff::GoToLine(void)
{
    int Pane;
    int Line;

    Pane=FocusedPane(true);
    if(Pane<0)
        Pane=0;
    Line=UIFDV_GetCursorLine(View,Pane)+1;
    if(!UIAskInt("Go to Line","Line:",1,UIFDV_GetLineCount(View,Pane),Line))
        return;
    UIFDV_SetCursorLine(View,Pane,Line-1);
    UIFDV_ScrollToLine(View,Pane,Line-1,true);
    UIFDV_FocusPane(View,Pane);
}

/*******************************************************************************
 * NAME:
 *    FileDiff::FindPane
 *
 * SYNOPSIS:
 *    int FileDiff::FindPane(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets the pane that find / replace works on (the last focused pane).
 *
 * RETURNS:
 *    The pane.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
int FileDiff::FindPane(void)
{
    if(LastFocusedPane>=0 && LastFocusedPane<NumPanes)
        return LastFocusedPane;
    return (NumPanes>1)?1:0;
}

/*******************************************************************************
 * NAME:
 *    FileDiff::HandleFindBar
 *
 * SYNOPSIS:
 *    void FileDiff::HandleFindBar(e_UIFDVFindBarType What);
 *
 * PARAMETERS:
 *    What [I] -- What the user did on the find bar
 *
 * FUNCTION:
 *    Handles the user using the find bar.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    FileDiff::DoFind(), FileDiff::DoReplace()
 ******************************************************************************/
void FileDiff::HandleFindBar(e_UIFDVFindBarType What)
{
    struct UIFDVFindOptions Opts;

    UIFDV_GetFindOptions(View,Opts);
    switch(What)
    {
        case e_UIFDVFindBar_Next:
            DoFind(Opts,false);
        break;
        case e_UIFDVFindBar_Previous:
            DoFind(Opts,true);
        break;
        case e_UIFDVFindBar_Replace:
            DoReplace(Opts);
        break;
        case e_UIFDVFindBar_ReplaceAll:
            DoReplaceAll(Opts);
        break;
        case e_UIFDVFindBar_Close:
            UIFDV_HideFindBar(View);
        break;
        case e_UIFDVFindBar_Escape:
            UIFDV_HideFindBar(View);
            UIFDV_FocusPane(View,FindPane());
        break;
        case e_UIFDVFindBarMAX:
        default:
        break;
    }
}

/*******************************************************************************
 * NAME:
 *    FileDiff::FindNext
 *
 * SYNOPSIS:
 *    void FileDiff::FindNext(bool Backwards);
 *
 * PARAMETERS:
 *    Backwards [I] -- Search backwards
 *
 * FUNCTION:
 *    Handles the find next / previous commands.  If the find bar is hidden it
 *    is shown (so the user can fill it in).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    FileDiff::DoFind()
 ******************************************************************************/
void FileDiff::FindNext(bool Backwards)
{
    struct UIFDVFindOptions Opts;

    if(!UIFDV_IsFindBarVisible(View))
    {
        UIFDV_ShowFindBar(View,false,"");
        return;
    }
    UIFDV_GetFindOptions(View,Opts);
    DoFind(Opts,Backwards);
}

/*******************************************************************************
 * NAME:
 *    FileDiff::DoFind
 *
 * SYNOPSIS:
 *    bool FileDiff::DoFind(const struct UIFDVFindOptions &Opts,
 *          bool Backwards);
 *
 * PARAMETERS:
 *    Opts [I] -- What to find
 *    Backwards [I] -- Search backwards
 *
 * FUNCTION:
 *    Finds the next match in the find pane and shows how it went on the find
 *    bar.
 *
 * RETURNS:
 *    true -- A match was found (and selected)
 *    false -- No match
 *
 * SEE ALSO:
 *    FileDiff::DoReplace()
 ******************************************************************************/
bool FileDiff::DoFind(const struct UIFDVFindOptions &Opts,bool Backwards)
{
    e_UIFDVFindResultType Result;
    const char *Status;
    int Pane;

    if(Opts.FindText.empty())
        return false;

    Pane=FindPane();
    Status="";
    Result=UIFDV_FindText(View,Pane,Opts,Backwards,false);
    if(Result==e_UIFDVFindResult_NotFound && Opts.WrapAround)
    {
        Status="Wrapped";
        Result=UIFDV_FindText(View,Pane,Opts,Backwards,true);
    }
    if(Result==e_UIFDVFindResult_BadRegEx)
        Status="Invalid regular expression";
    else if(Result!=e_UIFDVFindResult_Found)
        Status="Phrase not found";
    UIFDV_SetFindStatus(View,Status);

    return Result==e_UIFDVFindResult_Found;
}

/*******************************************************************************
 * NAME:
 *    FileDiff::DoReplace
 *
 * SYNOPSIS:
 *    void FileDiff::DoReplace(const struct UIFDVFindOptions &Opts);
 *    void FileDiff::DoReplaceAll(const struct UIFDVFindOptions &Opts);
 *
 * PARAMETERS:
 *    Opts [I] -- What to find and what to replace it with
 *
 * FUNCTION:
 *    DoReplace() replaces the selected match and finds the next one.
 *    DoReplaceAll() replaces all the matches (as one undo step).
 *
 *    A regular expression can match nothing (for example "^", "$" or "z*").
 *    DoReplaceAll() inserts the new text at these matches, except for ones
 *    right after the last replacement (so ".*" only replaces a line once).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    FileDiff::DoFind()
 ******************************************************************************/
void FileDiff::DoReplace(const struct UIFDVFindOptions &Opts)
{
    int Pane;

    Pane=FindPane();
    if(UIFDV_GetPaneReadOnly(View,Pane))
        return;
    if(!UIFDV_GetSelectedText(View,Pane).empty())
        UIFDV_ReplaceSelection(View,Pane,Opts.ReplaceText);
    DoFind(Opts,false);
}

void FileDiff::DoReplaceAll(const struct UIFDVFindOptions &Opts)
{
    struct UIFDVFindOptions AllOpts;
    std::string Status;
    int Pane;
    int Count;
    int LastLine;           // Where the last replacement ended
    int LastColumn;

    Pane=FindPane();
    if(UIFDV_GetPaneReadOnly(View,Pane))
        return;

    /* Go from the start to the end once */
    AllOpts=Opts;
    AllOpts.WrapAround=false;
    UIFDV_SetCursorLine(View,Pane,0);
    UIFDV_BeginUserAction(View,Pane);
    Count=0;
    LastLine=-1;
    LastColumn=-1;
    while(DoFind(AllOpts,false))
    {
        if(UIFDV_GetSelectedText(View,Pane).empty() &&
                UIFDV_GetCursorLine(View,Pane)==LastLine &&
                UIFDV_GetCursorColumn(View,Pane)==LastColumn)
        {
            /* We would find this empty match forever, so step over it */
            if(!UIFDV_MoveCursorForward(View,Pane))
                break;
            continue;
        }
        UIFDV_ReplaceSelection(View,Pane,AllOpts.ReplaceText);
        LastLine=UIFDV_GetCursorLine(View,Pane);
        LastColumn=UIFDV_GetCursorColumn(View,Pane);
        Count++;
    }
    UIFDV_EndUserAction(View,Pane);

    Status="Replaced "+std::to_string(Count);
    UIFDV_SetFindStatus(View,Status.c_str());
}

/*******************************************************************************
 * NAME:
 *    FileDiff::HandleCmd
 *
 * SYNOPSIS:
 *    void FileDiff::HandleCmd(e_CmdType Cmd);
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
void FileDiff::HandleCmd(e_CmdType Cmd)
{
    std::string Folder;
    int Pane;
    int p;

    Pane=FocusedPane(true);
    switch(Cmd)
    {
        case e_Cmd_Save:
            SavePane(Pane,false);
        break;
        case e_Cmd_SaveAs:
            SavePane(Pane,true);
        break;
        case e_Cmd_SaveAll:
            for(p=0;p<NumPanes;p++)
                if(UIFDV_GetPaneModified(View,p))
                    SavePane(p,false);
        break;
        case e_Cmd_Revert:
            RevertAll();
        break;
        case e_Cmd_OpenExternal:
            OpenExternal();
        break;
        case e_Cmd_FormatAsPatch:
            FormatAsPatch();
        break;
        case e_Cmd_Undo:
            UIFDV_DoEditCmd(View,Pane,e_UIEditCmd_Undo);
        break;
        case e_Cmd_Redo:
            UIFDV_DoEditCmd(View,Pane,e_UIEditCmd_Redo);
        break;
        case e_Cmd_Cut:
            UIFDV_DoEditCmd(View,Pane,e_UIEditCmd_Cut);
        break;
        case e_Cmd_Copy:
            UIFDV_DoEditCmd(View,Pane,e_UIEditCmd_Copy);
        break;
        case e_Cmd_Paste:
            UIFDV_DoEditCmd(View,Pane,e_UIEditCmd_Paste);
        break;
        case e_Cmd_SelectAll:
            UIFDV_DoEditCmd(View,Pane,e_UIEditCmd_SelectAll);
        break;
        case e_Cmd_Find:
            UIFDV_ShowFindBar(View,false,Pane>=0?
                    UIFDV_GetSelectedText(View,Pane):"");
        break;
        case e_Cmd_Replace:
            UIFDV_ShowFindBar(View,true,Pane>=0?
                    UIFDV_GetSelectedText(View,Pane):"");
        break;
        case e_Cmd_FindNext:
            FindNext(false);
        break;
        case e_Cmd_FindPrevious:
            FindNext(true);
        break;
        case e_Cmd_GoToLine:
            GoToLine();
        break;
        case e_Cmd_ZoomIn:
            UIFDV_Zoom(View,1);
        break;
        case e_Cmd_ZoomOut:
            UIFDV_Zoom(View,-1);
        break;
        case e_Cmd_ZoomReset:
            UIFDV_Zoom(View,0);
        break;
        case e_Cmd_IgnoreBlankLines:
            g_Settings.IgnoreBlankLines=!g_Settings.IgnoreBlankLines;
            SaveSettings();
            MW->ApplySettingsToAll(SETTINGS_CHANGED_FILE_COMPARE);
        break;
        case e_Cmd_Refresh:
            ResetLineCaches();
            ShowedIdentical=false;
            DoFullDiff();
        break;
        case e_Cmd_PrevChange:
            NextDiff(-1);
        break;
        case e_Cmd_NextChange:
            NextDiff(1);
        break;
        case e_Cmd_PrevConflict:
            GoToChunk(Cursor.PrevConflict,Cursor.Pane,false);
        break;
        case e_Cmd_NextConflict:
            GoToChunk(Cursor.NextConflict,Cursor.Pane,false);
        break;
        case e_Cmd_PushLeft:
            PushChange(-1);
        break;
        case e_Cmd_PushRight:
            PushChange(1);
        break;
        case e_Cmd_PullLeft:
            PullChange(-1);
        break;
        case e_Cmd_PullRight:
            PullChange(1);
        break;
        case e_Cmd_CopyLeftUp:
            CopyChange(-1,true);
        break;
        case e_Cmd_CopyLeftDown:
            CopyChange(-1,false);
        break;
        case e_Cmd_CopyRightUp:
            CopyChange(1,true);
        break;
        case e_Cmd_CopyRightDown:
            CopyChange(1,false);
        break;
        case e_Cmd_DeleteChange:
            DeleteChange();
        break;
        case e_Cmd_MergeAllLeft:
            MergeAllFrom(-1);
        break;
        case e_Cmd_MergeAllRight:
            MergeAllFrom(1);
        break;
        case e_Cmd_MergeAll:
            MergeAll();
        break;
        case e_Cmd_PrevPane:
            if(Pane>0)
                UIFDV_FocusPane(View,Pane-1);
        break;
        case e_Cmd_NextPane:
            if(Pane>=0 && Pane<NumPanes-1)
                UIFDV_FocusPane(View,Pane+1);
        break;
        case e_Cmd_SwapPanes:
            SwapPanes();
        break;
        case e_Cmd_EqualPaneWidths:
            UIFDV_EqualPaneWidths(View);
        break;
        case e_Cmd_AddSyncPoint:
            AddSyncPoint();
        break;
        case e_Cmd_ClearSyncPoints:
            ClearSyncPoints();
        break;
        case e_Cmd_CopyFullPath:
            if(Pane>=0)
            {
                UICopyToClipboard(OS_ToNativePath(VFS_BasePath(
                        Panes[Pane].Path)));
            }
        break;
        case e_Cmd_OpenFolder:
            if(Pane>=0 && !Panes[Pane].Path.empty())
            {
                Folder=VFS_OpenablePath(DirCmp_DirName(Panes[Pane].Path));
                if(!Folder.empty())
                    UIOpenExternal(Folder);
                else
                    UIBeep();       // The folder is only in memory
            }
        break;
        default:
        break;
    }
}

/*******************************************************************************
 * NAME:
 *    FileDiff::ApplyViewSettings
 *
 * SYNOPSIS:
 *    void FileDiff::ApplyViewSettings(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gives the view the settings for how the editors look and work.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    FileDiff::SettingsChanged()
 ******************************************************************************/
void FileDiff::ApplyViewSettings(void)
{
    struct UIFDVSettings ViewSettings;

    ViewSettings.UseSystemFont=g_Settings.UseSystemFont;
    SplitFontSetting(g_Settings.CustomFont,ViewSettings.FontFamily,
            ViewSettings.FontSize);
    ViewSettings.IndentWidth=g_Settings.IndentWidth;
    ViewSettings.InsertSpaces=g_Settings.InsertSpacesInsteadOfTabs;
    ViewSettings.ShowLineNumbers=g_Settings.ShowLineNumbers;
    ViewSettings.ShowWhitespace=g_Settings.ShowWhitespace;
    ViewSettings.HighlightCurrentLine=g_Settings.HighlightCurrentLine;
    ViewSettings.WrapLines=g_Settings.WrapLines;
    ViewSettings.ShowOverviewMap=g_Settings.ShowOverviewMap;
    UIFDV_ApplySettings(View,ViewSettings);
}

/*******************************************************************************
 * NAME:
 *    FileDiff::SettingsChanged
 *
 * SYNOPSIS:
 *    void FileDiff::SettingsChanged(unsigned int What);
 *
 * PARAMETERS:
 *    What [I] -- What kind of settings changed (SETTINGS_CHANGED_xxx bits)
 *
 * FUNCTION:
 *    Applies new settings.  Display changes (fonts, line numbers, etc) just
 *    update the view, changes to how files compare (filters, blank lines)
 *    compare the files again.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void FileDiff::SettingsChanged(unsigned int What)
{
    if(What&SETTINGS_CHANGED_DISPLAY)
        ApplyViewSettings();

    if(What&(SETTINGS_CHANGED_FILE_COMPARE|SETTINGS_CHANGED_TEXT_FILTERS))
    {
        CompileTextFilters();
        ResetLineCaches();
        ShowedIdentical=false;
        DoFullDiff();
    }
}

/*******************************************************************************
 * NAME:
 *    FileDiff::FileChanged
 *
 * SYNOPSIS:
 *    void FileDiff::FileChanged(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The file that another tab saved
 *
 * FUNCTION:
 *    If one of our panes shows that file, checks it now (instead of waiting
 *    for the next check) so it is reloaded or the user is asked.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void FileDiff::FileChanged(const std::string &Path)
{
    int p;

    for(p=0;p<NumPanes;p++)
        if(Panes[p].Path==Path)
            CheckPaneOnDisk(p,true);
}

/*******************************************************************************
 * NAME:
 *    FileDiff::CheckDiskChanges
 *
 * SYNOPSIS:
 *    void FileDiff::CheckDiskChanges(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Called by the disk timer to check all the panes' files for changes
 *    made by other programs.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    FileDiff::CheckPaneOnDisk()
 ******************************************************************************/
void FileDiff::CheckDiskChanges(void)
{
    int p;

    for(p=0;p<NumPanes;p++)
        CheckPaneOnDisk(p,false);
}

/*******************************************************************************
 * NAME:
 *    FileDiff::RememberDiskState
 *
 * SYNOPSIS:
 *    void FileDiff::RememberDiskState(int Pane);
 *
 * PARAMETERS:
 *    Pane [I] -- The pane to remember the file of
 *
 * FUNCTION:
 *    Remembers what a pane's file looks like on disk now (after loading or
 *    saving it) so later changes can be seen.  Blank panes aren't watched.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    FileDiff::CheckPaneOnDisk()
 ******************************************************************************/
void FileDiff::RememberDiskState(int Pane)
{
    Panes[Pane].Watching=!Panes[Pane].Path.empty();
    if(!Panes[Pane].Watching)
        return;
    GetDiskState(Panes[Pane].Path,Panes[Pane].Disk);
    Panes[Pane].Seen=Panes[Pane].Disk;
}

/*******************************************************************************
 * NAME:
 *    FileDiff::CheckPaneOnDisk
 *
 * SYNOPSIS:
 *    void FileDiff::CheckPaneOnDisk(int Pane,bool Settled);
 *
 * PARAMETERS:
 *    Pane [I] -- The pane to check
 *    Settled [I] -- true = act on a change now (we know the file was
 *                   written, it was saved by another tab).  false = wait
 *                   until the file has stopped changing.
 *
 * FUNCTION:
 *    Checks if a pane's file changed on disk.  If it did:
 *        - If the pane has no unsaved changes the file is reloaded.
 *        - If it has unsaved changes the user is asked if they want to
 *          reload it (losing their changes).
 *        - If the file was deleted the user is told (the text is kept).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    FileDiff::ReloadPane()
 ******************************************************************************/
void FileDiff::CheckPaneOnDisk(int Pane,bool Settled)
{
    struct DiskState Now;
    struct UIMessage Msg;

    if(!Panes[Pane].Watching || Loading)
        return;

    GetDiskState(Panes[Pane].Path,Now);
    if(SameDiskState(Now,Panes[Pane].Disk))
    {
        Panes[Pane].Seen=Now;
        return;
    }
    if(!Settled && !SameDiskState(Now,Panes[Pane].Seen))
    {
        /* Still changing, wait for the next check */
        Panes[Pane].Seen=Now;
        return;
    }

    /* Act on this change once */
    Panes[Pane].Disk=Now;
    Panes[Pane].Seen=Now;

    if(!Now.Exists)
    {
        UIFDV_ClearMessage(View,MSG_FILE_CHANGED+Pane);
        Msg.MsgID=MSG_FILE_DELETED+Pane;
        Msg.Level=e_UIMsgLevel_Warning;
        Msg.Primary="File "+VFS_DisplayPath(Panes[Pane].Path)+
                " has been deleted";
        Msg.Secondary="The text is still shown.  Save to write it again.";
        Msg.Buttons.push_back("Hide");
        UIFDV_ShowMessage(View,Msg);
        return;
    }
    UIFDV_ClearMessage(View,MSG_FILE_DELETED+Pane);

    if(!UIFDV_GetPaneModified(View,Pane))
    {
        ReloadPane(Pane);
        return;
    }

    Msg.MsgID=MSG_FILE_CHANGED+Pane;
    Msg.Level=e_UIMsgLevel_Warning;
    Msg.Primary="File "+VFS_DisplayPath(Panes[Pane].Path)+
            (VFS_IsVirtual(Panes[Pane].Path)?" has changed":
            " has changed on disk");
    Msg.Secondary="Do you want to reload the file?  Your unsaved changes "
            "to it will be lost.";
    Msg.Buttons.push_back("Reload");
    Msg.Buttons.push_back("Hide");
    UIFDV_ShowMessage(View,Msg);
}

/*******************************************************************************
 * NAME:
 *    FileDiff::ReloadPane
 *
 * SYNOPSIS:
 *    void FileDiff::ReloadPane(int Pane);
 *
 * PARAMETERS:
 *    Pane [I] -- The pane to reload
 *
 * FUNCTION:
 *    Reloads a pane's file from disk and compares again, keeping the
 *    cursor line and scroll position.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void FileDiff::ReloadPane(int Pane)
{
    double TopLine;
    double PageLines;
    double MaxTopLine;
    int Line;

    UIFDV_GetScroll(View,Pane,TopLine,PageLines,MaxTopLine);
    Line=UIFDV_GetCursorLine(View,Pane);

    LoadPane(Pane);
    ResetLineCaches();
    ShowedIdentical=false;
    DoFullDiff();
    RecomputeLabels();

    if(Line>=0)
        UIFDV_SetCursorLine(View,Pane,Line);
    UIFDV_SetScroll(View,Pane,TopLine);
    CmdStatesChanged();
}

/*******************************************************************************
 * NAME:
 *    DiskTimerCallback
 *
 * SYNOPSIS:
 *    static void DiskTimerCallback(uintptr_t UserData);
 *
 * PARAMETERS:
 *    UserData [I] -- The FileDiff
 *
 * FUNCTION:
 *    The disk check timer went off.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    FileDiff::CheckDiskChanges()
 ******************************************************************************/
static void DiskTimerCallback(uintptr_t UserData)
{
    ((FileDiff *)UserData)->CheckDiskChanges();
}

/*******************************************************************************
 * NAME:
 *    GetDiskState
 *
 * SYNOPSIS:
 *    static void GetDiskState(const std::string &Path,
 *            struct FileDiff::DiskState &State);
 *
 * PARAMETERS:
 *    Path [I] -- The file
 *    State [O] -- What the file looks like on disk now
 *
 * FUNCTION:
 *    Gets the size, modified time, and id of a file.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    SameDiskState()
 ******************************************************************************/
static void GetDiskState(const std::string &Path,
        struct FileDiff::DiskState &State)
{
    OSStatInfo Info;

    State.Exists=VFS_Stat(Path,Info);
    State.Size=State.Exists?Info.Size:0;
    State.MTimeNS=State.Exists?Info.MTimeNS:0;
    if(State.Exists && VFS_IsVirtual(Path))
        State.MTimeNS=VFS_ContentTime(Path);
    State.Inode=State.Exists?Info.Inode:0;
}

/*******************************************************************************
 * NAME:
 *    SameDiskState
 *
 * SYNOPSIS:
 *    static bool SameDiskState(const struct FileDiff::DiskState &A,
 *            const struct FileDiff::DiskState &B);
 *
 * PARAMETERS:
 *    A [I] -- The first state
 *    B [I] -- The second state
 *
 * FUNCTION:
 *    Checks if a file looks the same on disk.
 *
 * RETURNS:
 *    true -- The same
 *    false -- The file changed
 *
 * SEE ALSO:
 *    GetDiskState()
 ******************************************************************************/
static bool SameDiskState(const struct FileDiff::DiskState &A,
        const struct FileDiff::DiskState &B)
{
    return A.Exists==B.Exists && A.Size==B.Size && A.MTimeNS==B.MTimeNS &&
            A.Inode==B.Inode;
}

/*******************************************************************************
 * NAME:
 *    FileDiff::Activated
 *
 * SYNOPSIS:
 *    void FileDiff::Activated(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Called when the tab is shown.  Puts the focus back in a pane.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void FileDiff::Activated(void)
{
    int Pane;

    Pane=LastFocusedPane;
    if(Pane<0)
        Pane=(NumPanes>1)?1:0;
    UIFDV_FocusPane(View,Pane);
}

/*******************************************************************************
 * NAME:
 *    FileDiff::HandleEvent
 *
 * SYNOPSIS:
 *    bool FileDiff::HandleEvent(const struct UIFDVEvent *Event);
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
 *    FDV_Event()
 ******************************************************************************/
bool FileDiff::HandleEvent(const struct UIFDVEvent *Event)
{
    std::string Path;
    int Pane;

    Pane=Event->Pane;
    switch(Event->EventType)
    {
        case e_UIFDVEvent_TextChanged:
            OnTextChanged(Pane,Event->Info.Text.StartLine,
                    Event->Info.Text.LinesAdded,
                    Event->Info.Text.LinesRemoved);
        break;
        case e_UIFDVEvent_CursorMoved:
            if(Pane==FocusedPane(false) || FocusedPane(false)<0)
                UpdateCursor(Pane,false);
        break;
        case e_UIFDVEvent_FocusChanged:
            LastFocusedPane=Pane;
            UpdateCursor(Pane,true);
        break;
        case e_UIFDVEvent_Scrolled:
            if(MW->LockScrolling)
                SyncScroll(Pane);
        break;
        case e_UIFDVEvent_ChunkAction:
            DoChunkAction(Event->Info.Chunk,Event->Info.Chunk.Action);
        break;
        case e_UIFDVEvent_ChunkClicked:
            ChunkClicked(Event->Info.ChunkClick);
        break;
        case e_UIFDVEvent_SaveClicked:
            SavePane(Pane,false);
        break;
        case e_UIFDVEvent_OpenClicked:
        case e_UIFDVEvent_FileDropped:
            if(Event->EventType==e_UIFDVEvent_FileDropped)
            {
                Path=Event->Info.Path;
            }
            else
            {
                Path=VFS_BasePath(Panes[Pane].Path);
                if(!UIOpenFileReq("Open File",Path))
                    break;
            }
            OpenInPane(Pane,Path);
        break;
        case e_UIFDVEvent_PathEntered:
            PathEntered(Pane,Event->Info.Path);
        break;
        case e_UIFDVEvent_ModifiedChanged:
            RecomputeLabels();
            CmdStatesChanged();
        break;
        case e_UIFDVEvent_MessageButton:
            if(Event->Info.Msg.MsgID==MSG_IDENTICAL &&
                    Event->Info.Msg.Button==1)
            {
                IgnoreFilters=true;
                ResetLineCaches();
                DoFullDiff();
            }
            else if(Event->Info.Msg.MsgID>=MSG_FILE_CHANGED &&
                    Event->Info.Msg.MsgID<MSG_FILE_CHANGED+3 &&
                    Event->Info.Msg.Button==0)
            {
                Pane=Event->Info.Msg.MsgID-MSG_FILE_CHANGED;
                if(Pane>=0 && Pane<NumPanes)
                    ReloadPane(Pane);
            }
            UIFDV_ClearMessage(View,Event->Info.Msg.MsgID);
        break;
        case e_UIFDVEvent_LinkMapWheel:
            NextDiff(Event->Info.Direction);
        break;
        case e_UIFDVEvent_LinkMapDblClick:
            UIFDV_EqualPaneWidths(View);
        break;
        case e_UIFDVEvent_FindBar:
            HandleFindBar(Event->Info.FindBar);
        break;
        case e_UIFDVEvent_Command:
            HandleCmd(Event->Info.Cmd);
            MW->UpdateCmdStates();
        break;
        case e_UIFDVEventMAX:
        default:
            return false;
    }
    return true;
}
