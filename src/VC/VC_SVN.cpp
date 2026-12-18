/*******************************************************************************
 * FILENAME:
 *    VC_SVN.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Subversion version control backend.
 *
 * COPYRIGHT:
 *    Copyright 2026 by Paul Hutchinson
 *    Derived from Meld, Copyright (C) 2002-2005 Stephen Kennedy,
 *    2011-2015 Kai Willadsen and others.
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
#include <regex>
#include <string.h>

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/
class VCSVN : public VCBase
{
    public:
        const char *GetName(void) {return "Subversion";}
        const char *GetCmd(void) {return "svn";}
        const char *GetVCDir(void) {return ".svn";}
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
};

/*** FUNCTION PROTOTYPES      ***/
static std::string XMLUnescape(const std::string &Str);
static std::vector<std::string> GlobFiles(const std::string &Dir,
        const std::string &Prefix);

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    VC_NewSVN
 *
 * SYNOPSIS:
 *    VCBase *VC_NewSVN(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Makes a new Subversion backend.
 *
 * RETURNS:
 *    The new backend.
 *
 * SEE ALSO:
 *    VC.h/VC_AllBackends()
 ******************************************************************************/
VCBase *VC_NewSVN(void)
{
    return new VCSVN;
}

/*******************************************************************************
 * NAME:
 *    VCSVN::MakeCommand
 *
 * SYNOPSIS:
 *    std::vector<VCCommand> VCSVN::MakeCommand(e_VCActionType Action,
 *          const std::vector<std::string> &Files,
 *          const std::string &Message);
 *
 * PARAMETERS:
 *    Action [I] -- The action
 *    Files [I] -- The files to act on
 *    Message [I] -- The commit message
 *
 * FUNCTION:
 *    Builds the svn commands for an action.
 *
 * RETURNS:
 *    The commands to run.
 *
 * SEE ALSO:
 *    VCBase::MakeCommand()
 ******************************************************************************/
std::vector<VCCommand> VCSVN::MakeCommand(e_VCActionType Action,
        const std::vector<std::string> &Files,const std::string &Message)
{
    std::vector<VCCommand> Ret;
    std::vector<std::string> None;
    std::vector<std::string> PlainFiles;
    VCCommand Cmd;
    OSStatInfo Info;
    unsigned int r;

    switch(Action)
    {
        case e_VCAction_Commit:
            Ret.push_back(SimpleCommand({"svn","commit","-m",Message},Files));
        break;
        case e_VCAction_Update:
            Ret.push_back(SimpleCommand({"svn","update"},None));
        break;
        case e_VCAction_Remove:
            Ret.push_back(SimpleCommand({"svn","rm","--force"},Files));
        break;
        case e_VCAction_Revert:
            Ret.push_back(SimpleCommand({"svn","revert"},Files));
        break;
        case e_VCAction_Resolve:
            Ret.push_back(SimpleCommand({"svn","resolve","--accept=working"},
                    Files));
        break;
        case e_VCAction_Add:
            /* Folders are added from their parent folder */
            for(r=0;r<Files.size();r++)
            {
                if(OS_Stat(Files[r],Info) && Info.IsDir)
                {
                    Cmd.Args={"svn","add"};
                    Cmd.WorkingDir=OS_DirName(Files[r]);
                    Cmd.Files={Files[r]};
                    Ret.push_back(Cmd);
                }
                else
                {
                    PlainFiles.push_back(Files[r]);
                }
            }
            if(!PlainFiles.empty() || Files.empty())
            {
                Cmd.Args={"svn","add"};
                Cmd.WorkingDir=Location;
                Cmd.Files=PlainFiles;
                Ret.push_back(Cmd);
            }
        break;
        case e_VCAction_Compare:
        case e_VCAction_Push:
        case e_VCAction_Unstage:
        case e_VCActionMAX:
        default:
        break;
    }
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    VCSVN::GetPathForRepoFile
 *
 * SYNOPSIS:
 *    bool VCSVN::GetPathForRepoFile(const std::string &Path,
 *          std::string &TempFile,std::string &Error);
 *
 * PARAMETERS:
 *    Path [I] -- The working copy file
 *    TempFile [O] -- The temp file with the BASE version
 *    Error [O] -- The error message
 *
 * FUNCTION:
 *    Gets the BASE version of a file.
 *
 * RETURNS:
 *    true -- TempFile was made
 *    false -- There was an error
 *
 * SEE ALSO:
 *    VCBase::GetPathForRepoFile()
 ******************************************************************************/
bool VCSVN::GetPathForRepoFile(const std::string &Path,std::string &TempFile,
        std::string &Error)
{
    return TempFileFromCommand({"svn","cat","-r","BASE",RepoRelative(Path)},
            Root,"",VC_Extension(Path),TempFile,Error);
}

/*******************************************************************************
 * NAME:
 *    VCSVN::GetPathForConflict
 *
 * SYNOPSIS:
 *    bool VCSVN::GetPathForConflict(const std::string &Path,
 *          e_VCConflictType Conflict,std::string &OutFile,bool &IsTemp,
 *          std::string &Error);
 *
 * PARAMETERS:
 *    Path [I] -- The conflicted file
 *    Conflict [I] -- Which side to get
 *    OutFile [O] -- The file with that side
 *    IsTemp [O] -- Always false (svn leaves these files in the working
 *                  copy)
 *    Error [O] -- The error message
 *
 * FUNCTION:
 *    Finds the file svn left for one side of a conflict.  SVN has merge
 *    conflicts (.working / .merge-left.r* / .merge-right.r*) and update
 *    conflicts (.mine / .rOLD / .rNEW).
 *
 * RETURNS:
 *    true -- OutFile was set
 *    false -- There was an error
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool VCSVN::GetPathForConflict(const std::string &Path,
        e_VCConflictType Conflict,std::string &OutFile,bool &IsTemp,
        std::string &Error)
{
    OSStatInfo Info;
    std::vector<std::string> Found;
    std::string Dir;
    std::string Name;
    bool MergeType;

    IsTemp=false;
    if(Conflict==e_VCConflict_Merged)
    {
        OutFile=Path;
        return true;
    }

    Dir=OS_DirName(Path);
    Name=OS_BaseName(Path);
    if(OS_Stat(Path+".working",Info))
    {
        MergeType=true;
    }
    else if(OS_Stat(Path+".mine",Info))
    {
        MergeType=false;
    }
    else
    {
        Error="No known conflict type found";
        return false;
    }

    if(Conflict==e_VCConflict_Base)
    {
        OutFile=Path+(MergeType?".working":".mine");
        return true;
    }

    if(MergeType)
    {
        Found=GlobFiles(Dir,Name+(Conflict==e_VCConflict_Local?
                ".merge-left.r":".merge-right.r"));
        if(Found.empty())
        {
            Error="Conflict file does not exist";
            return false;
        }
        OutFile=Found[0];
        return true;
    }

    Found=GlobFiles(Dir,Name+".r");
    if(Found.empty())
    {
        Error="Conflict file does not exist";
        return false;
    }
    OutFile=(Conflict==e_VCConflict_Local)?Found.front():Found.back();
    return true;
}

/*******************************************************************************
 * NAME:
 *    VCSVN::UpdateTreeStateCache
 *
 * SYNOPSIS:
 *    void VCSVN::UpdateTreeStateCache(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The path to update
 *
 * FUNCTION:
 *    Updates the state of the files at 'Path' using the XML output of
 *    "svn status -v".
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    VCBase::RefreshState()
 ******************************************************************************/
void VCSVN::UpdateTreeStateCache(const std::string &Path)
{
    static const std::regex EntryRE(
            "<entry[^>]*path=\"([^\"]*)\"[^>]*>([\\s\\S]*?)</entry>");
    static const std::regex StatusRE("<wc-status([^>]*)>");
    static const std::regex ItemRE("item=\"([^\"]*)\"");
    static const std::regex RevRE("revision=\"([^\"]*)\"");
    std::string XML;
    std::string Full;
    std::string Item;
    std::string Attrs;
    std::smatch SM;
    std::smatch AM;
    e_FileStateType State;

    XML=Run({"status","-v","--xml",Path}).StdOut;
    for(auto It=std::sregex_iterator(XML.begin(),XML.end(),EntryRE);
            It!=std::sregex_iterator();++It)
    {
        Full=XMLUnescape((*It)[1].str());
        if(Full.empty())
            continue;
        if(!OS_IsAbsPath(Full))
            Full=Location+"/"+Full;
        Full=VC_NormPath(Full);

        std::string Body=(*It)[2].str();
        if(!std::regex_search(Body,SM,StatusRE))
            continue;
        Attrs=SM[1].str();
        if(!std::regex_search(Attrs,AM,ItemRE))
            continue;
        Item=AM[1].str();
        if(Item.empty())
            continue;

        if(Item=="added")
            State=e_FileState_New;
        else if(Item=="normal")
            State=e_FileState_Normal;
        else if(Item=="missing")
            State=e_FileState_Missing;
        else if(Item=="ignored")
            State=e_FileState_Ignored;
        else if(Item=="modified")
            State=e_FileState_Modified;
        else if(Item=="deleted")
            State=e_FileState_Removed;
        else if(Item=="conflicted")
            State=e_FileState_Conflict;
        else
            State=e_FileState_None;

        TreeCache[Full]=State;
        if(std::regex_search(Attrs,AM,RevRE))
            TreeMetaCache[Full]="Rev "+AM[1].str();
        else
            TreeMetaCache[Full]="";
        AddMissingCacheEntry(Full,State);
    }
}

/*******************************************************************************
 * NAME:
 *    XMLUnescape
 *
 * SYNOPSIS:
 *    static std::string XMLUnescape(const std::string &Str);
 *
 * PARAMETERS:
 *    Str [I] -- The XML attribute text
 *
 * FUNCTION:
 *    Converts the standard XML entities back into chars.
 *
 * RETURNS:
 *    The unescaped string.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static std::string XMLUnescape(const std::string &Str)
{
    static const char *Ents[][2]=
    {
        {"&amp;","&"},
        {"&lt;","<"},
        {"&gt;",">"},
        {"&quot;","\""},
        {"&apos;","'"},
    };
    std::string Ret;
    size_t r;
    unsigned int e;
    bool Done;

    for(r=0;r<Str.size();r++)
    {
        Done=false;
        if(Str[r]=='&')
        {
            for(e=0;e<sizeof(Ents)/sizeof(Ents[0]);e++)
            {
                if(Str.compare(r,strlen(Ents[e][0]),Ents[e][0])==0)
                {
                    Ret+=Ents[e][1];
                    r+=strlen(Ents[e][0])-1;
                    Done=true;
                    break;
                }
            }
        }
        if(!Done)
            Ret+=Str[r];
    }
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    GlobFiles
 *
 * SYNOPSIS:
 *    static std::vector<std::string> GlobFiles(const std::string &Dir,
 *          const std::string &Prefix);
 *
 * PARAMETERS:
 *    Dir [I] -- The folder to look in
 *    Prefix [I] -- The start of the file names to find
 *
 * FUNCTION:
 *    Finds files that start with a prefix (the same as glob("prefix*")).
 *
 * RETURNS:
 *    The sorted list of full paths.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static std::vector<std::string> GlobFiles(const std::string &Dir,
        const std::string &Prefix)
{
    std::vector<std::string> Ret;
    std::error_code EC;
    std::string Name;

    std::filesystem::directory_iterator It(OS_Path(Dir),EC);
    if(EC)
        return Ret;
    for(;It!=std::filesystem::directory_iterator();It.increment(EC))
    {
        if(EC)
            break;
        Name=OS_PathStr(It->path().filename());
        if(Name.compare(0,Prefix.size(),Prefix)==0)
            Ret.push_back(OS_PathStr(It->path()));
    }
    std::sort(Ret.begin(),Ret.end());
    return Ret;
}
