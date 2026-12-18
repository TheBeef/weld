/*******************************************************************************
 * FILENAME:
 *    VC.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the base class for the version control backends and the
 *    functions to find which backend to use for a folder.
 *
 * COPYRIGHT:
 *    Copyright 2026 by Paul Hutchinson
 *    Derived from Meld, Copyright (C) 2002-2005 Stephen Kennedy,
 *    2010-2015 Kai Willadsen and others.
 *
 *    This program is free software; you can redistribute it and/or modify
 *    it under the terms of the GNU General Public License as published by
 *    the Free Software Foundation; either version 2 of the License, or (at
 *    your option) any later version.
 *
 ******************************************************************************/

/*** HEADER FILES TO INCLUDE  ***/
#include "VC/VC.h"
#include "OS/OSFile.h"
#include <algorithm>
#include <filesystem>

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    VCBase::VCBase
 *
 * SYNOPSIS:
 *    VCBase::VCBase();
 *    VCBase::~VCBase();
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
 *    VCBase::Init()
 ******************************************************************************/
VCBase::VCBase()
{
}

VCBase::~VCBase()
{
}

/*******************************************************************************
 * NAME:
 *    VCBase::RootWalk
 *
 * SYNOPSIS:
 *    bool VCBase::RootWalk(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Says if the parent folders should be searched for the repo root.
 *    Legacy systems (CVS) only look in the given folder.
 *
 * RETURNS:
 *    true -- Walk up the folders to find the root
 *    false -- Only check the given folder
 *
 * SEE ALSO:
 *    VCBase::FindRepo()
 ******************************************************************************/
bool VCBase::RootWalk(void)
{
    return true;
}

/*******************************************************************************
 * NAME:
 *    VCBase::CheckRepoRoot
 *
 * SYNOPSIS:
 *    bool VCBase::CheckRepoRoot(const std::string &Dir);
 *
 * PARAMETERS:
 *    Dir [I] -- The folder to check
 *
 * FUNCTION:
 *    Checks if a folder is the root of a working copy (it has the VC dir).
 *
 * RETURNS:
 *    true -- This is a root
 *    false -- This is not a root
 *
 * SEE ALSO:
 *    VCBase::FindRepo()
 ******************************************************************************/
bool VCBase::CheckRepoRoot(const std::string &Dir)
{
    OSStatInfo Info;

    return OS_Stat(Dir+"/"+GetVCDir(),Info) && Info.IsDir;
}

/*******************************************************************************
 * NAME:
 *    VCBase::IsInstalled
 *
 * SYNOPSIS:
 *    bool VCBase::IsInstalled(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Checks if the version control program can be run.
 *
 * RETURNS:
 *    true -- The program is installed
 *    false -- The program could not be run
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool VCBase::IsInstalled(void)
{
    std::vector<std::string> Args;

    Args.push_back(GetCmd());
    Args.push_back("--version");
    return OS_RunProcess(Args,"").Started;
}

/*******************************************************************************
 * NAME:
 *    VCBase::FindRepo
 *
 * SYNOPSIS:
 *    bool VCBase::FindRepo(const std::string &Path,std::string &FoundRoot,
 *          std::string &FoundLocation);
 *
 * PARAMETERS:
 *    Path [I] -- The file or folder to look for a working copy for
 *    FoundRoot [O] -- The root of the working copy
 *    FoundLocation [O] -- The folder to work in (Path or its folder if
 *                         Path is a file)
 *
 * FUNCTION:
 *    Finds the working copy that a path is in.
 *
 * RETURNS:
 *    true -- A working copy was found
 *    false -- The path is not in a working copy of this type
 *
 * SEE ALSO:
 *    VCBase::Init()
 ******************************************************************************/
bool VCBase::FindRepo(const std::string &Path,std::string &FoundRoot,
        std::string &FoundLocation)
{
    OSStatInfo Info;
    std::string Loc;
    std::string Old;

    Loc=VC_NormPath(Path);
    if(!(OS_Stat(Loc,Info) && Info.IsDir))
        Loc=OS_DirName(Loc);
    FoundLocation=Loc;
    FoundRoot="";

    if(!RootWalk())
    {
        if(CheckRepoRoot(Loc))
        {
            FoundRoot=Loc;
            return true;
        }
        return false;
    }

    while(!Loc.empty())
    {
        if(CheckRepoRoot(Loc))
        {
            FoundRoot=Loc;
            return true;
        }
        Old=Loc;
        Loc=OS_DirName(Loc);
        if(Loc==Old)
            break;
    }
    return false;
}

/*******************************************************************************
 * NAME:
 *    VCBase::Init
 *
 * SYNOPSIS:
 *    bool VCBase::Init(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The location the user wants to look at
 *
 * FUNCTION:
 *    Sets up the backend for a location.
 *
 * RETURNS:
 *    true -- The location is in a working copy
 *    false -- The location is not in a working copy of this type
 *
 * SEE ALSO:
 *    VCBase::FindRepo()
 ******************************************************************************/
bool VCBase::Init(const std::string &Path)
{
    TreeCache.clear();
    TreeMetaCache.clear();
    TreeMissingCache.clear();
    return FindRepo(Path,Root,Location);
}

/*******************************************************************************
 * NAME:
 *    VCBase::RefreshState
 *
 * SYNOPSIS:
 *    void VCBase::RefreshState(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The path to refresh or "" to refresh everything
 *
 * FUNCTION:
 *    Updates the cached version control state.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    VCBase::GetEntries()
 ******************************************************************************/
void VCBase::RefreshState(const std::string &Path)
{
    if(Path.empty())
    {
        TreeCache.clear();
        TreeMetaCache.clear();
        TreeMissingCache.clear();
        UpdateTreeStateCache("./");
    }
    else
    {
        UpdateTreeStateCache(Path);
    }
}

/*******************************************************************************
 * NAME:
 *    VCBase::GetEntries
 *
 * SYNOPSIS:
 *    std::vector<VCEntry> VCBase::GetEntries(const std::string &Dir);
 *
 * PARAMETERS:
 *    Dir [I] -- The folder to list
 *
 * FUNCTION:
 *    Lists a folder along with the version control state of each entry.
 *    Removed files (that aren't on disk) are included.
 *
 * RETURNS:
 *    The list of entries.
 *
 * SEE ALSO:
 *    VCBase::RefreshState()
 ******************************************************************************/
std::vector<VCEntry> VCBase::GetEntries(const std::string &Dir)
{
    std::vector<VCEntry> Ret;
    std::error_code EC;
    VCEntry E;
    std::string Base;
    std::map<std::string,e_FileStateType>::iterator S;
    std::map<std::string,std::string>::iterator M;
    std::set<std::string>::iterator Missing;
    OSStatInfo Info;

    Base=VC_NormPath(Dir);
    std::filesystem::directory_iterator It(OS_Path(Base),EC);
    if(!EC)
    {
        for(;It!=std::filesystem::directory_iterator();It.increment(EC))
        {
            if(EC)
                break;
            E.Name=OS_PathStr(It->path().filename());
            if(E.Name==GetVCDir())
                continue;
            E.Path=VC_NormPath(OS_PathStr(It->path()));
            S=TreeCache.find(E.Path);
            E.State=(S==TreeCache.end())?e_FileState_Normal:S->second;
            M=TreeMetaCache.find(E.Path);
            E.Options=(M==TreeMetaCache.end())?"":M->second;
            E.IsDir=OS_LStat(E.Path,Info) && Info.IsDir;
            Ret.push_back(E);
        }
    }

    /* Removed entries are not in the filesystem, so must be added here */
    if(TreeMissingCache.count(Base))
    {
        for(Missing=TreeMissingCache[Base].begin();
                Missing!=TreeMissingCache[Base].end();Missing++)
        {
            E.Name=*Missing;
            E.Path=Base+"/"+*Missing;
            S=TreeCache.find(E.Path);
            E.State=(S==TreeCache.end())?e_FileState_Normal:S->second;
            M=TreeMetaCache.find(E.Path);
            E.Options=(M==TreeMetaCache.end())?"":M->second;
            E.IsDir=false;
            Ret.push_back(E);
        }
    }
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    VCBase::GetEntry
 *
 * SYNOPSIS:
 *    VCEntry VCBase::GetEntry(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The path to get the entry for
 *
 * FUNCTION:
 *    Gets the version control entry for one path.
 *
 * RETURNS:
 *    The entry.
 *
 * SEE ALSO:
 *    VCBase::GetEntries()
 ******************************************************************************/
VCEntry VCBase::GetEntry(const std::string &Path)
{
    VCEntry E;
    OSStatInfo Info;
    std::map<std::string,e_FileStateType>::iterator S;
    std::map<std::string,std::string>::iterator M;

    E.Path=VC_NormPath(Path);
    E.Name=OS_BaseName(E.Path);
    E.IsDir=OS_LStat(E.Path,Info) && Info.IsDir;
    S=TreeCache.find(E.Path);
    E.State=(S==TreeCache.end())?e_FileState_Normal:S->second;
    M=TreeMetaCache.find(E.Path);
    E.Options=(M==TreeMetaCache.end())?"":M->second;
    return E;
}

/*******************************************************************************
 * NAME:
 *    VCBase::GetValidActions
 *
 * SYNOPSIS:
 *    std::set<e_VCActionType> VCBase::GetValidActions(
 *          const std::map<std::string,e_FileStateType> &PathStates);
 *
 * PARAMETERS:
 *    PathStates [I] -- The selected paths and their states
 *
 * FUNCTION:
 *    Works out which actions can be done on all of the selected paths.
 *
 * RETURNS:
 *    The set of valid actions.
 *
 * SEE ALSO:
 *    VCBase::SupportsAction()
 ******************************************************************************/
std::set<e_VCActionType> VCBase::GetValidActions(
        const std::map<std::string,e_FileStateType> &PathStates)
{
    std::set<e_VCActionType> Ret;
    std::map<std::string,e_FileStateType>::const_iterator i;
    bool Commit;
    bool Add;
    bool Resolve;
    bool Remove;
    bool Revert;
    e_FileStateType s;

    if(!PathStates.empty())
        Ret.insert(e_VCAction_Compare);
    Ret.insert(e_VCAction_Update);
    Ret.insert(e_VCAction_Push);

    Commit=true;
    Add=true;
    Resolve=true;
    Remove=PathStates.count(Root)==0;
    Revert=true;
    for(i=PathStates.begin();i!=PathStates.end();i++)
    {
        s=i->second;
        if(s==e_FileState_None || s==e_FileState_Ignored)
            Commit=false;
        if(s==e_FileState_Normal || s==e_FileState_Removed)
            Add=false;
        if(s!=e_FileState_Conflict)
            Resolve=false;
        if(s==e_FileState_None || s==e_FileState_Ignored ||
                s==e_FileState_Removed)
        {
            Remove=false;
        }
        if(s==e_FileState_None || s==e_FileState_Normal ||
                s==e_FileState_Ignored)
        {
            Revert=false;
        }
    }
    if(Commit)
        Ret.insert(e_VCAction_Commit);
    if(Add)
        Ret.insert(e_VCAction_Add);
    if(Resolve)
        Ret.insert(e_VCAction_Resolve);
    if(Remove)
        Ret.insert(e_VCAction_Remove);
    if(Revert)
        Ret.insert(e_VCAction_Revert);
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    VCBase::SupportsAction
 *
 * SYNOPSIS:
 *    bool VCBase::SupportsAction(e_VCActionType Action);
 *
 * PARAMETERS:
 *    Action [I] -- The action to check
 *
 * FUNCTION:
 *    Checks if this backend can do an action at all.
 *
 * RETURNS:
 *    true -- The action is supported
 *    false -- The action is not supported
 *
 * SEE ALSO:
 *    VCBase::MakeCommand()
 ******************************************************************************/
bool VCBase::SupportsAction(e_VCActionType Action)
{
    std::vector<std::string> NoFiles;

    if(Action==e_VCAction_Compare)
        return true;
    return !MakeCommand(Action,NoFiles,"").empty();
}

/*******************************************************************************
 * NAME:
 *    VCBase::MakeCommand
 *
 * SYNOPSIS:
 *    std::vector<VCCommand> VCBase::MakeCommand(e_VCActionType Action,
 *          const std::vector<std::string> &Files,
 *          const std::string &Message);
 *
 * PARAMETERS:
 *    Action [I] -- The action to build the commands for
 *    Files [I] -- The files to do the action on (full paths)
 *    Message [I] -- The commit message (for commit)
 *
 * FUNCTION:
 *    Builds the commands needed to do an action.  The base version
 *    supports nothing.
 *
 * RETURNS:
 *    The list of commands to run (empty if not supported).
 *
 * SEE ALSO:
 *    VCBase::SupportsAction()
 ******************************************************************************/
std::vector<VCCommand> VCBase::MakeCommand(e_VCActionType Action,
        const std::vector<std::string> &Files,const std::string &Message)
{
    (void)Action;
    (void)Files;
    (void)Message;
    return std::vector<VCCommand>();
}

/*******************************************************************************
 * NAME:
 *    VCBase::GetPathForRepoFile
 *
 * SYNOPSIS:
 *    bool VCBase::GetPathForRepoFile(const std::string &Path,
 *          std::string &TempFile,std::string &Error);
 *
 * PARAMETERS:
 *    Path [I] -- The working copy file
 *    TempFile [O] -- A temp file with the repository version in it.  The
 *                    caller must delete it.
 *    Error [O] -- The error message if this fails
 *
 * FUNCTION:
 *    Gets the repository (unmodified) version of a file.
 *
 * RETURNS:
 *    true -- TempFile was made
 *    false -- There was an error
 *
 * SEE ALSO:
 *    VCBase::GetPathForConflict()
 ******************************************************************************/
bool VCBase::GetPathForRepoFile(const std::string &Path,std::string &TempFile,
        std::string &Error)
{
    (void)Path;
    TempFile="";
    Error=std::string(GetName())+" does not support getting repository files";
    return false;
}

/*******************************************************************************
 * NAME:
 *    VCBase::GetPathForConflict
 *
 * SYNOPSIS:
 *    bool VCBase::GetPathForConflict(const std::string &Path,
 *          e_VCConflictType Conflict,std::string &OutFile,bool &IsTemp,
 *          std::string &Error);
 *
 * PARAMETERS:
 *    Path [I] -- The conflicted file
 *    Conflict [I] -- Which side of the conflict to get
 *    OutFile [O] -- The file with that side in it
 *    IsTemp [O] -- true if OutFile is a temp file (that should be deleted)
 *    Error [O] -- The error message if this fails
 *
 * FUNCTION:
 *    Gets one side of a conflicted file.
 *
 * RETURNS:
 *    true -- OutFile was set
 *    false -- There was an error (or this is not supported)
 *
 * SEE ALSO:
 *    VCBase::GetPathForRepoFile()
 ******************************************************************************/
bool VCBase::GetPathForConflict(const std::string &Path,
        e_VCConflictType Conflict,std::string &OutFile,bool &IsTemp,
        std::string &Error)
{
    (void)Path;
    (void)Conflict;
    OutFile="";
    IsTemp=false;
    Error="Not supported";
    return false;
}

/*******************************************************************************
 * NAME:
 *    VCBase::GetCommitMessagePrefill
 *
 * SYNOPSIS:
 *    std::string VCBase::GetCommitMessagePrefill(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets a pre-filled commit message (for example from a merge).
 *
 * RETURNS:
 *    The message or "" if there is none.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
std::string VCBase::GetCommitMessagePrefill(void)
{
    return "";
}

/*******************************************************************************
 * NAME:
 *    VCBase::GetCommitsToPushSummary
 *
 * SYNOPSIS:
 *    std::string VCBase::GetCommitsToPushSummary(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets a one line description of the commits that would be pushed.
 *
 * RETURNS:
 *    The description or "" if nothing to push / not supported.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
std::string VCBase::GetCommitsToPushSummary(void)
{
    return "";
}

/*******************************************************************************
 * NAME:
 *    VCBase::GetFilesToCommit
 *
 * SYNOPSIS:
 *    std::vector<std::string> VCBase::GetFilesToCommit(
 *          const std::vector<std::string> &Paths);
 *
 * PARAMETERS:
 *    Paths [I] -- The selected paths (may include folders)
 *
 * FUNCTION:
 *    Gets the list of files (relative to the root) that would be committed.
 *    Folders are expanded to the changed files inside them.
 *
 * RETURNS:
 *    The list of files.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
std::vector<std::string> VCBase::GetFilesToCommit(
        const std::vector<std::string> &Paths)
{
    std::set<std::string> Files;
    std::map<std::string,e_FileStateType>::iterator i;
    unsigned int r;
    OSStatInfo Info;
    std::string Prefix;

    for(r=0;r<Paths.size();r++)
    {
        if(OS_Stat(Paths[r],Info) && Info.IsDir)
        {
            Prefix=VC_NormPath(Paths[r]);
            if(Prefix.back()!='/')
                Prefix+="/";
            for(i=TreeCache.begin();i!=TreeCache.end();i++)
            {
                if(i->first.compare(0,Prefix.size(),Prefix)!=0)
                    continue;
                if(i->second==e_FileState_Modified ||
                        i->second==e_FileState_New ||
                        i->second==e_FileState_Removed ||
                        i->second==e_FileState_Renamed ||
                        i->second==e_FileState_Conflict)
                {
                    Files.insert(RepoRelative(i->first));
                }
            }
        }
        else
        {
            Files.insert(RepoRelative(Paths[r]));
        }
    }
    return std::vector<std::string>(Files.begin(),Files.end());
}

/*******************************************************************************
 * NAME:
 *    VCBase::Run
 *
 * SYNOPSIS:
 *    OSProcessResult VCBase::Run(const std::vector<std::string> &Args);
 *    OSProcessResult VCBase::RunIn(const std::vector<std::string> &Args,
 *          const std::string &Dir);
 *
 * PARAMETERS:
 *    Args [I] -- The arguments to the VC command (the command itself is
 *                added to the front)
 *    Dir [I] -- The folder to run in
 *
 * FUNCTION:
 *    Runs the VC command.  Run() runs in the location folder.
 *
 * RETURNS:
 *    The result of running the command.
 *
 * SEE ALSO:
 *    OSProcess.h/OS_RunProcess()
 ******************************************************************************/
OSProcessResult VCBase::Run(const std::vector<std::string> &Args)
{
    return RunIn(Args,Location);
}

OSProcessResult VCBase::RunIn(const std::vector<std::string> &Args,
        const std::string &Dir)
{
    std::vector<std::string> Full;

    Full.push_back(GetCmd());
    Full.insert(Full.end(),Args.begin(),Args.end());
    return OS_RunProcess(Full,Dir);
}

/*******************************************************************************
 * NAME:
 *    VCBase::AddMissingCacheEntry
 *
 * SYNOPSIS:
 *    void VCBase::AddMissingCacheEntry(const std::string &Path,
 *          e_FileStateType State);
 *
 * PARAMETERS:
 *    Path [I] -- The path
 *    State [I] -- Its state
 *
 * FUNCTION:
 *    Remembers files that are removed / missing so they can be listed even
 *    though they are not on disk.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    VCBase::GetEntries()
 ******************************************************************************/
void VCBase::AddMissingCacheEntry(const std::string &Path,
        e_FileStateType State)
{
    if(State==e_FileState_Removed || State==e_FileState_Missing)
    {
        TreeMissingCache[VC_NormPath(OS_DirName(Path))].insert(
                OS_BaseName(Path));
    }
}

/*******************************************************************************
 * NAME:
 *    VCBase::TempFileFromCommand
 *
 * SYNOPSIS:
 *    bool VCBase::TempFileFromCommand(const std::vector<std::string> &Args,
 *          const std::string &Dir,const std::string &FileId,
 *          const std::string &Suffix,std::string &TempFile,
 *          std::string &Error);
 *
 * PARAMETERS:
 *    Args [I] -- The full command to run
 *    Dir [I] -- The folder to run it in
 *    FileId [I] -- Added to the temp file name to help identify it
 *    Suffix [I] -- The file extension for the temp file
 *    TempFile [O] -- The temp file
 *    Error [O] -- The error message
 *
 * FUNCTION:
 *    Runs a command and saves its output in a temp file.
 *
 * RETURNS:
 *    true -- The temp file was made
 *    false -- There was an error
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool VCBase::TempFileFromCommand(const std::vector<std::string> &Args,
        const std::string &Dir,const std::string &FileId,
        const std::string &Suffix,std::string &TempFile,std::string &Error)
{
    OSProcessResult Res;
    std::string Prefix;

    Res=OS_RunProcess(Args,Dir);
    if(!Res.Started)
    {
        Error=std::string("Could not run ")+Args[0];
        return false;
    }
    Prefix="weld-tmp";
    if(!FileId.empty())
        Prefix+="-"+FileId;
    TempFile=OS_MakeTempFile(Prefix,Suffix,Res.StdOut);
    if(TempFile.empty())
    {
        Error="Could not make a temp file";
        return false;
    }
    return true;
}

/*******************************************************************************
 * NAME:
 *    VCBase::RepoRelative
 *
 * SYNOPSIS:
 *    std::string VCBase::RepoRelative(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- A full path in the working copy
 *
 * FUNCTION:
 *    Makes a path relative to the root of the working copy.
 *
 * RETURNS:
 *    The relative path.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
std::string VCBase::RepoRelative(const std::string &Path)
{
    return OS_RelPath(VC_NormPath(Path),VC_NormPath(Root));
}

/*******************************************************************************
 * NAME:
 *    VCBase::SimpleCommand
 *
 * SYNOPSIS:
 *    VCCommand VCBase::SimpleCommand(const std::vector<std::string> &Args,
 *          const std::vector<std::string> &Files);
 *
 * PARAMETERS:
 *    Args [I] -- The command (without the files)
 *    Files [I] -- The files to add to the command
 *
 * FUNCTION:
 *    Builds a command that runs in the working copy root.
 *
 * RETURNS:
 *    The command.
 *
 * SEE ALSO:
 *    VCBase::MakeCommand()
 ******************************************************************************/
VCCommand VCBase::SimpleCommand(const std::vector<std::string> &Args,
        const std::vector<std::string> &Files)
{
    VCCommand Cmd;

    Cmd.Args=Args;
    Cmd.WorkingDir=Root;
    Cmd.Files=Files;
    return Cmd;
}

/*******************************************************************************
 * NAME:
 *    VC_AllBackends
 *
 * SYNOPSIS:
 *    std::vector<VCBase *> VC_AllBackends(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Makes one of each backend.  They are in the order a user is most
 *    likely to want.  The caller must delete them.
 *
 * RETURNS:
 *    The list of backends.
 *
 * SEE ALSO:
 *    VC_FindForLocation()
 ******************************************************************************/
std::vector<VCBase *> VC_AllBackends(void)
{
    std::vector<VCBase *> Ret;

    Ret.push_back(VC_NewGit());
    Ret.push_back(VC_NewMercurial());
    Ret.push_back(VC_NewBazaar());
    Ret.push_back(VC_NewSVN());
    Ret.push_back(VC_NewDarcs());
    Ret.push_back(VC_NewCVS());
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    VC_NewByName
 *
 * SYNOPSIS:
 *    VCBase *VC_NewByName(const std::string &Name);
 *
 * PARAMETERS:
 *    Name [I] -- The name of the backend ("Git", "Mercurial", ...)
 *
 * FUNCTION:
 *    Makes a backend by name.
 *
 * RETURNS:
 *    The new backend or NULL if the name is unknown.
 *
 * SEE ALSO:
 *    VC_AllBackends()
 ******************************************************************************/
VCBase *VC_NewByName(const std::string &Name)
{
    std::vector<VCBase *> All;
    VCBase *Ret;
    unsigned int r;

    All=VC_AllBackends();
    Ret=NULL;
    for(r=0;r<All.size();r++)
    {
        if(Ret==NULL && Name==All[r]->GetName())
            Ret=All[r];
        else
            delete All[r];
    }
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    VC_FindForLocation
 *
 * SYNOPSIS:
 *    VCBase *VC_FindForLocation(const std::string &Location,
 *          std::vector<std::string> &AvailableNames);
 *
 * PARAMETERS:
 *    Location [I] -- The folder to look at
 *    AvailableNames [O] -- The names of all the backends that have a
 *                          working copy at this location
 *
 * FUNCTION:
 *    Finds the best backend for a location.  When there is more than one
 *    the one with the longest (closest) root is used.
 *
 * RETURNS:
 *    The backend (already Init()'ed) or NULL if none was found.
 *
 * SEE ALSO:
 *    VC_AllBackends()
 ******************************************************************************/
VCBase *VC_FindForLocation(const std::string &Location,
        std::vector<std::string> &AvailableNames)
{
    std::vector<VCBase *> All;
    VCBase *Best;
    unsigned int r;

    AvailableNames.clear();
    All=VC_AllBackends();
    Best=NULL;
    for(r=0;r<All.size();r++)
    {
        if(All[r]->Init(Location))
        {
            AvailableNames.push_back(All[r]->GetName());
            if(Best==NULL || All[r]->Root.size()>Best->Root.size())
                Best=All[r];
        }
    }
    for(r=0;r<All.size();r++)
        if(All[r]!=Best)
            delete All[r];
    return Best;
}

/*******************************************************************************
 * NAME:
 *    VC_StateName
 *
 * SYNOPSIS:
 *    const char *VC_StateName(e_FileStateType State);
 *
 * PARAMETERS:
 *    State [I] -- The state
 *
 * FUNCTION:
 *    Gets the label to show for a state.  Some states have no label to
 *    avoid visual clutter.
 *
 * RETURNS:
 *    The label.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
const char *VC_StateName(e_FileStateType State)
{
    switch(State)
    {
        case e_FileState_Ignored:
            return "Ignored";
        case e_FileState_None:
            return "Unversioned";
        case e_FileState_Error:
            return "Error";
        case e_FileState_New:
            return "Newly added";
        case e_FileState_Modified:
            return "Modified";
        case e_FileState_Renamed:
            return "Renamed";
        case e_FileState_Conflict:
            return "Conflict";
        case e_FileState_Removed:
            return "Removed";
        case e_FileState_Missing:
            return "Missing";
        case e_FileState_NonExist:
            return "Not present";
        case e_FileState_Spinner:
            return "Scanning...";
        case e_FileState_Normal:
        case e_FileState_NoChange:
        case e_FileState_Empty:
        case e_FileStateMAX:
        default:
        break;
    }
    return "";
}

/*******************************************************************************
 * NAME:
 *    VC_ConflictName
 *
 * SYNOPSIS:
 *    const char *VC_ConflictName(e_VCConflictType Conflict);
 *
 * PARAMETERS:
 *    Conflict [I] -- The conflict side
 *
 * FUNCTION:
 *    Gets the name of a conflict side.
 *
 * RETURNS:
 *    The name.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
const char *VC_ConflictName(e_VCConflictType Conflict)
{
    switch(Conflict)
    {
        case e_VCConflict_Merged:
            return "Merged";
        case e_VCConflict_Base:
            return "Base";
        case e_VCConflict_Local:
            return "Local";
        case e_VCConflict_Remote:
            return "Remote";
        case e_VCConflictMAX:
        default:
        break;
    }
    return "";
}

/*******************************************************************************
 * NAME:
 *    VC_IsModified
 *
 * SYNOPSIS:
 *    bool VC_IsModified(const VCEntry &Entry);
 *    bool VC_IsNormal(const VCEntry &Entry);
 *    bool VC_IsNonVC(const VCEntry &Entry);
 *    bool VC_IsIgnored(const VCEntry &Entry);
 *
 * PARAMETERS:
 *    Entry [I] -- The entry to check
 *
 * FUNCTION:
 *    The status filters used by the version control view.
 *
 * RETURNS:
 *    true -- The entry passes the filter
 *    false -- The entry doesn't pass
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool VC_IsModified(const VCEntry &Entry)
{
    return Entry.State>=e_FileState_New ||
            (Entry.IsDir && Entry.State>e_FileState_None);
}

bool VC_IsNormal(const VCEntry &Entry)
{
    return Entry.State==e_FileState_Normal;
}

bool VC_IsNonVC(const VCEntry &Entry)
{
    return Entry.State==e_FileState_None ||
            (Entry.IsDir && Entry.State>e_FileState_Ignored);
}

bool VC_IsIgnored(const VCEntry &Entry)
{
    return Entry.State==e_FileState_Ignored || Entry.IsDir;
}

/*******************************************************************************
 * NAME:
 *    VC_SplitLines
 *
 * SYNOPSIS:
 *    std::vector<std::string> VC_SplitLines(const std::string &Text);
 *
 * PARAMETERS:
 *    Text [I] -- The text to split
 *
 * FUNCTION:
 *    Splits command output into lines.  The last line is dropped if it is
 *    empty (the same as Python's "split('\n')[:-1]").
 *
 * RETURNS:
 *    The lines.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
std::vector<std::string> VC_SplitLines(const std::string &Text)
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
        Ret.push_back(Text.substr(Start,End-Start));
        Start=End+1;
    }
    for(unsigned int r=0;r<Ret.size();r++)
        if(!Ret[r].empty() && Ret[r].back()=='\r')
            Ret[r].erase(Ret[r].size()-1);
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    VC_NormPath
 *
 * SYNOPSIS:
 *    std::string VC_NormPath(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The path to normalise
 *
 * FUNCTION:
 *    Makes a path absolute and removes "." / ".." and trailing slashes.
 *
 * RETURNS:
 *    The normalised path.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
std::string VC_NormPath(const std::string &Path)
{
    return OS_NormPath(Path);
}

/*******************************************************************************
 * NAME:
 *    VC_Extension
 *
 * SYNOPSIS:
 *    std::string VC_Extension(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The path
 *
 * FUNCTION:
 *    Gets the extension of a file (including the '.').
 *
 * RETURNS:
 *    The extension or "".
 *
 * SEE ALSO:
 *
 ******************************************************************************/
std::string VC_Extension(const std::string &Path)
{
    return OS_PathStr(OS_Path(Path).extension());
}
