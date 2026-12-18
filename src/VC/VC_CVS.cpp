/*******************************************************************************
 * FILENAME:
 *    VC_CVS.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the CVS version control backend.
 *
 * COPYRIGHT:
 *    Copyright 2026 by Paul Hutchinson
 *    Derived from Meld, Copyright (C) 2002-2005 Stephen Kennedy,
 *    2015 Kai Willadsen and others.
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

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/
class VCCVS : public VCBase
{
    public:
        const char *GetName(void) {return "CVS";}
        const char *GetCmd(void) {return "cvs";}
        const char *GetVCDir(void) {return "CVS";}
        bool RootWalk(void) {return false;}
        std::vector<VCCommand> MakeCommand(e_VCActionType Action,
                const std::vector<std::string> &Files,
                const std::string &Message);
        bool GetPathForRepoFile(const std::string &Path,
                std::string &TempFile,std::string &Error);

    protected:
        void UpdateTreeStateCache(const std::string &Path);
};

/*** FUNCTION PROTOTYPES      ***/

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    VC_NewCVS
 *
 * SYNOPSIS:
 *    VCBase *VC_NewCVS(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Makes a new CVS backend.
 *
 * RETURNS:
 *    The new backend.
 *
 * SEE ALSO:
 *    VC.h/VC_AllBackends()
 ******************************************************************************/
VCBase *VC_NewCVS(void)
{
    return new VCCVS;
}

/*******************************************************************************
 * NAME:
 *    VCCVS::MakeCommand
 *
 * SYNOPSIS:
 *    std::vector<VCCommand> VCCVS::MakeCommand(e_VCActionType Action,
 *          const std::vector<std::string> &Files,
 *          const std::string &Message);
 *
 * PARAMETERS:
 *    Action [I] -- The action
 *    Files [I] -- The files to act on
 *    Message [I] -- The commit message
 *
 * FUNCTION:
 *    Builds the cvs commands for an action.  Adding a file also adds each
 *    of the folders above it.
 *
 * RETURNS:
 *    The commands to run.
 *
 * SEE ALSO:
 *    VCBase::MakeCommand()
 ******************************************************************************/
std::vector<VCCommand> VCCVS::MakeCommand(e_VCActionType Action,
        const std::vector<std::string> &Files,const std::string &Message)
{
    std::vector<VCCommand> Ret;
    std::vector<std::string> None;
    std::vector<std::string> AddArgs;
    std::string Rel;
    OSStatInfo Info;
    unsigned int r;
    size_t Pos;

    switch(Action)
    {
        case e_VCAction_Commit:
            Ret.push_back(SimpleCommand({"cvs","commit","-m",Message},Files));
        break;
        case e_VCAction_Update:
            Ret.push_back(SimpleCommand({"cvs","update"},None));
        break;
        case e_VCAction_Remove:
            Ret.push_back(SimpleCommand({"cvs","remove","-f"},Files));
        break;
        case e_VCAction_Revert:
            Ret.push_back(SimpleCommand({"cvs","update","-C"},Files));
        break;
        case e_VCAction_Add:
            for(r=0;r<Files.size();r++)
            {
                if(!(OS_Stat(Files[r],Info) && Info.IsReg))
                    continue;
                Rel=RepoRelative(Files[r]);
                Pos=0;
                for(;;)
                {
                    Pos=Rel.find('/',Pos);
                    if(Pos==std::string::npos)
                        break;
                    AddArgs.push_back(Root+"/"+Rel.substr(0,Pos));
                    Pos++;
                }
                AddArgs.push_back(Root+"/"+Rel);
            }
            Ret.push_back(SimpleCommand({"cvs","add"},AddArgs));
        break;
        case e_VCAction_Compare:
        case e_VCAction_Push:
        case e_VCAction_Resolve:
        case e_VCAction_Unstage:
        case e_VCActionMAX:
        default:
        break;
    }
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    VCCVS::GetPathForRepoFile
 *
 * SYNOPSIS:
 *    bool VCCVS::GetPathForRepoFile(const std::string &Path,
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
bool VCCVS::GetPathForRepoFile(const std::string &Path,std::string &TempFile,
        std::string &Error)
{
    return TempFileFromCommand({"cvs","-q","update","-p",RepoRelative(Path)},
            Root,"",VC_Extension(Path),TempFile,Error);
}

/*******************************************************************************
 * NAME:
 *    VCCVS::UpdateTreeStateCache
 *
 * SYNOPSIS:
 *    void VCCVS::UpdateTreeStateCache(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The path to update
 *
 * FUNCTION:
 *    Updates the state of the files using "cvs status".
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    VCBase::RefreshState()
 ******************************************************************************/
void VCCVS::UpdateTreeStateCache(const std::string &Path)
{
    std::vector<std::string> Files;
    std::vector<std::string> Lines;
    std::vector<std::string> Entries;
    std::vector<std::string> Args;
    std::string Loc;
    std::string Key;
    std::string Full;
    e_FileStateType State;
    OSStatInfo Info;
    std::error_code EC;
    unsigned int r;
    size_t Colon;

    Loc=VC_NormPath(Location+"/"+Path);
    if(OS_Stat(Loc,Info) && Info.IsDir)
    {
        for(auto It=std::filesystem::recursive_directory_iterator(
                OS_Path(Loc),EC);
                !EC && It!=std::filesystem::recursive_directory_iterator();
                It.increment(EC))
        {
            if(It->is_directory() && It->path().filename()=="CVS")
            {
                It.disable_recursion_pending();
                continue;
            }
            if(It->is_regular_file())
            {
                Files.push_back(OS_RelPath(VC_NormPath(OS_PathStr(
                        It->path())),VC_NormPath(Location)));
            }
        }
    }
    else
    {
        Files.push_back(Path);
    }

    Args={"-Q","status"};
    Args.insert(Args.end(),Files.begin(),Files.end());
    Lines=VC_SplitLines(Run(Args).StdOut);
    for(r=0;r<Lines.size();r++)
        if(Lines[r].compare(0,5,"File:")==0)
            Entries.push_back(Lines[r]);

    if(Entries.empty() && OS_Stat(Loc,Info) && Info.IsReg)
    {
        TreeCache[Loc]=e_FileState_Normal;
        return;
    }

    for(r=0;r<Files.size() && r<Entries.size();r++)
    {
        Colon=Entries[r].rfind(':');
        Key=Entries[r].substr(Colon+1);
        Key.erase(0,Key.find_first_not_of(" \t"));
        Key.erase(Key.find_last_not_of(" \t")+1);
        if(Key=="Locally Added")
            State=e_FileState_New;
        else if(Key=="Up-to-date")
            State=e_FileState_Normal;
        else if(Key=="Locally Modified")
            State=e_FileState_Modified;
        else if(Key=="Locally Removed")
            State=e_FileState_Removed;
        else
            State=e_FileState_None;
        Full=VC_NormPath(Location+"/"+Files[r]);
        TreeCache[Full]=State;
        AddMissingCacheEntry(Full,State);
    }
}
