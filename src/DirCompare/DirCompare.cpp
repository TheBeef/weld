/*******************************************************************************
 * FILENAME:
 *    DirCompare.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the folder comparison core.  It is a port of the non
 *    GUI parts of Meld's dirdiff.py (file comparing, the canonical listing
 *    and the recursive scan).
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
#include "DirCompare/DirCompare.h"
#include "OS/OSFile.h"
#include "VFS/VFS.h"
#include <algorithm>
#include <map>
#include <set>
#include <sstream>
#include <stdlib.h>

/*** DEFINES                  ***/
/* How many bytes to look at when checking if a file is binary */
#define BINARY_CHECK_SIZE           4096

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/
struct CacheStat
{
    bool IsDir;
    bool IsReg;
    int64_t Size;
    int64_t MTimeNS;

    bool operator==(const CacheStat &o) const
    {
        return IsDir==o.IsDir && IsReg==o.IsReg && Size==o.Size &&
                MTimeNS==o.MTimeNS;
    }
};

struct CacheResult
{
    std::vector<CacheStat> Stats;
    e_DirCmpResultType Result;
};

/* Multi-pane lists with canonicalised matching and error detection */
class CanonicalListing
{
    public:
        std::vector<std::string> Errors;
        std::vector<std::string> Whitespace;

        CanonicalListing(int Panes,const DirCmpOptions &Opts);
        void Add(int Pane,const std::string &Item);
        std::vector<std::vector<std::string> > Get(void);

    private:
        int NumPanes;
        bool IgnoreCase;
        std::map<std::string,std::vector<std::string> > Items;
        std::map<std::string,std::string> StrippedItems;
};

/*** FUNCTION PROTOTYPES      ***/
static std::string NormalizeText(const std::string &Data,bool IgnoreBlank,
        const std::vector<FilterEntry> *Filters);
static std::string LowerCase(const std::string &Str);
static std::string StripSpaces(const std::string &Str);

/*** VARIABLE DEFINITIONS     ***/
static std::map<std::string,CacheResult> m_CompareCache;

/*******************************************************************************
 * NAME:
 *    DirCmp_NewNode
 *
 * SYNOPSIS:
 *    DirNode *DirCmp_NewNode(DirNode *Parent,e_DirNodeKindType Kind);
 *
 * PARAMETERS:
 *    Parent [I] -- The parent node (NULL for the root).  The new node is
 *                  added to the end of the parent's children.
 *    Kind [I] -- What kind of node this is
 *
 * FUNCTION:
 *    Makes a new tree node.
 *
 * RETURNS:
 *    The new node.
 *
 * SEE ALSO:
 *    DirCmp_FreeNode()
 ******************************************************************************/
DirNode *DirCmp_NewNode(DirNode *Parent,e_DirNodeKindType Kind)
{
    DirNode *Node;
    int p;

    Node=new DirNode;
    Node->Parent=Parent;
    Node->Kind=Kind;
    for(p=0;p<DIRCMP_MAX_PANES;p++)
    {
        Node->State[p]=e_FileState_NonExist;
        Node->Exists[p]=false;
        Node->IsDir[p]=false;
        Node->IsLink[p]=false;
        Node->Size[p]=-1;
        Node->MTime[p]=0;
        Node->Perms[p]=0;
    }
    Node->Different=false;
    Node->Expand=false;
    Node->UIData=NULL;
    if(Parent!=NULL)
        Parent->Children.push_back(Node);
    return Node;
}

/*******************************************************************************
 * NAME:
 *    DirCmp_FreeNode
 *
 * SYNOPSIS:
 *    void DirCmp_FreeNode(DirNode *Node);
 *
 * PARAMETERS:
 *    Node [I] -- The node to free
 *
 * FUNCTION:
 *    Frees a node and all its children.  This does not remove it from its
 *    parent (see DirCmp_RemoveNode()).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    DirCmp_NewNode(), DirCmp_RemoveNode()
 ******************************************************************************/
void DirCmp_FreeNode(DirNode *Node)
{
    DirCmp_ClearChildren(Node);
    delete Node;
}

/*******************************************************************************
 * NAME:
 *    DirCmp_ClearChildren
 *
 * SYNOPSIS:
 *    void DirCmp_ClearChildren(DirNode *Node);
 *
 * PARAMETERS:
 *    Node [I] -- The node to clear
 *
 * FUNCTION:
 *    Frees all the children of a node.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    DirCmp_FreeNode()
 ******************************************************************************/
void DirCmp_ClearChildren(DirNode *Node)
{
    unsigned int r;

    for(r=0;r<Node->Children.size();r++)
        DirCmp_FreeNode(Node->Children[r]);
    Node->Children.clear();
}

/*******************************************************************************
 * NAME:
 *    DirCmp_RemoveNode
 *
 * SYNOPSIS:
 *    void DirCmp_RemoveNode(DirNode *Node);
 *
 * PARAMETERS:
 *    Node [I] -- The node to remove
 *
 * FUNCTION:
 *    Removes a node from its parent and frees it.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    DirCmp_FreeNode()
 ******************************************************************************/
void DirCmp_RemoveNode(DirNode *Node)
{
    std::vector<DirNode *>::iterator i;

    if(Node->Parent!=NULL)
    {
        i=std::find(Node->Parent->Children.begin(),
                Node->Parent->Children.end(),Node);
        if(i!=Node->Parent->Children.end())
            Node->Parent->Children.erase(i);
    }
    DirCmp_FreeNode(Node);
}

/*******************************************************************************
 * NAME:
 *    DirCmp_JoinPath
 *
 * SYNOPSIS:
 *    std::string DirCmp_JoinPath(const std::string &Dir,
 *          const std::string &Name);
 *    std::string DirCmp_BaseName(const std::string &Path);
 *    std::string DirCmp_DirName(const std::string &Path);
 *
 * PARAMETERS:
 *    Dir [I] -- The folder
 *    Name [I] -- The name to add to the folder
 *    Path [I] -- The path to split
 *
 * FUNCTION:
 *    Path helpers.  JoinPath() adds a name to a folder, BaseName() gets
 *    the last part of a path and DirName() gets everything but the last
 *    part.
 *
 * RETURNS:
 *    The new path.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
std::string DirCmp_JoinPath(const std::string &Dir,const std::string &Name)
{
    if(Dir.empty())
        return Name;
    if(Dir.back()=='/' || Dir.back()=='\\')
        return Dir+Name;
    return Dir+OS_PathSep()+Name;
}

std::string DirCmp_BaseName(const std::string &Path)
{
    return OS_BaseName(Path);
}

std::string DirCmp_DirName(const std::string &Path)
{
    return OS_DirName(Path);
}

/*******************************************************************************
 * NAME:
 *    DirCmp_ClearCache
 *
 * SYNOPSIS:
 *    void DirCmp_ClearCache(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Forgets all the cached file compare results.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    DirCmp_FilesSame()
 ******************************************************************************/
void DirCmp_ClearCache(void)
{
    m_CompareCache.clear();
}

/*******************************************************************************
 * NAME:
 *    DirCmp_FilesSame
 *
 * SYNOPSIS:
 *    e_DirCmpResultType DirCmp_FilesSame(
 *          const std::vector<std::string> &Files,const DirCmpOptions &Opts,
 *          const std::vector<FilterEntry> &TextFilters);
 *
 * PARAMETERS:
 *    Files [I] -- The paths of the files to compare
 *    Opts [I] -- The comparison options
 *    TextFilters [I] -- The text filters (used if Opts.ApplyTextFilters)
 *
 * FUNCTION:
 *    Works out if a list of files are the same.
 *
 * RETURNS:
 *    e_DirCmpResult_Same -- The files are the same
 *    e_DirCmpResult_SameFiltered -- The files are the same after filtering
 *    e_DirCmpResult_DodgySame -- The files are superficially the same
 *                                (type, size, mtime)
 *    e_DirCmpResult_DodgyDifferent -- The files are superficially different
 *    e_DirCmpResult_Different -- The files are different
 *    e_DirCmpResult_FileError -- There was a problem reading the files
 *
 * SEE ALSO:
 *    DirCmp_UpdateNodeState()
 ******************************************************************************/
e_DirCmpResultType DirCmp_FilesSame(const std::vector<std::string> &Files,
        const DirCmpOptions &Opts,const std::vector<FilterEntry> &TextFilters)
{
    std::vector<OSStatInfo> Stats;
    std::vector<CacheStat> CStats;
    std::vector<std::string> Contents;
    OSStatInfo Info;
    CacheStat CS;
    CacheResult CR;
    std::string Key;
    std::string Normal0;
    std::string NormalX;
    e_DirCmpResultType Result;
    bool NeedContents;
    bool AllDirs;
    bool AllReg;
    bool SameSize;
    bool IsBin;
    bool AllSame;
    unsigned int r;
    unsigned int f;
    int64_t T1;
    int64_t T2;
    const std::vector<FilterEntry> *Filters;
    std::map<std::string,CacheResult>::iterator CacheIt;

    if(Files.empty())
        return e_DirCmpResult_Same;

    AllSame=true;
    for(r=1;r<Files.size();r++)
        if(Files[r]!=Files[0])
            AllSame=false;
    if(AllSame)
        return e_DirCmpResult_Same;

    for(r=0;r<Files.size();r++)
    {
        if(!VFS_Stat(Files[r],Info))
            return e_DirCmpResult_FileError;
        Stats.push_back(Info);
        CS.IsDir=Info.IsDir;
        CS.IsReg=Info.IsReg;
        CS.Size=Info.Size;
        CS.MTimeNS=Info.MTimeNS;
        CStats.push_back(CS);
    }

    /* A file the patch didn't change is the same file on the disk, so there
       is no need to read it */
    AllSame=true;
    for(r=1;r<Files.size();r++)
        if(!VFS_SameDiskFile(Files[r],Files[0]))
            AllSame=false;
    if(AllSame)
        return e_DirCmpResult_Same;

    Filters=(Opts.ApplyTextFilters && HaveActiveFilters(TextFilters))?
            &TextFilters:NULL;
    NeedContents=Opts.IgnoreBlankLines || Filters!=NULL;

    /* If all entries are directories, they are considered to be the same */
    AllDirs=true;
    AllReg=true;
    for(r=0;r<Stats.size();r++)
    {
        if(!Stats[r].IsDir)
            AllDirs=false;
        if(!Stats[r].IsReg)
            AllReg=false;
    }
    if(AllDirs)
        return e_DirCmpResult_Same;

    /* If any entries are not regular files, consider them different */
    if(!AllReg)
        return e_DirCmpResult_Different;

    /* Compare files superficially if the options tells us to */
    if(Opts.ShallowComparison)
    {
        for(r=1;r<Stats.size();r++)
        {
            if(Stats[r].Size!=Stats[0].Size)
                return e_DirCmpResult_Different;
            if(Opts.TimeResolutionNS==-1)
                continue;
            T1=Stats[r].MTimeNS;
            T2=Stats[0].MTimeNS;
            if(llabs(T1-T2)>2000000000LL)
                return e_DirCmpResult_Different;
            if(Opts.TimeResolutionNS>0 && T1/Opts.TimeResolutionNS!=
                    T2/Opts.TimeResolutionNS)
            {
                return e_DirCmpResult_Different;
            }
        }
        return e_DirCmpResult_DodgySame;
    }

    SameSize=true;
    for(r=1;r<Stats.size();r++)
        if(Stats[r].Size!=Stats[0].Size)
            SameSize=false;

    /* If there are no text filters, unequal sizes imply a difference */
    if(!NeedContents && !SameSize)
        return e_DirCmpResult_Different;

    /* Check the cache before doing the expensive comparison */
    for(r=0;r<Files.size();r++)
        Key+=Files[r]+'\0';
    Key+=NeedContents?"1":"0";
    Key+=Opts.IgnoreBlankLines?"1":"0";
    if(Filters!=NULL)
    {
        for(f=0;f<Filters->size();f++)
            if((*Filters)[f].Active)
                Key+=(*Filters)[f].Pattern+'\0';
    }
    CacheIt=m_CompareCache.find(Key);
    if(CacheIt!=m_CompareCache.end() && CacheIt->second.Stats==CStats)
        return CacheIt->second.Result;

    /* Read the files and compare */
    IsBin=false;
    for(r=0;r<Files.size();r++)
    {
        std::string Data;
        if(!VFS_ReadWholeFile(Files[r],Data))
            return e_DirCmpResult_FileError;
        if(Data.substr(0,BINARY_CHECK_SIZE).find('\0')!=std::string::npos)
            IsBin=true;
        Contents.push_back(Data);
    }

    Result=e_DirCmpResult_Same;
    if(SameSize)
    {
        for(r=1;r<Contents.size();r++)
            if(Contents[r]!=Contents[0])
                Result=e_DirCmpResult_Different;
    }
    else
    {
        Result=e_DirCmpResult_Different;
    }

    /* Normalize and compare files again */
    if(Result==e_DirCmpResult_Different && NeedContents && !IsBin)
    {
        Normal0=NormalizeText(Contents[0],Opts.IgnoreBlankLines,Filters);
        Result=e_DirCmpResult_SameFiltered;
        for(r=1;r<Contents.size();r++)
        {
            NormalX=NormalizeText(Contents[r],Opts.IgnoreBlankLines,Filters);
            if(NormalX!=Normal0)
            {
                Result=e_DirCmpResult_Different;
                break;
            }
        }
    }

    CR.Stats=CStats;
    CR.Result=Result;
    m_CompareCache[Key]=CR;
    return Result;
}

/*******************************************************************************
 * NAME:
 *    NormalizeText
 *
 * SYNOPSIS:
 *    static std::string NormalizeText(const std::string &Data,
 *          bool IgnoreBlank,const std::vector<FilterEntry> *Filters);
 *
 * PARAMETERS:
 *    Data [I] -- The file contents
 *    IgnoreBlank [I] -- Remove blank lines
 *    Filters [I] -- The text filters to apply (NULL for none)
 *
 * FUNCTION:
 *    Normalizes the contents of a file so line ending differences, blank
 *    lines and filtered text are ignored.
 *
 * RETURNS:
 *    The normalized text.
 *
 * SEE ALSO:
 *    DirCmp_FilesSame()
 ******************************************************************************/
static std::string NormalizeText(const std::string &Data,bool IgnoreBlank,
        const std::vector<FilterEntry> *Filters)
{
    std::vector<std::string> Lines;
    std::string Ret;
    std::string Line;
    size_t Pos;
    size_t Len;
    unsigned int r;
    bool First;

    /* Split on \n, \r and \r\n (the same as bytes.splitlines()) */
    Pos=0;
    Len=Data.size();
    while(Pos<Len)
    {
        size_t e=Pos;
        while(e<Len && Data[e]!='\n' && Data[e]!='\r')
            e++;
        Lines.push_back(Data.substr(Pos,e-Pos));
        if(e<Len && Data[e]=='\r' && e+1<Len && Data[e+1]=='\n')
            e++;
        Pos=e+1;
    }

    First=true;
    for(r=0;r<Lines.size();r++)
    {
        Line=Lines[r];
        if(IgnoreBlank && Line.empty())
            continue;
        if(Filters!=NULL)
        {
            Line=ApplyTextFilters(Line,*Filters,NULL);
            /* Re-remove blank lines in case filtering made more */
            if(IgnoreBlank && Line.empty())
                continue;
        }
        if(!First)
            Ret+="\n";
        Ret+=Line;
        First=false;
    }
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    DirCmp_UpdateNodeState
 *
 * SYNOPSIS:
 *    bool DirCmp_UpdateNodeState(DirNode *Node,int NumPanes,
 *          const DirCmpOptions &Opts,
 *          const std::vector<FilterEntry> &TextFilters,bool IsRoot);
 *
 * PARAMETERS:
 *    Node [I/O] -- The node to update
 *    NumPanes [I] -- The number of folders being compared
 *    Opts [I] -- The comparison options
 *    TextFilters [I] -- The text filters
 *    IsRoot [I] -- Is this the root node (show the full path)
 *
 * FUNCTION:
 *    Updates the state, size, time and permissions of a tree node from the
 *    file system.
 *
 * RETURNS:
 *    true -- The entries are different
 *    false -- The entries are the same
 *
 * SEE ALSO:
 *    DirCmp_FilesSame()
 ******************************************************************************/
bool DirCmp_UpdateNodeState(DirNode *Node,int NumPanes,
        const DirCmpOptions &Opts,const std::vector<FilterEntry> &TextFilters,
        bool IsRoot)
{
    OSStatInfo Stats[DIRCMP_MAX_PANES];
    OSStatInfo LStat;
    bool Have[DIRCMP_MAX_PANES];
    std::vector<std::string> Files;
    std::vector<std::string> Present;
    e_DirCmpResultType AllSameRes;
    e_DirCmpResultType AllPresentSame;
    e_FileStateType State;
    bool AllHave;
    bool AnyDir;
    int j;

    AllHave=true;
    AnyDir=false;
    for(j=0;j<NumPanes;j++)
    {
        Have[j]=VFS_Stat(Node->Paths[j],Stats[j]);
        if(!Have[j])
            AllHave=false;
        else
            Present.push_back(Node->Paths[j]);
        Files.push_back(Node->Paths[j]);
        Node->IsLink[j]=VFS_LStat(Node->Paths[j],LStat) && LStat.IsLink;
        if(Have[j] && Stats[j].IsDir)
            AnyDir=true;
    }

    if(AllHave)
    {
        AllSameRes=DirCmp_FilesSame(Files,Opts,TextFilters);
        AllPresentSame=AllSameRes;
    }
    else
    {
        AllSameRes=e_DirCmpResult_Different;
        AllPresentSame=DirCmp_FilesSame(Present,Opts,TextFilters);
    }

    if(AllSameRes==e_DirCmpResult_Same ||
            AllSameRes==e_DirCmpResult_DodgySame)
    {
        State=e_FileState_Normal;
    }
    else if(AllSameRes==e_DirCmpResult_SameFiltered)
    {
        State=e_FileState_NoChange;
    }
    else if(AllPresentSame==e_DirCmpResult_Same ||
            AllPresentSame==e_DirCmpResult_SameFiltered ||
            AllPresentSame==e_DirCmpResult_DodgySame)
    {
        State=e_FileState_New;
    }
    else if(AllSameRes==e_DirCmpResult_FileError ||
            AllPresentSame==e_DirCmpResult_FileError)
    {
        State=e_FileState_Error;
    }
    else
    {
        State=e_FileState_Modified;
    }

    for(j=0;j<NumPanes;j++)
    {
        if(IsRoot)
            Node->Names[j]=Node->Paths[j];
        else
            Node->Names[j]=DirCmp_BaseName(Node->Paths[j]);
        if(Have[j])
        {
            if(Node->IsLink[j] && !IsRoot)
            {
                Node->Names[j]+=" \xE2\x9F\xB6 "+VFS_ReadLink(Node->Paths[j]);
            }
            Node->State[j]=State;
            Node->Exists[j]=true;
            Node->IsDir[j]=Stats[j].IsDir;
            Node->Size[j]=Stats[j].Size;
            Node->MTime[j]=Stats[j].MTime;
            Node->Perms[j]=Stats[j].Mode;
        }
        else
        {
            Node->State[j]=e_FileState_NonExist;
            Node->Exists[j]=false;
            Node->IsDir[j]=AnyDir;
            Node->Size[j]=-1;
            Node->MTime[j]=0;
            Node->Perms[j]=0;
        }
    }
    Node->Different=(State!=e_FileState_Normal &&
            State!=e_FileState_NoChange);
    return Node->Different;
}

/*******************************************************************************
 * NAME:
 *    DirScanner::DirScanner
 *
 * SYNOPSIS:
 *    DirScanner::DirScanner(DirNode *Root,int NumPanes,
 *          const DirCmpOptions &Opts,
 *          const std::vector<FilterEntry> &NameFilters,
 *          const std::vector<FilterEntry> &TextFilters);
 *
 * PARAMETERS:
 *    Root [I] -- The node to scan from.  Its 'Paths' must be filled in.
 *                Any existing children are removed.
 *    NumPanes [I] -- The number of folders being compared
 *    Opts [I] -- The comparison options
 *    NameFilters [I] -- The file name filters
 *    TextFilters [I] -- The text filters
 *
 * FUNCTION:
 *    Sets up a scan.  Call Step() until it returns false.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    DirScanner::Step()
 ******************************************************************************/
DirScanner::DirScanner(DirNode *NewRoot,int Panes,const DirCmpOptions &NewOpts,
        const std::vector<FilterEntry> &NewNameFilters,
        const std::vector<FilterEntry> &NewTextFilters)
{
    Root=NewRoot;
    NumPanes=Panes;
    Opts=NewOpts;
    NameFilters=NewNameFilters;
    TextFilters=NewTextFilters;
    Done=false;
    DirCmp_ClearChildren(Root);
    Todo.push_back(Root);
}

/*******************************************************************************
 * NAME:
 *    DirScanner::IsDone
 *
 * SYNOPSIS:
 *    bool DirScanner::IsDone(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Checks if the scan has finished.
 *
 * RETURNS:
 *    true -- The scan is finished
 *    false -- There is more to do
 *
 * SEE ALSO:
 *    DirScanner::Step()
 ******************************************************************************/
bool DirScanner::IsDone(void)
{
    return Done;
}

/*******************************************************************************
 * NAME:
 *    DirScanner::TakeChangedNodes
 *
 * SYNOPSIS:
 *    std::vector<DirNode *> DirScanner::TakeChangedNodes(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets the list of folder nodes whose children changed since the last
 *    call (so the UI can update them) and clears the list.
 *
 * RETURNS:
 *    The list of nodes.
 *
 * SEE ALSO:
 *    DirScanner::Step()
 ******************************************************************************/
std::vector<DirNode *> DirScanner::TakeChangedNodes(void)
{
    std::vector<DirNode *> Ret;

    Ret.swap(Changed);
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    DirScanner::Step
 *
 * SYNOPSIS:
 *    bool DirScanner::Step(std::string &StatusMsg);
 *
 * PARAMETERS:
 *    StatusMsg [O] -- A message about what is being done
 *
 * FUNCTION:
 *    Scans the next folder.  Folders are scanned depth first.
 *
 * RETURNS:
 *    true -- There is more to do
 *    false -- The scan is finished
 *
 * SEE ALSO:
 *    DirScanner::TakeChangedNodes()
 ******************************************************************************/
bool DirScanner::Step(std::string &StatusMsg)
{
    DirNode *Node;

    if(Todo.empty())
    {
        Done=true;
        StatusMsg="Done";
        return false;
    }
    Node=Todo.back();
    Todo.pop_back();
    StatusMsg="Scanning "+VFS_DisplayPath(Node->Paths[0]);
    ScanFolder(Node);
    if(Todo.empty())
        Done=true;
    return !Done;
}

/*******************************************************************************
 * NAME:
 *    DirScanner::FilterOnState
 *
 * SYNOPSIS:
 *    bool DirScanner::FilterOnState(const std::string *Roots,
 *          const std::vector<std::string> &Names);
 *
 * PARAMETERS:
 *    Roots [I] -- The folder in each pane
 *    Names [I] -- The name of the entry in each pane
 *
 * FUNCTION:
 *    Works out if an entry should be shown given the status filters
 *    (Same / New / Modified).  A new entry is shown if any of the panes it
 *    is in are showing new entries.  Entries that are a folder in every
 *    pane are always kept for now; empty ones are removed later.
 *
 * RETURNS:
 *    true -- Show the entry
 *    false -- Hide the entry
 *
 * SEE ALSO:
 *    DirScanner::ScanFolder()
 ******************************************************************************/
bool DirScanner::FilterOnState(const std::string *Roots,
        const std::vector<std::string> &Names)
{
    std::vector<std::string> CurFiles;
    std::vector<std::string> Present;
    OSStatInfo Info;
    e_DirCmpResultType Res;
    bool StateNormal;
    bool StateNew;
    bool StateModified;
    bool ShowNew;
    bool AllFolders;
    int p;

    AllFolders=true;
    ShowNew=false;
    for(p=0;p<NumPanes;p++)
    {
        CurFiles.push_back(DirCmp_JoinPath(Roots[p],Names[p]));
        if(VFS_Stat(CurFiles[p],Info))
        {
            Present.push_back(CurFiles[p]);
            if(!Info.IsDir)
                AllFolders=false;
            if(Opts.ShowNew[p])
                ShowNew=true;
        }
        else
        {
            AllFolders=false;
        }
    }

    StateNormal=false;
    StateNew=false;
    StateModified=false;
    if((int)Present.size()==NumPanes)
    {
        Res=DirCmp_FilesSame(CurFiles,Opts,TextFilters);
        if(Res==e_DirCmpResult_Same || Res==e_DirCmpResult_DodgySame ||
                Res==e_DirCmpResult_SameFiltered)
        {
            StateNormal=true;
        }
        else
        {
            StateModified=true;
        }
    }
    else if(Present.size()>1)
    {
        /* In a three-way comparison, we can have files in e.g., pane 1 and
           2 be different to each other, and there be no file in pane 3.
           This row should be considered both modified and new. */
        Res=DirCmp_FilesSame(Present,Opts,TextFilters);
        StateNew=true;
        if(!(Res==e_DirCmpResult_Same || Res==e_DirCmpResult_DodgySame ||
                Res==e_DirCmpResult_SameFiltered))
        {
            StateModified=true;
        }
    }
    else
    {
        StateNew=true;
    }

    if(AllFolders)
        return true;
    if(StateNormal && Opts.ShowSame)
        return true;
    if(StateNew && ShowNew)
        return true;
    if(StateModified && Opts.ShowModified)
        return true;
    return false;
}

/*******************************************************************************
 * NAME:
 *    DirScanner::ScanFolder
 *
 * SYNOPSIS:
 *    void DirScanner::ScanFolder(DirNode *Node);
 *
 * PARAMETERS:
 *    Node [I/O] -- The folder node to scan
 *
 * FUNCTION:
 *    Reads the folder in each pane, matches up the entries and adds child
 *    nodes for them.  Sub folders are added to the to do list.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    DirScanner::Step()
 ******************************************************************************/
void DirScanner::ScanFolder(DirNode *Node)
{
    std::vector<std::vector<std::string> > DirNames;
    std::vector<std::vector<std::string> > FileNames;
    std::vector<DirNode *> NewDirs;
    std::vector<std::string> Names;
    std::string Error;
    OSStatInfo Info;
    OSStatInfo Target;
    DirNode *Child;
    DirNode *Parent;
    std::string Name;
    std::string Full;
    std::pair<uint64_t,uint64_t> Key;
    bool AnyDir;
    bool AllDirs;
    bool Differences;
    bool HaveDir[DIRCMP_MAX_PANES];
    int p;
    int r;
    unsigned int i;

    CanonicalListing Dirs(NumPanes,Opts);
    CanonicalListing Files(NumPanes,Opts);

    AnyDir=false;
    AllDirs=true;
    for(p=0;p<NumPanes;p++)
    {
        HaveDir[p]=VFS_Stat(Node->Paths[p],Info) && Info.IsDir;
        if(HaveDir[p])
            AnyDir=true;
        else
            AllDirs=false;
    }
    if(!AnyDir)
        return;

    Differences=false;
    for(p=0;p<NumPanes;p++)
    {
        if(!HaveDir[p])
            continue;

        if(!VFS_ListDir(Node->Paths[p],Names,Error))
        {
            Child=DirCmp_NewNode(Node,e_DirNodeKind_Error);
            Child->Names[p]=Error;
            Child->State[p]=e_FileState_Error;
            Differences=true;
            continue;
        }
        for(i=0;i<Names.size();i++)
        {
            Name=Names[i];
            if(NameMatchesFilters(Name,NameFilters))
                continue;
            Full=DirCmp_JoinPath(Node->Paths[p],Name);
            if(!VFS_LStat(Full,Info))
            {
                Child=DirCmp_NewNode(Node,e_DirNodeKind_Error);
                Child->Names[p]=Name+": "+VFS_GetLastErrorString();
                Child->State[p]=e_FileState_Error;
                continue;
            }
            if(Info.IsLink)
            {
                if(Opts.IgnoreSymlinks)
                    continue;
                Key=std::make_pair(Info.Dev,Info.Inode);
                if(std::find(SymlinksFollowed.begin(),SymlinksFollowed.end(),
                        Key)!=SymlinksFollowed.end())
                {
                    continue;
                }
                SymlinksFollowed.push_back(Key);
                if(VFS_Stat(Full,Target))
                {
                    if(Target.IsReg)
                        Files.Add(p,Name);
                    else if(Target.IsDir)
                        Dirs.Add(p,Name);
                }
                else
                {
                    Child=DirCmp_NewNode(Node,e_DirNodeKind_Error);
                    Child->Names[p]=Name+": Dangling symlink";
                    Child->State[p]=e_FileState_Error;
                    Differences=true;
                }
            }
            else if(Info.IsReg)
            {
                Files.Add(p,Name);
            }
            else if(Info.IsDir)
            {
                Dirs.Add(p,Name);
            }
        }
    }

    for(i=0;i<Dirs.Errors.size();i++)
        Warnings.push_back(Dirs.Errors[i]);
    for(i=0;i<Files.Errors.size();i++)
        Warnings.push_back(Files.Errors[i]);
    for(i=0;i<Dirs.Whitespace.size();i++)
        Warnings.push_back(Dirs.Whitespace[i]);
    for(i=0;i<Files.Whitespace.size();i++)
        Warnings.push_back(Files.Whitespace[i]);

    std::vector<std::vector<std::string> > AllDirNames=Dirs.Get();
    std::vector<std::vector<std::string> > AllFileNames=Files.Get();
    for(i=0;i<AllDirNames.size();i++)
        if(FilterOnState(Node->Paths,AllDirNames[i]))
            DirNames.push_back(AllDirNames[i]);
    for(i=0;i<AllFileNames.size();i++)
        if(FilterOnState(Node->Paths,AllFileNames[i]))
            FileNames.push_back(AllFileNames[i]);

    if(!DirNames.empty() || !FileNames.empty())
    {
        for(i=0;i<DirNames.size();i++)
        {
            Child=DirCmp_NewNode(Node,e_DirNodeKind_Entry);
            for(p=0;p<NumPanes;p++)
                Child->Paths[p]=DirCmp_JoinPath(Node->Paths[p],DirNames[i][p]);
            if(DirCmp_UpdateNodeState(Child,NumPanes,Opts,TextFilters,false))
                Differences=true;
            NewDirs.push_back(Child);
        }
        for(i=0;i<FileNames.size();i++)
        {
            Child=DirCmp_NewNode(Node,e_DirNodeKind_Entry);
            for(p=0;p<NumPanes;p++)
            {
                Child->Paths[p]=DirCmp_JoinPath(Node->Paths[p],
                        FileNames[i][p]);
            }
            if(DirCmp_UpdateNodeState(Child,NumPanes,Opts,TextFilters,false))
                Differences=true;
        }
        /* Push in reverse so the first sub folder is scanned next */
        for(r=NewDirs.size()-1;r>=0;r--)
            Todo.push_back(NewDirs[r]);
        Changed.push_back(Node);
    }
    else
    {
        /* Our subtree is empty, or has been filtered to be empty */
        if(Opts.ShowSame || !AllDirs || Node->Parent==NULL)
        {
            DirCmp_NewNode(Node,e_DirNodeKind_Empty);
            Changed.push_back(Node);
        }
        else
        {
            /* We have an empty folder node; we can prune this and any
               ancestors that then end up empty */
            while(Node->Children.empty())
            {
                Parent=Node->Parent;
                if(Parent==NULL)
                {
                    DirCmp_NewNode(Node,e_DirNodeKind_Empty);
                    break;
                }
                /* Don't free a node that's still waiting to be scanned */
                if(std::find(Todo.begin(),Todo.end(),Node)!=Todo.end())
                    break;
                DirCmp_RemoveNode(Node);
                Node=Parent;
            }
            Changed.push_back(Node);
        }
    }

    if(Differences)
    {
        Node->Expand=true;
        for(Parent=Node->Parent;Parent!=NULL;Parent=Parent->Parent)
            Parent->Expand=true;
    }
}

/*******************************************************************************
 * NAME:
 *    CanonicalListing::CanonicalListing
 *
 * SYNOPSIS:
 *    CanonicalListing::CanonicalListing(int Panes,
 *          const DirCmpOptions &Opts);
 *
 * PARAMETERS:
 *    Panes [I] -- The number of panes
 *    Opts [I] -- The options (for case folding)
 *
 * FUNCTION:
 *    Makes an empty listing.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    CanonicalListing::Add()
 ******************************************************************************/
CanonicalListing::CanonicalListing(int Panes,const DirCmpOptions &Opts)
{
    NumPanes=Panes;
    IgnoreCase=Opts.IgnoreCase;
}

/*******************************************************************************
 * NAME:
 *    CanonicalListing::Add
 *
 * SYNOPSIS:
 *    void CanonicalListing::Add(int Pane,const std::string &Item);
 *
 * PARAMETERS:
 *    Pane [I] -- The pane the item is in
 *    Item [I] -- The name of the item
 *
 * FUNCTION:
 *    Adds a name to the listing.  Names that match after case folding
 *    end up on the same row.  Clashes and misleading whitespace are
 *    recorded.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    CanonicalListing::Get()
 ******************************************************************************/
void CanonicalListing::Add(int Pane,const std::string &Item)
{
    std::string CI;
    std::string Stripped;
    std::vector<std::string> &Row=Items[IgnoreCase?LowerCase(Item):Item];

    CI=IgnoreCase?LowerCase(Item):Item;
    if(Row.empty())
        Row.resize(NumPanes);
    if(Row[Pane].empty())
        Row[Pane]=Item;
    else
        Errors.push_back("'"+Item+"' hidden by '"+Row[Pane]+"'");

    Stripped=StripSpaces(CI);
    if(StrippedItems.count(Stripped))
    {
        /* If we have an existing stripped item and its pre-stripping value
           differs, then we have a case of misleading whitespace */
        if(StrippedItems[Stripped]!=CI)
            Whitespace.push_back("'"+Item+"' has misleading whitespace");
    }
    else
    {
        StrippedItems[Stripped]=CI;
    }
}

/*******************************************************************************
 * NAME:
 *    CanonicalListing::Get
 *
 * SYNOPSIS:
 *    std::vector<std::vector<std::string> > CanonicalListing::Get(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets the sorted list of rows.  Panes that don't have the entry are
 *    filled in with the name from another pane.
 *
 * RETURNS:
 *    The list of rows (each one has a name per pane).
 *
 * SEE ALSO:
 *    CanonicalListing::Add()
 ******************************************************************************/
std::vector<std::vector<std::string> > CanonicalListing::Get(void)
{
    std::vector<std::vector<std::string> > Ret;
    std::map<std::string,std::vector<std::string> >::iterator i;
    std::string Fill;
    int p;

    for(i=Items.begin();i!=Items.end();i++)
    {
        std::vector<std::string> Row=i->second;
        Fill="";
        for(p=0;p<NumPanes;p++)
        {
            if(!Row[p].empty())
            {
                Fill=Row[p];
                break;
            }
        }
        for(p=0;p<NumPanes;p++)
            if(Row[p].empty())
                Row[p]=Fill;
        Ret.push_back(Row);
    }
    std::sort(Ret.begin(),Ret.end());
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    LowerCase
 *
 * SYNOPSIS:
 *    static std::string LowerCase(const std::string &Str);
 *
 * PARAMETERS:
 *    Str [I] -- The string to convert
 *
 * FUNCTION:
 *    Converts the ASCII letters in a string to lower case.
 *
 * RETURNS:
 *    The lower case string.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static std::string LowerCase(const std::string &Str)
{
    std::string Ret;
    unsigned int r;

    Ret=Str;
    for(r=0;r<Ret.size();r++)
        if(Ret[r]>='A' && Ret[r]<='Z')
            Ret[r]=Ret[r]-'A'+'a';
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    StripSpaces
 *
 * SYNOPSIS:
 *    static std::string StripSpaces(const std::string &Str);
 *
 * PARAMETERS:
 *    Str [I] -- The string to strip
 *
 * FUNCTION:
 *    Removes white space from the start and end of a string.
 *
 * RETURNS:
 *    The stripped string.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static std::string StripSpaces(const std::string &Str)
{
    size_t s;
    size_t e;

    s=Str.find_first_not_of(" \t\r\n\f\v");
    if(s==std::string::npos)
        return "";
    e=Str.find_last_not_of(" \t\r\n\f\v");
    return Str.substr(s,e-s+1);
}
