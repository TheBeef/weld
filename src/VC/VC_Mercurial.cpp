/*******************************************************************************
 * FILENAME:
 *    VC_Mercurial.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Mercurial version control backend.
 *
 * COPYRIGHT:
 *    Copyright 2026 by Paul Hutchinson
 *    Derived from Meld, Copyright (C) 2002-2005 Stephen Kennedy,
 *    2015 Kai Willadsen.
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
class VCMercurial : public VCBase
{
    public:
        const char *GetName(void) {return "Mercurial";}
        const char *GetCmd(void) {return "hg";}
        const char *GetVCDir(void) {return ".hg";}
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
 *    VC_NewMercurial
 *
 * SYNOPSIS:
 *    VCBase *VC_NewMercurial(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Makes a new Mercurial backend.
 *
 * RETURNS:
 *    The new backend.
 *
 * SEE ALSO:
 *    VC.h/VC_AllBackends()
 ******************************************************************************/
VCBase *VC_NewMercurial(void)
{
    return new VCMercurial;
}

/*******************************************************************************
 * NAME:
 *    VCMercurial::MakeCommand
 *
 * SYNOPSIS:
 *    std::vector<VCCommand> VCMercurial::MakeCommand(e_VCActionType Action,
 *          const std::vector<std::string> &Files,
 *          const std::string &Message);
 *
 * PARAMETERS:
 *    Action [I] -- The action
 *    Files [I] -- The files to act on
 *    Message [I] -- The commit message
 *
 * FUNCTION:
 *    Builds the hg commands for an action.
 *
 * RETURNS:
 *    The commands to run.
 *
 * SEE ALSO:
 *    VCBase::MakeCommand()
 ******************************************************************************/
std::vector<VCCommand> VCMercurial::MakeCommand(e_VCActionType Action,
        const std::vector<std::string> &Files,const std::string &Message)
{
    std::vector<VCCommand> Ret;
    std::vector<std::string> None;

    switch(Action)
    {
        case e_VCAction_Commit:
            Ret.push_back(SimpleCommand({"hg","commit","-m",Message},Files));
        break;
        case e_VCAction_Update:
            Ret.push_back(SimpleCommand({"hg","pull","-u"},None));
        break;
        case e_VCAction_Add:
            Ret.push_back(SimpleCommand({"hg","add"},Files));
        break;
        case e_VCAction_Remove:
            Ret.push_back(SimpleCommand({"hg","rm"},Files));
        break;
        case e_VCAction_Revert:
            Ret.push_back(SimpleCommand({"hg","revert"},Files));
        break;
        case e_VCAction_Push:
            Ret.push_back(SimpleCommand({"hg","push"},None));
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
 *    VCMercurial::GetPathForRepoFile
 *
 * SYNOPSIS:
 *    bool VCMercurial::GetPathForRepoFile(const std::string &Path,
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
bool VCMercurial::GetPathForRepoFile(const std::string &Path,
        std::string &TempFile,std::string &Error)
{
    return TempFileFromCommand({"hg","cat",RepoRelative(Path)},Root,"",
            VC_Extension(Path),TempFile,Error);
}

/*******************************************************************************
 * NAME:
 *    VCMercurial::UpdateTreeStateCache
 *
 * SYNOPSIS:
 *    void VCMercurial::UpdateTreeStateCache(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The path to update
 *
 * FUNCTION:
 *    Updates the state of the files at 'Path' using "hg status -A".
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    VCBase::RefreshState()
 ******************************************************************************/
void VCMercurial::UpdateTreeStateCache(const std::string &Path)
{
    std::vector<std::string> Entries;
    std::string Full;
    e_FileStateType State;
    OSStatInfo Info;
    unsigned int r;
    size_t Sp;

    Entries=VC_SplitLines(Run({"status","-A",Path}).StdOut);
    if(Entries.empty() && OS_Stat(Location+"/"+Path,Info) && Info.IsReg)
    {
        TreeCache[VC_NormPath(Location+"/"+Path)]=e_FileState_Normal;
        return;
    }

    for(r=0;r<Entries.size();r++)
    {
        Sp=Entries[r].find(' ');
        if(Sp==std::string::npos)
            continue;
        switch(Entries[r][0])
        {
            case 'A':
                State=e_FileState_New;
            break;
            case 'C':
                State=e_FileState_Normal;
            break;
            case '!':
                State=e_FileState_Missing;
            break;
            case 'I':
                State=e_FileState_Ignored;
            break;
            case 'M':
                State=e_FileState_Modified;
            break;
            case 'R':
                State=e_FileState_Removed;
            break;
            case '?':
            default:
                State=e_FileState_None;
            break;
        }
        Full=VC_NormPath(Location+"/"+Entries[r].substr(Sp+1));
        TreeCache[Full]=State;
        AddMissingCacheEntry(Full,State);
    }
}
