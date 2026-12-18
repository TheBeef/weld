/*******************************************************************************
 * FILENAME:
 *    VC_Bazaar.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Bazaar version control backend.
 *
 * COPYRIGHT:
 *    Copyright 2026 by Paul Hutchinson
 *    Derived from Meld, Copyright (C) 2002-2005 Stephen Kennedy,
 *    2005 Aaron Bentley, 2015 Kai Willadsen.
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
#include <regex>

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/
class VCBazaar : public VCBase
{
    public:
        const char *GetName(void) {return "Bazaar";}
        const char *GetCmd(void) {return "bzr";}
        const char *GetVCDir(void) {return ".bzr";}
        std::vector<VCCommand> MakeCommand(e_VCActionType Action,
                const std::vector<std::string> &Files,
                const std::string &Message);
        bool GetPathForRepoFile(const std::string &Path,
                std::string &TempFile,std::string &Error);
        bool GetPathForConflict(const std::string &Path,
                e_VCConflictType Conflict,std::string &OutFile,bool &IsTemp,
                std::string &Error);

    protected:
        void UpdateTreeStateCache(const std::string &Path);

    private:
        std::vector<std::string> Cmd(std::vector<std::string> Args);
};

/*** FUNCTION PROTOTYPES      ***/

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    VC_NewBazaar
 *
 * SYNOPSIS:
 *    VCBase *VC_NewBazaar(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Makes a new Bazaar backend.
 *
 * RETURNS:
 *    The new backend.
 *
 * SEE ALSO:
 *    VC.h/VC_AllBackends()
 ******************************************************************************/
VCBase *VC_NewBazaar(void)
{
    return new VCBazaar;
}

/*******************************************************************************
 * NAME:
 *    VCBazaar::Cmd
 *
 * SYNOPSIS:
 *    std::vector<std::string> VCBazaar::Cmd(std::vector<std::string> Args);
 *
 * PARAMETERS:
 *    Args [I] -- The bzr arguments
 *
 * FUNCTION:
 *    Builds a full bzr command line (with the no alias / no plugin args).
 *
 * RETURNS:
 *    The command line.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
std::vector<std::string> VCBazaar::Cmd(std::vector<std::string> Args)
{
    Args.insert(Args.begin(),{"bzr","--no-aliases","--no-plugins"});
    return Args;
}

/*******************************************************************************
 * NAME:
 *    VCBazaar::MakeCommand
 *
 * SYNOPSIS:
 *    std::vector<VCCommand> VCBazaar::MakeCommand(e_VCActionType Action,
 *          const std::vector<std::string> &Files,
 *          const std::string &Message);
 *
 * PARAMETERS:
 *    Action [I] -- The action
 *    Files [I] -- The files to act on
 *    Message [I] -- The commit message
 *
 * FUNCTION:
 *    Builds the bzr commands for an action.
 *
 * RETURNS:
 *    The commands to run.
 *
 * SEE ALSO:
 *    VCBase::MakeCommand()
 ******************************************************************************/
std::vector<VCCommand> VCBazaar::MakeCommand(e_VCActionType Action,
        const std::vector<std::string> &Files,const std::string &Message)
{
    std::vector<VCCommand> Ret;
    std::vector<std::string> None;

    switch(Action)
    {
        case e_VCAction_Add:
            Ret.push_back(SimpleCommand(Cmd({"add"}),Files));
        break;
        case e_VCAction_Commit:
            Ret.push_back(SimpleCommand(Cmd({"commit","-m",Message}),None));
        break;
        case e_VCAction_Revert:
            Ret.push_back(SimpleCommand(Cmd({"revert"}),Files));
        break;
        case e_VCAction_Push:
            Ret.push_back(SimpleCommand(Cmd({"push"}),None));
        break;
        case e_VCAction_Update:
            Ret.push_back(SimpleCommand(Cmd({"pull"}),None));
        break;
        case e_VCAction_Resolve:
            Ret.push_back(SimpleCommand(Cmd({"resolve"}),Files));
        break;
        case e_VCAction_Remove:
            Ret.push_back(SimpleCommand(Cmd({"rm"}),Files));
        break;
        case e_VCAction_Compare:
        case e_VCAction_Unstage:
        case e_VCActionMAX:
        default:
        break;
    }
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    VCBazaar::GetPathForRepoFile
 *
 * SYNOPSIS:
 *    bool VCBazaar::GetPathForRepoFile(const std::string &Path,
 *          std::string &TempFile,std::string &Error);
 *
 * PARAMETERS:
 *    Path [I] -- The working copy file
 *    TempFile [O] -- The temp file with the repository version
 *    Error [O] -- The error message
 *
 * FUNCTION:
 *    Gets the repository version of a file.
 *
 * RETURNS:
 *    true -- TempFile was made
 *    false -- There was an error
 *
 * SEE ALSO:
 *    VCBase::GetPathForRepoFile()
 ******************************************************************************/
bool VCBazaar::GetPathForRepoFile(const std::string &Path,
        std::string &TempFile,std::string &Error)
{
    return TempFileFromCommand(Cmd({"cat",RepoRelative(Path)}),Root,"",
            VC_Extension(Path),TempFile,Error);
}

/*******************************************************************************
 * NAME:
 *    VCBazaar::GetPathForConflict
 *
 * SYNOPSIS:
 *    bool VCBazaar::GetPathForConflict(const std::string &Path,
 *          e_VCConflictType Conflict,std::string &OutFile,bool &IsTemp,
 *          std::string &Error);
 *
 * PARAMETERS:
 *    Path [I] -- The conflicted file
 *    Conflict [I] -- Which side to get
 *    OutFile [O] -- The file with that side
 *    IsTemp [O] -- Always false
 *    Error [O] -- The error message
 *
 * FUNCTION:
 *    Gets the file bzr left for one side of a conflict (.BASE, .THIS,
 *    .OTHER).
 *
 * RETURNS:
 *    true -- OutFile was set
 *    false -- The file does not exist
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool VCBazaar::GetPathForConflict(const std::string &Path,
        e_VCConflictType Conflict,std::string &OutFile,bool &IsTemp,
        std::string &Error)
{
    OSStatInfo Info;

    IsTemp=false;
    switch(Conflict)
    {
        case e_VCConflict_Base:
            OutFile=Path+".BASE";
        break;
        case e_VCConflict_Remote:
            OutFile=Path+".OTHER";
        break;
        case e_VCConflict_Local:
            OutFile=Path+".THIS";
        break;
        case e_VCConflict_Merged:
        case e_VCConflictMAX:
        default:
            OutFile=Path;
        break;
    }
    if(!OS_Stat(OutFile,Info))
    {
        Error="Conflict file does not exist";
        return false;
    }
    return true;
}

/*******************************************************************************
 * NAME:
 *    VCBazaar::UpdateTreeStateCache
 *
 * SYNOPSIS:
 *    void VCBazaar::UpdateTreeStateCache(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The path to update
 *
 * FUNCTION:
 *    Updates the state of the files using "bzr status -S".
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    VCBase::RefreshState()
 ******************************************************************************/
void VCBazaar::UpdateTreeStateCache(const std::string &Path)
{
    static const std::regex ValidRE("[ +\\-R?XCP][ NDKM][ */@]\\s*");
    static const std::regex ConflictRE("conflict in (.*)$");
    static const std::regex RenamedRE("^(.*) => (.*)$");
    std::vector<std::string> Entries;
    std::string BranchRoot;
    std::string State3;
    std::string Name;
    std::string Full;
    std::string Meta;
    std::smatch M;
    e_FileStateType S1;
    e_FileStateType S2;
    e_FileStateType Best;
    bool Have1;
    bool Have2;
    bool Have3;
    unsigned int r;

    Entries=VC_SplitLines(OS_RunProcess(Cmd({"root",Path}),
            Location).StdOut);
    if(Entries.empty())
        return;
    BranchRoot=Entries.front();
    Entries=VC_SplitLines(OS_RunProcess(Cmd({"status","-S","--no-pending",
            BranchRoot}),Location).StdOut);

    for(r=0;r<Entries.size();r++)
    {
        if(Entries[r].size()<4)
            continue;
        State3=Entries[r].substr(0,3);
        if(!std::regex_match(State3,ValidRE))
            continue;
        Name=Entries[r].substr(4);
        while(!Name.empty() && (Name.back()==' ' || Name.back()=='\t'))
            Name.erase(Name.size()-1);
        while(!Name.empty() && (Name[0]==' ' || Name[0]=='\t'))
            Name.erase(0,1);
        Meta="";

        Have1=true;
        switch(State3[0])
        {
            case 'R':
                S1=e_FileState_Renamed;
            break;
            case '?':
                S1=e_FileState_None;
            break;
            case 'C':
                S1=e_FileState_Conflict;
            break;
            default:
                S1=e_FileState_Normal;
                Have1=false;
            break;
        }
        Have2=true;
        switch(State3[1])
        {
            case ' ':
                S2=e_FileState_Normal;
            break;
            case 'N':
                S2=e_FileState_New;
            break;
            case 'D':
                S2=e_FileState_Removed;
            break;
            case 'M':
                S2=e_FileState_Modified;
            break;
            default:
                S2=e_FileState_Normal;
                Have2=false;
            break;
        }
        Have3=(State3[2]!=' ');

        if(Have1 && S1==e_FileState_Conflict &&
                std::regex_search(Name,M,ConflictRE))
        {
            Name=M[1].str();
        }
        if(Have1 && S1==e_FileState_Renamed &&
                std::regex_search(Name,M,RenamedRE))
        {
            Meta=M[1].str()+" \xE2\x9E\xA1 "+M[2].str();
            Name=M[2].str();
        }

        /* The highest priority state wins */
        Best=e_FileState_Normal;
        if(Have2 && S2>Best)
            Best=S2;
        if(Have3 && e_FileState_Modified>Best)
            Best=e_FileState_Modified;
        if(Have1 && S1>Best)
            Best=S1;
        if(Have1 && S1==e_FileState_None)
            Best=e_FileState_None;

        Full=VC_NormPath(BranchRoot+"/"+Name);
        TreeCache[Full]=Best;
        TreeMetaCache[Full]=Meta;
        AddMissingCacheEntry(Full,Best);
    }
}
