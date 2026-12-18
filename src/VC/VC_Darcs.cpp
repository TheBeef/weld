/*******************************************************************************
 * FILENAME:
 *    VC_Darcs.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Darcs version control backend.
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

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/
class VCDarcs : public VCBase
{
    public:
        const char *GetName(void) {return "Darcs";}
        const char *GetCmd(void) {return "darcs";}
        const char *GetVCDir(void) {return "_darcs";}
        std::vector<VCCommand> MakeCommand(e_VCActionType Action,
                const std::vector<std::string> &Files,
                const std::string &Message);
        bool GetPathForRepoFile(const std::string &Path,
                std::string &TempFile,std::string &Error);

    protected:
        void UpdateTreeStateCache(const std::string &Path);

    private:
        std::map<std::string,std::string> ReverseRenames;
};

/*** FUNCTION PROTOTYPES      ***/

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    VC_NewDarcs
 *
 * SYNOPSIS:
 *    VCBase *VC_NewDarcs(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Makes a new Darcs backend.
 *
 * RETURNS:
 *    The new backend.
 *
 * SEE ALSO:
 *    VC.h/VC_AllBackends()
 ******************************************************************************/
VCBase *VC_NewDarcs(void)
{
    return new VCDarcs;
}

/*******************************************************************************
 * NAME:
 *    VCDarcs::MakeCommand
 *
 * SYNOPSIS:
 *    std::vector<VCCommand> VCDarcs::MakeCommand(e_VCActionType Action,
 *          const std::vector<std::string> &Files,
 *          const std::string &Message);
 *
 * PARAMETERS:
 *    Action [I] -- The action
 *    Files [I] -- The files to act on
 *    Message [I] -- The commit message
 *
 * FUNCTION:
 *    Builds the darcs commands for an action.
 *
 * RETURNS:
 *    The commands to run.
 *
 * SEE ALSO:
 *    VCBase::MakeCommand()
 ******************************************************************************/
std::vector<VCCommand> VCDarcs::MakeCommand(e_VCActionType Action,
        const std::vector<std::string> &Files,const std::string &Message)
{
    std::vector<VCCommand> Ret;
    std::vector<std::string> None;

    switch(Action)
    {
        case e_VCAction_Commit:
            Ret.push_back(SimpleCommand({"darcs","record","-a","-m",Message},
                    None));
        break;
        case e_VCAction_Update:
            Ret.push_back(SimpleCommand({"darcs","pull","-a"},None));
        break;
        case e_VCAction_Push:
            Ret.push_back(SimpleCommand({"darcs","push","-a"},None));
        break;
        case e_VCAction_Add:
            Ret.push_back(SimpleCommand({"darcs","add","-r"},Files));
        break;
        case e_VCAction_Remove:
            Ret.push_back(SimpleCommand({"darcs","remove","-r"},Files));
        break;
        case e_VCAction_Revert:
            Ret.push_back(SimpleCommand({"darcs","revert","-a"},Files));
        break;
        case e_VCAction_Compare:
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
 *    VCDarcs::GetPathForRepoFile
 *
 * SYNOPSIS:
 *    bool VCDarcs::GetPathForRepoFile(const std::string &Path,
 *          std::string &TempFile,std::string &Error);
 *
 * PARAMETERS:
 *    Path [I] -- The working copy file
 *    TempFile [O] -- The temp file with the repository version
 *    Error [O] -- The error message
 *
 * FUNCTION:
 *    Gets the recorded version of a file (following renames).
 *
 * RETURNS:
 *    true -- TempFile was made
 *    false -- There was an error
 *
 * SEE ALSO:
 *    VCBase::GetPathForRepoFile()
 ******************************************************************************/
bool VCDarcs::GetPathForRepoFile(const std::string &Path,
        std::string &TempFile,std::string &Error)
{
    std::string Real;

    Real=VC_NormPath(Path);
    if(ReverseRenames.count(Real))
        Real=ReverseRenames[Real];
    return TempFileFromCommand({"darcs","show","contents",RepoRelative(Real)},
            Root,"",VC_Extension(Path),TempFile,Error);
}

/*******************************************************************************
 * NAME:
 *    VCDarcs::UpdateTreeStateCache
 *
 * SYNOPSIS:
 *    void VCDarcs::UpdateTreeStateCache(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The path to update
 *
 * FUNCTION:
 *    Updates the state of the files using "darcs whatsnew".
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    VCBase::RefreshState()
 ******************************************************************************/
void VCDarcs::UpdateTreeStateCache(const std::string &Path)
{
    std::vector<std::string> Lines;
    std::map<std::string,std::string> Renames;
    std::map<std::string,std::string>::iterator i;
    std::string Key;
    std::string Name;
    std::string Full;
    std::string OldName;
    e_FileStateType State;
    OSStatInfo Info;
    unsigned int r;
    size_t Sp;

    Lines=VC_SplitLines(Run({"whatsnew","-sl","--machine-readable"}).StdOut);
    if(Lines.empty() && OS_Stat(Location+"/"+Path,Info) && Info.IsReg)
    {
        TreeCache[VC_NormPath(Location+"/"+Path)]=e_FileState_Normal;
        return;
    }

    ReverseRenames.clear();
    for(r=0;r<Lines.size();r++)
    {
        if(Lines[r].find_first_not_of(" \t")==std::string::npos ||
                Lines[r].compare(0,4,"What")==0)
        {
            continue;
        }
        Sp=Lines[r].find(' ');
        if(Sp==std::string::npos)
            continue;
        Key=Lines[r].substr(0,Sp);
        Name=Lines[r].substr(Sp+1);
        Full=VC_NormPath(Location+"/"+Name);
        if(Key=="F")
            OldName=Full;
        if(Key=="T" && !OldName.empty())
        {
            Renames[OldName]=Full;
            OldName="";
        }

        if(Key=="A")
            State=e_FileState_New;
        else if(Key=="M")
            State=e_FileState_Modified;
        else if(Key=="M!")
            State=e_FileState_Conflict;
        else if(Key=="R")
            State=e_FileState_Removed;
        else if(Key=="F")
            State=e_FileState_NonExist;
        else if(Key=="T")
            State=e_FileState_Renamed;
        else
            State=e_FileState_None;
        TreeCache[Full]=State;
    }

    for(i=Renames.begin();i!=Renames.end();i++)
    {
        ReverseRenames[i->second]=i->first;
        TreeMetaCache[i->second]=RepoRelative(i->first)+" \xE2\x9E\xA1 "+
                RepoRelative(i->second);
    }
}
