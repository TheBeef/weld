/*******************************************************************************
 * FILENAME:
 *    VC_Git.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Git version control backend.
 *
 * COPYRIGHT:
 *    Copyright 2026 by Paul Hutchinson
 *    Derived from Meld, Copyright (C) 2002-2005 Stephen Kennedy,
 *    2005 Aaron Bentley, 2007 Jose Fonseca, 2010-2015 Kai Willadsen.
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
#include <filesystem>
#include <regex>
#include <sstream>
#include <stdio.h>

/*** DEFINES                  ***/
#define NULL_SHA        "0000000000000000000000000000000000000000"

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/
class VCGit : public VCBase
{
    public:
        const char *GetName(void) {return "Git";}
        const char *GetCmd(void) {return "git";}
        const char *GetVCDir(void) {return ".git";}
        bool CheckRepoRoot(const std::string &Dir);
        std::set<e_VCActionType> GetValidActions(
                const std::map<std::string,e_FileStateType> &PathStates);
        std::vector<VCCommand> MakeCommand(e_VCActionType Action,
                const std::vector<std::string> &Files,
                const std::string &Message);
        bool GetPathForRepoFile(const std::string &Path,
                std::string &TempFile,std::string &Error);
        bool GetPathForConflict(const std::string &Path,
                e_VCConflictType Conflict,std::string &OutFile,bool &IsTemp,
                std::string &Error);
        std::string GetCommitMessagePrefill(void);
        std::string GetCommitsToPushSummary(void);
        std::vector<std::string> GetFilesToCommit(
                const std::vector<std::string> &Paths);

    protected:
        void UpdateTreeStateCache(const std::string &Path);

    private:
        void GetModifiedFiles(const std::string &Path,
                std::vector<std::string> &Cached,
                std::vector<std::string> &Entries);
        std::string GetRealPath(std::string Name);
        bool ParseDiffLine(const std::string &Line,std::string *Cols);
};

/*** FUNCTION PROTOTYPES      ***/
static std::string UnquoteGitName(const std::string &Name);
static std::string BaseFromDiff3(const std::string &Merged);

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    VC_NewGit
 *
 * SYNOPSIS:
 *    VCBase *VC_NewGit(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Makes a new Git backend.
 *
 * RETURNS:
 *    The new backend.
 *
 * SEE ALSO:
 *    VC.h/VC_AllBackends()
 ******************************************************************************/
VCBase *VC_NewGit(void)
{
    return new VCGit;
}

/*******************************************************************************
 * NAME:
 *    VCGit::CheckRepoRoot
 *
 * SYNOPSIS:
 *    bool VCGit::CheckRepoRoot(const std::string &Dir);
 *
 * PARAMETERS:
 *    Dir [I] -- The folder to check
 *
 * FUNCTION:
 *    Checks if a folder is a git root.  .git may be a file (worktrees,
 *    submodules) so we only check it exists.
 *
 * RETURNS:
 *    true -- This is a git root
 *    false -- This is not a git root
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool VCGit::CheckRepoRoot(const std::string &Dir)
{
    OSStatInfo Info;

    return OS_Stat(Dir+"/.git",Info);
}

/*******************************************************************************
 * NAME:
 *    VCGit::GetValidActions
 *
 * SYNOPSIS:
 *    std::set<e_VCActionType> VCGit::GetValidActions(
 *          const std::map<std::string,e_FileStateType> &PathStates);
 *
 * PARAMETERS:
 *    PathStates [I] -- The selected paths and their states
 *
 * FUNCTION:
 *    The same as the base version but adds "unstage".
 *
 * RETURNS:
 *    The set of valid actions.
 *
 * SEE ALSO:
 *    VCBase::GetValidActions()
 ******************************************************************************/
std::set<e_VCActionType> VCGit::GetValidActions(
        const std::map<std::string,e_FileStateType> &PathStates)
{
    std::set<e_VCActionType> Ret;
    std::map<std::string,e_FileStateType>::const_iterator i;
    bool Unstage;

    Ret=VCBase::GetValidActions(PathStates);
    Unstage=true;
    for(i=PathStates.begin();i!=PathStates.end();i++)
        if(i->second!=e_FileState_Modified && i->second!=e_FileState_New)
            Unstage=false;
    if(Unstage)
        Ret.insert(e_VCAction_Unstage);
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    VCGit::MakeCommand
 *
 * SYNOPSIS:
 *    std::vector<VCCommand> VCGit::MakeCommand(e_VCActionType Action,
 *          const std::vector<std::string> &Files,
 *          const std::string &Message);
 *
 * PARAMETERS:
 *    Action [I] -- The action
 *    Files [I] -- The files to act on
 *    Message [I] -- The commit message
 *
 * FUNCTION:
 *    Builds the git commands for an action.
 *
 * RETURNS:
 *    The commands to run.
 *
 * SEE ALSO:
 *    VCBase::MakeCommand()
 ******************************************************************************/
std::vector<VCCommand> VCGit::MakeCommand(e_VCActionType Action,
        const std::vector<std::string> &Files,const std::string &Message)
{
    std::vector<VCCommand> Ret;
    std::vector<std::string> Exists;
    std::vector<std::string> Missing;
    std::vector<std::string> None;
    OSStatInfo Info;
    unsigned int r;

    switch(Action)
    {
        case e_VCAction_Commit:
            Ret.push_back(SimpleCommand({"git","commit","-m",Message},Files));
        break;
        case e_VCAction_Update:
            Ret.push_back(SimpleCommand({"git","pull"},None));
        break;
        case e_VCAction_Push:
            Ret.push_back(SimpleCommand({"git","push"},None));
        break;
        case e_VCAction_Add:
            Ret.push_back(SimpleCommand({"git","add"},Files));
        break;
        case e_VCAction_Remove:
            Ret.push_back(SimpleCommand({"git","rm","-r"},Files));
        break;
        case e_VCAction_Revert:
            for(r=0;r<Files.size();r++)
            {
                if(OS_LStat(Files[r],Info))
                    Exists.push_back(Files[r]);
                else
                    Missing.push_back(Files[r]);
            }
            if(!Exists.empty() || Files.empty())
                Ret.push_back(SimpleCommand({"git","checkout"},Exists));
            if(!Missing.empty())
                Ret.push_back(SimpleCommand({"git","checkout","HEAD"},Missing));
        break;
        case e_VCAction_Resolve:
            Ret.push_back(SimpleCommand({"git","add"},Files));
        break;
        case e_VCAction_Unstage:
            Ret.push_back(SimpleCommand({"git","restore","--staged"},Files));
        break;
        case e_VCAction_Compare:
        case e_VCActionMAX:
        default:
        break;
    }
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    VCGit::GetCommitsToPushSummary
 *
 * SYNOPSIS:
 *    std::string VCGit::GetCommitsToPushSummary(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Works out how many commits are waiting to be pushed.
 *
 * RETURNS:
 *    A description like "2 unpushed commits in 3 branches" or "".
 *
 * SEE ALSO:
 *
 ******************************************************************************/
std::string VCGit::GetCommitsToPushSummary(void)
{
    std::vector<std::string> Branches;
    std::vector<std::string> Revs;
    OSProcessResult Res;
    unsigned int r;
    int UnpushedBranches;
    int UnpushedCommits;
    char Buff[100];
    std::string Ret;

    Res=Run({"for-each-ref",
            "--format=%(refname:short) %(upstream:short) "
            "%(upstream:trackshort)","refs/heads"});
    Branches=VC_SplitLines(Res.StdOut);
    UnpushedBranches=0;
    UnpushedCommits=0;
    for(r=0;r<Branches.size();r++)
    {
        std::istringstream In(Branches[r]);
        std::string Branch;
        std::string Remote;
        std::string Track;
        if(!(In>>Branch>>Remote>>Track))
            continue;
        Res=Run({"rev-list",Branch,"^"+Remote,"--"});
        Revs=VC_SplitLines(Res.StdOut);
        if(!Revs.empty())
            UnpushedBranches++;
        UnpushedCommits+=Revs.size();
    }
    if(UnpushedCommits==0)
        return "";

    snprintf(Buff,sizeof(Buff),"%d unpushed commit%s",UnpushedCommits,
            UnpushedCommits==1?"":"s");
    Ret=Buff;
    if(UnpushedBranches>1)
    {
        snprintf(Buff,sizeof(Buff)," in %d branches",UnpushedBranches);
        Ret+=Buff;
    }
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    VCGit::GetFilesToCommit
 *
 * SYNOPSIS:
 *    std::vector<std::string> VCGit::GetFilesToCommit(
 *          const std::vector<std::string> &Paths);
 *
 * PARAMETERS:
 *    Paths [I] -- The selected paths
 *
 * FUNCTION:
 *    Gets the files that would be committed (relative to the root).
 *
 * RETURNS:
 *    The sorted list of files.
 *
 * SEE ALSO:
 *    VCBase::GetFilesToCommit()
 ******************************************************************************/
std::vector<std::string> VCGit::GetFilesToCommit(
        const std::vector<std::string> &Paths)
{
    std::set<std::string> Files;
    std::vector<std::string> Cached;
    std::vector<std::string> Entries;
    std::string Cols[6];
    OSStatInfo Info;
    unsigned int r;
    unsigned int e;

    for(r=0;r<Paths.size();r++)
    {
        if(OS_Stat(Paths[r],Info) && Info.IsDir)
        {
            GetModifiedFiles(Paths[r],Cached,Entries);
            Entries.insert(Entries.end(),Cached.begin(),Cached.end());
            for(e=0;e<Entries.size();e++)
            {
                if(ParseDiffLine(Entries[e],Cols))
                    Files.insert(RepoRelative(GetRealPath(Cols[5])));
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
 *    VCGit::GetCommitMessagePrefill
 *
 * SYNOPSIS:
 *    std::string VCGit::GetCommitMessagePrefill(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets the merge commit message (if there is one).  Comment lines are
 *    removed.
 *
 * RETURNS:
 *    The message or "".
 *
 * SEE ALSO:
 *
 ******************************************************************************/
std::string VCGit::GetCommitMessagePrefill(void)
{
    std::string Data;
    std::string Ret;
    std::vector<std::string> Lines;
    unsigned int r;

    if(!OS_ReadWholeFile(Root+"/.git/MERGE_MSG",Data))
        return "";
    Lines=VC_SplitLines(Data);
    for(r=0;r<Lines.size();r++)
    {
        if(!Lines[r].empty() && Lines[r][0]=='#')
            continue;
        if(!Ret.empty())
            Ret+="\n";
        Ret+=Lines[r];
    }
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    VCGit::GetPathForConflict
 *
 * SYNOPSIS:
 *    bool VCGit::GetPathForConflict(const std::string &Path,
 *          e_VCConflictType Conflict,std::string &OutFile,bool &IsTemp,
 *          std::string &Error);
 *
 * PARAMETERS:
 *    Path [I] -- The conflicted file
 *    Conflict [I] -- Which side to get
 *    OutFile [O] -- The temp file with that side
 *    IsTemp [O] -- Always true for git
 *    Error [O] -- The error message
 *
 * FUNCTION:
 *    Gets one side of a conflicted file.  The "merged" side is rebuilt with
 *    git merge-file so it has the pre-merged result where there are no
 *    conflicts and the common ancestor where there are.
 *
 * RETURNS:
 *    true -- OutFile was made
 *    false -- There was an error
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool VCGit::GetPathForConflict(const std::string &Path,
        e_VCConflictType Conflict,std::string &OutFile,bool &IsTemp,
        std::string &Error)
{
    std::string Local;
    std::string Base;
    std::string Remote;
    std::string Merged;
    OSProcessResult Res;
    bool Tmp;
    int Stage;

    IsTemp=true;
    if(Conflict==e_VCConflict_Merged)
    {
        if(!GetPathForConflict(Path,e_VCConflict_Local,Local,Tmp,Error) ||
                !GetPathForConflict(Path,e_VCConflict_Base,Base,Tmp,Error) ||
                !GetPathForConflict(Path,e_VCConflict_Remote,Remote,Tmp,
                Error))
        {
            Error="Couldn't access conflict parents";
            return false;
        }
        Res=Run({"merge-file","-p","--diff3",Local,Base,Remote});
        OS_DeleteFile(Local);
        OS_DeleteFile(Base);
        OS_DeleteFile(Remote);
        Merged=BaseFromDiff3(Res.StdOut);
        OutFile=OS_MakeTempFile("weld-tmp-Merged",VC_Extension(Path),Merged);
        if(OutFile.empty())
        {
            Error="Could not make temp file";
            return false;
        }
        return true;
    }

    Stage=1;
    if(Conflict==e_VCConflict_Local)
        Stage=2;
    else if(Conflict==e_VCConflict_Remote)
        Stage=3;
    return TempFileFromCommand({"git","show",":"+std::to_string(Stage)+":"+
            RepoRelative(Path)},Location,VC_ConflictName(Conflict),
            VC_Extension(Path),OutFile,Error);
}

/*******************************************************************************
 * NAME:
 *    VCGit::GetPathForRepoFile
 *
 * SYNOPSIS:
 *    bool VCGit::GetPathForRepoFile(const std::string &Path,
 *          std::string &TempFile,std::string &Error);
 *
 * PARAMETERS:
 *    Path [I] -- The working copy file
 *    TempFile [O] -- The temp file with the HEAD version
 *    Error [O] -- The error message
 *
 * FUNCTION:
 *    Gets the HEAD version of a file.
 *
 * RETURNS:
 *    true -- TempFile was made
 *    false -- There was an error
 *
 * SEE ALSO:
 *    VCBase::GetPathForRepoFile()
 ******************************************************************************/
bool VCGit::GetPathForRepoFile(const std::string &Path,std::string &TempFile,
        std::string &Error)
{
    return TempFileFromCommand({"git","cat-file","blob","HEAD:"+
            RepoRelative(Path)},Root,"",VC_Extension(Path),TempFile,Error);
}

/*******************************************************************************
 * NAME:
 *    VCGit::GetModifiedFiles
 *
 * SYNOPSIS:
 *    void VCGit::GetModifiedFiles(const std::string &Path,
 *          std::vector<std::string> &Cached,
 *          std::vector<std::string> &Entries);
 *
 * PARAMETERS:
 *    Path [I] -- The path to look at (relative to the location)
 *    Cached [O] -- Differences between the index and HEAD
 *    Entries [O] -- Differences between the index and the files on disk
 *
 * FUNCTION:
 *    Gets the raw diff lines for changed files.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    VCGit::UpdateTreeStateCache()
 ******************************************************************************/
void VCGit::GetModifiedFiles(const std::string &Path,
        std::vector<std::string> &Cached,std::vector<std::string> &Entries)
{
    /* Update the index to avoid reading stale status information */
    Run({"update-index","--refresh"});
    Cached=VC_SplitLines(Run({"diff-index","--cached","HEAD","--relative",
            Path}).StdOut);
    Entries=VC_SplitLines(Run({"diff-files","-0","--relative",
            Path}).StdOut);
}

/*******************************************************************************
 * NAME:
 *    VCGit::ParseDiffLine
 *
 * SYNOPSIS:
 *    bool VCGit::ParseDiffLine(const std::string &Line,std::string *Cols);
 *
 * PARAMETERS:
 *    Line [I] -- A line from git diff-index / diff-files
 *    Cols [O] -- 6 strings: old mode, new mode, old sha, new sha, state,
 *                path
 *
 * FUNCTION:
 *    Parses a raw diff line.
 *
 * RETURNS:
 *    true -- The line was parsed
 *    false -- The line was not a diff line
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool VCGit::ParseDiffLine(const std::string &Line,std::string *Cols)
{
    static const std::regex DiffRE(
            ":(\\d+) (\\d+) ([a-z0-9]+) ([a-z0-9]+) ([XADMTU])\\t(.*)");
    std::smatch M;
    int c;

    if(!std::regex_search(Line,M,DiffRE))
        return false;
    for(c=0;c<6;c++)
        Cols[c]=M[c+1].str();
    return true;
}

/*******************************************************************************
 * NAME:
 *    VCGit::GetRealPath
 *
 * SYNOPSIS:
 *    std::string VCGit::GetRealPath(std::string Name);
 *
 * PARAMETERS:
 *    Name [I] -- A path from git output
 *
 * FUNCTION:
 *    Converts a (possibly quoted) path from git into a full path.
 *
 * RETURNS:
 *    The full path.
 *
 * SEE ALSO:
 *    UnquoteGitName()
 ******************************************************************************/
std::string VCGit::GetRealPath(std::string Name)
{
    size_t s;
    size_t e;

    s=Name.find_first_not_of(" \t");
    e=Name.find_last_not_of(" \t");
    if(s==std::string::npos)
        return VC_NormPath(Location);
    Name=Name.substr(s,e-s+1);
    if(!Name.empty() && Name[0]=='"')
        Name=UnquoteGitName(Name);
    return VC_NormPath(Location+"/"+Name);
}

/*******************************************************************************
 * NAME:
 *    VCGit::UpdateTreeStateCache
 *
 * SYNOPSIS:
 *    void VCGit::UpdateTreeStateCache(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The path to update (relative to the location)
 *
 * FUNCTION:
 *    Updates the state of the files at 'Path'.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    VCBase::RefreshState()
 ******************************************************************************/
void VCGit::UpdateTreeStateCache(const std::string &Path)
{
    std::vector<std::string> Cached;
    std::vector<std::string> Entries;
    std::vector<std::string> Ignored;
    std::vector<std::string> Unversioned;
    std::vector<std::string> All;
    std::map<std::string,std::vector<std::string> > Meta;
    std::map<std::string,std::vector<std::string> >::iterator MI;
    std::set<std::string> Staged;
    std::set<std::string> Unstaged;
    std::set<std::string>::iterator SI;
    std::string Cols[6];
    std::string Full;
    std::string Msg;
    e_FileStateType State;
    OSStatInfo Info;
    unsigned int r;
    unsigned int m;

    GetModifiedFiles(Path,Cached,Entries);
    Ignored=VC_SplitLines(Run({"ls-files","--others","--ignored",
            "--exclude-standard","--directory",Path}).StdOut);
    Unversioned=VC_SplitLines(Run({"ls-files","--others",
            "--exclude-standard",Path}).StdOut);

    if(Cached.empty() && Entries.empty() &&
            OS_Stat(Location+"/"+Path,Info) && Info.IsReg)
    {
        /* If we're just updating a single file there's a chance that it
           was previously modified, and now has been edited so that it is
           un-modified */
        TreeCache[GetRealPath(Path)]=e_FileState_Normal;
        return;
    }

    All=Cached;
    All.insert(All.end(),Entries.begin(),Entries.end());
    for(r=0;r<All.size();r++)
    {
        if(!ParseDiffLine(All[r],Cols))
            continue;
        switch(Cols[4][0])
        {
            case 'A':
                State=e_FileState_New;
            break;
            case 'D':
                State=e_FileState_Removed;
            break;
            case 'M':
            case 'T':
                State=e_FileState_Modified;
            break;
            case 'U':
                State=e_FileState_Conflict;
            break;
            case 'X':
            default:
                State=e_FileState_None;
            break;
        }
        Full=GetRealPath(Cols[5]);
        TreeCache[Full]=State;
        /* Git entries can't be MISSING; that's just an unstaged REMOVED */
        AddMissingCacheEntry(Full,State);
        if(Cols[0]!=Cols[1])
        {
            Meta[Full].push_back("Mode changed from "+Cols[0]+" to "+
                    Cols[1]);
        }
        if(Cols[3]==NULL_SHA)
            Unstaged.insert(Full);
        else
            Staged.insert(Full);
    }

    for(SI=Staged.begin();SI!=Staged.end();SI++)
    {
        Meta[*SI].push_back(Unstaged.count(*SI)?"Partially staged":
                "Staged");
    }
    for(MI=Meta.begin();MI!=Meta.end();MI++)
    {
        Msg="";
        for(m=0;m<MI->second.size();m++)
        {
            if(m>0)
                Msg+="; ";
            Msg+=MI->second[m];
        }
        TreeMetaCache[MI->first]=Msg;
    }

    for(r=0;r<Ignored.size();r++)
        TreeCache[GetRealPath(Ignored[r])]=e_FileState_Ignored;
    for(r=0;r<Unversioned.size();r++)
        TreeCache[GetRealPath(Unversioned[r])]=e_FileState_None;
}

/*******************************************************************************
 * NAME:
 *    UnquoteGitName
 *
 * SYNOPSIS:
 *    static std::string UnquoteGitName(const std::string &Name);
 *
 * PARAMETERS:
 *    Name [I] -- A "quoted" name from git (with C style escapes)
 *
 * FUNCTION:
 *    Undoes git's quoting of file names with special characters.
 *
 * RETURNS:
 *    The real name.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static std::string UnquoteGitName(const std::string &Name)
{
    std::string Ret;
    size_t r;
    size_t End;
    int Val;
    int d;

    End=Name.size();
    if(End>0 && Name[End-1]=='"')
        End--;
    for(r=1;r<End;r++)
    {
        if(Name[r]!='\\' || r+1>=End)
        {
            Ret+=Name[r];
            continue;
        }
        r++;
        switch(Name[r])
        {
            case 'n':
                Ret+='\n';
            break;
            case 't':
                Ret+='\t';
            break;
            case 'a':
                Ret+='\a';
            break;
            case 'b':
                Ret+='\b';
            break;
            case 'f':
                Ret+='\f';
            break;
            case 'r':
                Ret+='\r';
            break;
            case 'v':
                Ret+='\v';
            break;
            default:
                if(Name[r]>='0' && Name[r]<='7')
                {
                    Val=0;
                    for(d=0;d<3 && r<End && Name[r]>='0' && Name[r]<='7';d++)
                    {
                        Val=Val*8+(Name[r]-'0');
                        r++;
                    }
                    r--;
                    Ret+=(char)Val;
                }
                else
                {
                    Ret+=Name[r];
                }
            break;
        }
    }
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    BaseFromDiff3
 *
 * SYNOPSIS:
 *    static std::string BaseFromDiff3(const std::string &Merged);
 *
 * PARAMETERS:
 *    Merged [I] -- The output of "git merge-file -p --diff3"
 *
 * FUNCTION:
 *    Replaces each diff3 style conflict block with just the base text
 *    (wrapped in "==== BASE ====" markers).
 *
 * RETURNS:
 *    The new text.
 *
 * SEE ALSO:
 *    VCGit::GetPathForConflict()
 ******************************************************************************/
static std::string BaseFromDiff3(const std::string &Merged)
{
    std::vector<std::string> Lines;
    std::string Ret;
    std::string Base;
    size_t Start;
    size_t End;
    int Mode;      // 0 = normal, 1 = local, 2 = base, 3 = remote

    Start=0;
    while(Start<Merged.size())
    {
        End=Merged.find('\n',Start);
        if(End==std::string::npos)
        {
            Lines.push_back(Merged.substr(Start));
            break;
        }
        Lines.push_back(Merged.substr(Start,End-Start+1));
        Start=End+1;
    }

    Mode=0;
    for(const std::string &L : Lines)
    {
        if(Mode==0 && L.compare(0,7,"<<<<<<<")==0)
        {
            Mode=1;
            Base="";
        }
        else if(Mode==1 && L.compare(0,7,"|||||||")==0)
        {
            Mode=2;
        }
        else if(Mode==2 && L.compare(0,7,"=======")==0)
        {
            Mode=3;
        }
        else if(Mode==3 && L.compare(0,7,">>>>>>>")==0)
        {
            Ret+="==== BASE ====\n"+Base+"==== BASE ====\n";
            Mode=0;
        }
        else if(Mode==0)
        {
            Ret+=L;
        }
        else if(Mode==2)
        {
            Base+=L;
        }
    }
    return Ret;
}
