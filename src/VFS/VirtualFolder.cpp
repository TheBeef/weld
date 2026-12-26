/*******************************************************************************
 * FILENAME:
 *    VirtualFolder.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the class that keeps the changes for one virtual folder.
 *
 * COPYRIGHT:
 *    Copyright 2026 by Paul Hutchinson
 *
 *    This program is free software; you can redistribute it and/or modify
 *    it under the terms of the GNU General Public License as published by
 *    the Free Software Foundation; either version 2 of the License, or (at
 *    your option) any later version.
 *
 ******************************************************************************/

/*** HEADER FILES TO INCLUDE  ***/
#include "VFS/VirtualFolder.h"
#include "VFS/VFS.h"
#include <chrono>
#include <string.h>

/*** DEFINES                  ***/
/* All virtual paths start with this and the ID.  A ':' can't be used in a
   server name, so on Windows this can't be a real path. */
#define VIRTUAL_PREFIX              "weld-patch:"

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/
static int64_t TimeNowNS(void);
static bool SameNoCase(const std::string &A,const std::string &B);

/*** VARIABLE DEFINITIONS     ***/
static std::map<int,VirtualFolder *> m_Folders;     // All the virtual folders
static int m_LastID;
static uint64_t m_LastInode;

/*******************************************************************************
 * NAME:
 *    TimeNowNS
 *
 * SYNOPSIS:
 *    static int64_t TimeNowNS(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets the current time.
 *
 * RETURNS:
 *    Nano seconds since the epoch.
 *
 * SEE ALSO:
 *    SameNoCase()
 ******************************************************************************/
static int64_t TimeNowNS(void)
{
    return std::chrono::duration_cast<std::chrono::nanoseconds>(
            std::chrono::system_clock::now().time_since_epoch()).count();
}

/*******************************************************************************
 * NAME:
 *    SameNoCase
 *
 * SYNOPSIS:
 *    static bool SameNoCase(const std::string &A,const std::string &B);
 *
 * PARAMETERS:
 *    A [I] -- The first string
 *    B [I] -- The second string
 *
 * FUNCTION:
 *    Compares 2 strings, ignoring the case of ASCII letters.
 *
 * RETURNS:
 *    true -- They are the same
 *    false -- They are different
 *
 * SEE ALSO:
 *    VirtualFolder::FixCase()
 ******************************************************************************/
static bool SameNoCase(const std::string &A,const std::string &B)
{
    char CharA;
    char CharB;
    size_t r;

    if(A.size()!=B.size())
        return false;
    for(r=0;r<A.size();r++)
    {
        CharA=A[r];
        CharB=B[r];
        if(CharA>='A' && CharA<='Z')
            CharA=CharA-'A'+'a';
        if(CharB>='A' && CharB<='Z')
            CharB=CharB-'A'+'a';
        if(CharA!=CharB)
            return false;
    }
    return true;
}

/*******************************************************************************
 * NAME:
 *    VFS_JoinRel
 *
 * SYNOPSIS:
 *    std::string VFS_JoinRel(const std::string &Dir,const std::string &Name);
 *    std::string VFS_RelDir(const std::string &Rel);
 *
 * PARAMETERS:
 *    Dir [I] -- The folder ("" for the top folder)
 *    Name [I] -- What to add to it
 *    Rel [I] -- The name to get the folder of
 *
 * FUNCTION:
 *    VFS_JoinRel() adds a name to a folder.  VFS_RelDir() gets the folder
 *    something is in.  These are for names inside a virtual folder (not full
 *    paths).
 *
 * RETURNS:
 *    The new name.
 *
 * SEE ALSO:
 *    VFS_FindFolder()
 ******************************************************************************/
std::string VFS_JoinRel(const std::string &Dir,const std::string &Name)
{
    if(Dir.empty())
        return Name;
    if(Name.empty())
        return Dir;
    return Dir+"/"+Name;
}

std::string VFS_RelDir(const std::string &Rel)
{
    size_t Pos;

    Pos=Rel.rfind('/');
    if(Pos==std::string::npos)
        return "";
    return Rel.substr(0,Pos);
}

/*******************************************************************************
 * NAME:
 *    VFS_FindFolder
 *
 * SYNOPSIS:
 *    VirtualFolder *VFS_FindFolder(const std::string &Path,std::string &Rel);
 *
 * PARAMETERS:
 *    Path [I] -- The path to look at
 *    Rel [O] -- The path from the top of the virtual folder
 *
 * FUNCTION:
 *    Finds the virtual folder a path is in.
 *
 * RETURNS:
 *    The virtual folder or NULL if this isn't a virtual path.
 *
 * SEE ALSO:
 *    VFS_IsVirtual()
 ******************************************************************************/
VirtualFolder *VFS_FindFolder(const std::string &Path,std::string &Rel)
{
    std::map<int,VirtualFolder *>::iterator i;
    size_t Pos;

    /* This is called a lot with real paths, so quickly skip them */
    Pos=Path.find_first_not_of("/\\");
    if(Pos==0 || Pos==std::string::npos || Path.compare(Pos,
            strlen(VIRTUAL_PREFIX),VIRTUAL_PREFIX)!=0)
    {
        return NULL;
    }

    for(i=m_Folders.begin();i!=m_Folders.end();i++)
    {
        const std::string &Root=i->second->Root;

        if(Path.compare(0,Root.size(),Root)!=0)
            continue;
        if(Path.size()==Root.size())
        {
            Rel="";
            return i->second;
        }
        if(Path[Root.size()]=='/')
        {
            Rel=Path.substr(Root.size()+1);
            while(!Rel.empty() && Rel.back()=='/')
                Rel.pop_back();
            return i->second;
        }
    }
    return NULL;
}

/*******************************************************************************
 * NAME:
 *    VFS_DiskWillChange
 *
 * SYNOPSIS:
 *    void VFS_DiskWillChange(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The real file / folder that is about to be changed.  Virtual
 *                paths are ignored.
 *
 * FUNCTION:
 *    Must be called before anything on the disk is changed (written, deleted,
 *    renamed, or added).  Any virtual folder that is showing this file takes
 *    a copy of it, so the change is not seen in the virtual folder.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    VirtualFolder::Freeze()
 ******************************************************************************/
void VFS_DiskWillChange(const std::string &Path)
{
    std::map<int,VirtualFolder *>::iterator i;
    std::string Rel;

    if(m_Folders.empty() || VFS_IsVirtual(Path))
        return;
    for(i=m_Folders.begin();i!=m_Folders.end();i++)
    {
        const std::string &Base=i->second->Base;

        Rel=OS_RelPath(Path,Base);
        if(Rel=="." || OS_RelPath(Base,Path)!=Base)
            i->second->Freeze("");      // The whole folder (or its parent)
        else if(Rel!=Path)
            i->second->Freeze(Rel);
    }
}

/*******************************************************************************
 * NAME:
 *    VirtualFolder::VirtualFolder
 *
 * SYNOPSIS:
 *    VirtualFolder::VirtualFolder(const std::string &NewBase,
 *          const std::string &NewLabel);
 *    VirtualFolder::~VirtualFolder();
 *
 * PARAMETERS:
 *    NewBase [I] -- The real folder to start from
 *    NewLabel [I] -- What to add to the names we show the user
 *
 * FUNCTION:
 *    Makes / frees a virtual folder.  It starts out the same as the real
 *    folder.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    VFS_NewFolder()
 ******************************************************************************/
VirtualFolder::VirtualFolder(const std::string &NewBase,
        const std::string &NewLabel)
{
    std::string Name;

    ID=++m_LastID;
    Base=OS_NormPath(NewBase);
    Label=NewLabel;
    Owner=NULL;
    UserChanges=true;

    /* On Windows this looks like a share, and the "virtual" is needed so
       the name isn't part of the path's root */
    Name=OS_BaseName(Base);
    if(Name.empty())
        Name="root";
    Root=OS_NormPath("//" VIRTUAL_PREFIX+std::to_string(ID)+"/virtual/"+
            Name);
    m_Folders[ID]=this;
}

VirtualFolder::~VirtualFolder()
{
    unsigned int r;

    m_Folders.erase(ID);
    for(r=0;r<TempFiles.size();r++)
        OS_DeleteFile(TempFiles[r]);
}

/*******************************************************************************
 * NAME:
 *    VirtualFolder::InitEntry
 *
 * SYNOPSIS:
 *    void VirtualFolder::InitEntry(struct VEntry &E,e_VEntryType Type);
 *
 * PARAMETERS:
 *    E [O] -- The entry to set up
 *    Type [I] -- What kind of entry it is
 *
 * FUNCTION:
 *    Sets up a new entry with the current time and default permissions.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    VirtualFolder::Write()
 ******************************************************************************/
void VirtualFolder::InitEntry(struct VEntry &E,e_VEntryType Type)
{
    E.Type=Type;
    E.Data="";
    E.Unreadable=false;
    E.OnlyRam=false;
    E.IsLink=false;
    E.LinkText="";
    E.LinkTo="";
    E.Mode=(Type==e_VEntry_Dir)?0755:0644;
    E.MTimeNS=TimeNowNS();
    E.ContentNS=E.MTimeNS;
    E.Inode=++m_LastInode;
}

/*******************************************************************************
 * NAME:
 *    VirtualFolder::Find
 *
 * SYNOPSIS:
 *    struct VLocation VirtualFolder::Find(const std::string &Rel);
 *
 * PARAMETERS:
 *    Rel [I] -- What to find
 *
 * FUNCTION:
 *    Works out if something is in memory or on the disk.
 *
 * RETURNS:
 *    Where it is.  If it's on the disk this does not check that it's really
 *    there.
 *
 * SEE ALSO:
 *    VirtualFolder::Stat()
 ******************************************************************************/
struct VLocation VirtualFolder::Find(const std::string &Rel)
{
    std::map<std::string,struct VEntry>::iterator i;
    struct VLocation Ret;
    std::string Key;
    std::string Part;
    size_t Start;
    size_t End;
    bool First;

    Ret.Exists=true;
    Ret.Entry=NULL;
    Ret.Real=Base;
    First=true;
    Start=0;
    while(First || Start<Rel.size())
    {
        /* The first time around is for the top folder */
        if(!First)
        {
            End=Rel.find('/',Start);
            if(End==std::string::npos)
                End=Rel.size();
            Part=Rel.substr(Start,End-Start);
            Start=End+1;

            if(Ret.Entry!=NULL && Ret.Entry->Type==e_VEntry_File)
            {
                Ret.Exists=false;
                break;
            }
            Key=VFS_JoinRel(Key,Part);
            if(!Ret.Real.empty())
                Ret.Real+=(Ret.Real.back()=='/'?"":"/")+Part;
        }
        First=false;

        i=Entries.find(Key);
        if(i==Entries.end())
        {
            Ret.Entry=NULL;
            if(Ret.Real.empty())
            {
                Ret.Exists=false;
                break;
            }
            continue;
        }

        Ret.Entry=&i->second;
        if(Ret.Entry->Type==e_VEntry_Deleted)
        {
            Ret.Exists=false;
            break;
        }
        if(Ret.Entry->Type==e_VEntry_File || (Ret.Entry->Type==e_VEntry_Dir &&
                Ret.Entry->OnlyRam))
        {
            Ret.Real="";
        }
        else if(Ret.Entry->Type==e_VEntry_Link)
        {
            Ret.Real=Ret.Entry->LinkTo;
        }
    }
    if(!Ret.Exists)
    {
        Ret.Entry=NULL;
        Ret.Real="";
    }
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    VirtualFolder::Stat
 *
 * SYNOPSIS:
 *    bool VirtualFolder::Stat(const std::string &Rel,OSStatInfo &Info,
 *          bool Follow);
 *
 * PARAMETERS:
 *    Rel [I] -- What to get info about
 *    Info [O] -- The info
 *    Follow [I] -- Get info about what a link points to (instead of the link)
 *
 * FUNCTION:
 *    Gets info about a file or folder.
 *
 * RETURNS:
 *    true -- Info was filled in
 *    false -- It doesn't exist
 *
 * SEE ALSO:
 *    OSFile.h/OS_Stat()
 ******************************************************************************/
bool VirtualFolder::Stat(const std::string &Rel,OSStatInfo &Info,bool Follow)
{
    struct VLocation Loc;
    bool Ok;

    Loc=Find(Rel);
    if(!Loc.Exists)
    {
        VFS_SetError("No such file or folder");
        return false;
    }

    if(Loc.Entry==NULL || (Loc.Entry->Type==e_VEntry_Link && Follow))
    {
        VFS_SetError("");
        Ok=Follow?OS_Stat(Loc.Real,Info):OS_LStat(Loc.Real,Info);
        if(!Ok)
            return false;
    }
    else
    {
        Info.IsLink=Loc.Entry->IsLink && !Follow;
        Info.IsDir=Loc.Entry->Type==e_VEntry_Dir;
        Info.IsReg=Loc.Entry->Type==e_VEntry_File && !Info.IsLink;
        Info.Size=Loc.Entry->Data.size();
        Info.Mode=Loc.Entry->Mode;
        Info.MTimeNS=Loc.Entry->MTimeNS;
        Info.MTime=(double)(Info.MTimeNS/1000000000LL)+
                (double)(Info.MTimeNS%1000000000LL)/1e9;
        Info.Inode=Loc.Entry->Inode;
    }

    /* Links are found by their device and inode, so ours can't look like
       they are the same file as the real one */
    Info.Dev=~(uint64_t)ID;
    return true;
}

/*******************************************************************************
 * NAME:
 *    VirtualFolder::ReadLink
 *
 * SYNOPSIS:
 *    std::string VirtualFolder::ReadLink(const std::string &Rel);
 *
 * PARAMETERS:
 *    Rel [I] -- The link to read
 *
 * FUNCTION:
 *    Gets what a link says.
 *
 * RETURNS:
 *    Where the link points or "" if it's not a link.
 *
 * SEE ALSO:
 *    OSFile.h/OS_ReadLink()
 ******************************************************************************/
std::string VirtualFolder::ReadLink(const std::string &Rel)
{
    struct VLocation Loc;

    Loc=Find(Rel);
    if(!Loc.Exists)
        return "";
    if(Loc.Entry!=NULL)
        return Loc.Entry->LinkText;
    return OS_ReadLink(Loc.Real);
}

/*******************************************************************************
 * NAME:
 *    VirtualFolder::List
 *
 * SYNOPSIS:
 *    bool VirtualFolder::List(const std::string &Rel,
 *          std::vector<std::string> &Names,std::string &Error);
 *
 * PARAMETERS:
 *    Rel [I] -- The folder to list
 *    Names [O] -- The names of everything in the folder
 *    Error [O] -- The error message if this fails
 *
 * FUNCTION:
 *    Lists what is in a folder.
 *
 * RETURNS:
 *    true -- The folder was listed
 *    false -- There was an error
 *
 * SEE ALSO:
 *    VFS_ListDir()
 ******************************************************************************/
bool VirtualFolder::List(const std::string &Rel,
        std::vector<std::string> &Names,std::string &Error)
{
    std::map<std::string,struct VEntry>::iterator i;
    std::vector<std::string> OnDisk;
    std::set<std::string> Found;
    struct VLocation Loc;
    std::string Prefix;
    std::string Name;
    OSStatInfo Info;
    unsigned int r;

    Names.clear();
    if(!Stat(Rel,Info,true) || !Info.IsDir)
    {
        Error="Not a folder";
        return false;
    }

    Loc=Find(Rel);
    if(!Loc.Real.empty() && !VFS_ListDir(Loc.Real,OnDisk,Error))
    {
        /* If we have an entry then it's fine if it's not on the disk */
        if(Loc.Entry==NULL || Loc.Entry->Type!=e_VEntry_Dir)
            return false;
    }
    Found.insert(OnDisk.begin(),OnDisk.end());

    Prefix=Rel.empty()?"":Rel+"/";
    for(i=Entries.lower_bound(Prefix);i!=Entries.end() &&
            i->first.compare(0,Prefix.size(),Prefix)==0;i++)
    {
        Name=i->first.substr(Prefix.size());
        if(Name.empty() || Name.find('/')!=std::string::npos)
            continue;
        if(i->second.Type==e_VEntry_Deleted)
            Found.erase(Name);
        else
            Found.insert(Name);
    }

    /* Keep the names from the disk in the order they came in */
    for(r=0;r<OnDisk.size();r++)
        if(Found.erase(OnDisk[r])>0)
            Names.push_back(OnDisk[r]);
    Names.insert(Names.end(),Found.begin(),Found.end());
    return true;
}

/*******************************************************************************
 * NAME:
 *    VirtualFolder::Read
 *
 * SYNOPSIS:
 *    bool VirtualFolder::Read(const std::string &Rel,std::string &Data);
 *
 * PARAMETERS:
 *    Rel [I] -- The file to read
 *    Data [O] -- The contents of the file
 *
 * FUNCTION:
 *    Reads a whole file.
 *
 * RETURNS:
 *    true -- The file was read
 *    false -- There was an error (see VFS_GetLastErrorString())
 *
 * SEE ALSO:
 *    VirtualFolder::Write()
 ******************************************************************************/
bool VirtualFolder::Read(const std::string &Rel,std::string &Data)
{
    struct VLocation Loc;

    Data="";
    Loc=Find(Rel);
    if(!Loc.Exists)
    {
        VFS_SetError("No such file or folder");
        return false;
    }
    if(Loc.Entry==NULL || Loc.Entry->Type==e_VEntry_Link)
    {
        VFS_SetError("");
        return OS_ReadWholeFile(Loc.Real,Data);
    }
    if(Loc.Entry->Type!=e_VEntry_File || Loc.Entry->Unreadable)
    {
        VFS_SetError(Loc.Entry->Unreadable?"The file could not be read":
                "Is a folder");
        return false;
    }
    Data=Loc.Entry->Data;
    return true;
}

/*******************************************************************************
 * NAME:
 *    VirtualFolder::HasName
 *
 * SYNOPSIS:
 *    bool VirtualFolder::HasName(const std::string &Rel);
 *
 * PARAMETERS:
 *    Rel [I] -- The name to look for
 *
 * FUNCTION:
 *    Checks if there is something with exactly this name.  Asking the disk
 *    isn't enough, Windows says "A.c" exists if there is an "a.c".
 *
 * RETURNS:
 *    true -- There is something with this name
 *    false -- There isn't
 *
 * SEE ALSO:
 *    VirtualFolder::FixCase()
 ******************************************************************************/
bool VirtualFolder::HasName(const std::string &Rel)
{
    std::vector<std::string> Names;
    std::string Error;
    unsigned int r;

    if(!List(VFS_RelDir(Rel),Names,Error))
        return false;
    for(r=0;r<Names.size();r++)
        if(Names[r]==OS_BaseName(Rel))
            return true;
    return false;
}

/*******************************************************************************
 * NAME:
 *    VirtualFolder::FixCase
 *
 * SYNOPSIS:
 *    std::string VirtualFolder::FixCase(const std::string &Rel);
 *
 * PARAMETERS:
 *    Rel [I] -- The name to fix
 *
 * FUNCTION:
 *    Changes a name to use the same case as the files on the disk, if the
 *    disk ignores the case of names (like Windows does).  Parts that don't
 *    exist are not changed.
 *
 * RETURNS:
 *    The fixed name.
 *
 * SEE ALSO:
 *    VirtualFolder::HasName()
 ******************************************************************************/
std::string VirtualFolder::FixCase(const std::string &Rel)
{
    std::vector<std::string> Names;
    std::string Error;
    std::string Ret;
    std::string Part;
    OSStatInfo Info;
    size_t Start;
    size_t End;
    unsigned int r;

    for(Start=0;Start<Rel.size();Start=End+1)
    {
        End=Rel.find('/',Start);
        if(End==std::string::npos)
            End=Rel.size();
        Part=Rel.substr(Start,End-Start);
        if(Stat(VFS_JoinRel(Ret,Part),Info,false) &&
                !HasName(VFS_JoinRel(Ret,Part)) && List(Ret,Names,Error))
        {
            for(r=0;r<Names.size();r++)
            {
                if(SameNoCase(Names[r],Part))
                {
                    Part=Names[r];
                    break;
                }
            }
        }
        Ret=VFS_JoinRel(Ret,Part);
    }
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    VirtualFolder::MakeOpenable
 *
 * SYNOPSIS:
 *    std::string VirtualFolder::MakeOpenable(const std::string &Rel);
 *
 * PARAMETERS:
 *    Rel [I] -- The file / folder to open
 *
 * FUNCTION:
 *    Gets a real path that can be given to another program.  For files this
 *    is a read only copy in the system's temp folder that is deleted when the
 *    virtual folder is freed.  For folders it's the real folder.
 *
 * RETURNS:
 *    The path or "" if there isn't one.
 *
 * SEE ALSO:
 *    VFS_OpenablePath()
 ******************************************************************************/
std::string VirtualFolder::MakeOpenable(const std::string &Rel)
{
    OSStatInfo Info;
    std::string Data;
    std::string Path;

    if(!Stat(Rel,Info,true))
        return "";
    if(Info.IsDir)
    {
        Path=Rel.empty()?Base:Base+"/"+Rel;
        if(!OS_Stat(Path,Info) || !Info.IsDir)
            return "";
        return Path;
    }
    if(!Read(Rel,Data))
        return "";
    Path=OS_MakeTempFile("weld-patch","-"+OS_BaseName(Rel),Data);
    if(Path.empty())
        return "";
    TempFiles.push_back(Path);
    OS_SetReadOnly(Path);
    return Path;
}

/*******************************************************************************
 * NAME:
 *    VirtualFolder::ForgetTree
 *
 * SYNOPSIS:
 *    void VirtualFolder::ForgetTree(const std::string &Rel);
 *
 * PARAMETERS:
 *    Rel [I] -- The file / folder to forget
 *
 * FUNCTION:
 *    Forgets everything in memory for a file or folder (and everything in
 *    it).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    VirtualFolder::Remove()
 ******************************************************************************/
void VirtualFolder::ForgetTree(const std::string &Rel)
{
    std::map<std::string,struct VEntry>::iterator i;
    std::string Prefix;

    if(Rel.empty())
    {
        Entries.clear();
        return;
    }
    Entries.erase(Rel);
    Prefix=Rel+"/";
    i=Entries.lower_bound(Prefix);
    while(i!=Entries.end() && i->first.compare(0,Prefix.size(),Prefix)==0)
        i=Entries.erase(i);
}

/*******************************************************************************
 * NAME:
 *    VirtualFolder::MarkChanged
 *
 * SYNOPSIS:
 *    void VirtualFolder::MarkChanged(const std::string &Rel);
 *
 * PARAMETERS:
 *    Rel [I] -- What was changed
 *
 * FUNCTION:
 *    Remembers that the user changed something (so we can warn them before
 *    it's lost).  Changes made by the patch are not remembered.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    VirtualFolder::GetUnsaved()
 ******************************************************************************/
void VirtualFolder::MarkChanged(const std::string &Rel)
{
    if(UserChanges)
        Changed.insert(Rel);
}

/*******************************************************************************
 * NAME:
 *    VirtualFolder::MakeDirs
 *
 * SYNOPSIS:
 *    bool VirtualFolder::MakeDirs(const std::string &Rel);
 *
 * PARAMETERS:
 *    Rel [I] -- The folder to make
 *
 * FUNCTION:
 *    Makes a folder, and any folders it's in, if they don't exist.  Folders
 *    that are on the disk are remembered so they stay even if the real one is
 *    deleted by another program.
 *
 * RETURNS:
 *    true -- The folder exists now
 *    false -- There is a file in the way
 *
 * SEE ALSO:
 *    VirtualFolder::Write()
 ******************************************************************************/
bool VirtualFolder::MakeDirs(const std::string &Rel)
{
    struct VEntry NewEntry;
    struct VLocation Loc;
    OSStatInfo Info;
    std::string Key;
    size_t Pos;

    Pos=0;
    while(Pos!=std::string::npos && !Rel.empty())
    {
        Pos=Rel.find('/',Pos);
        Key=Rel.substr(0,Pos);
        if(Pos!=std::string::npos)
            Pos++;

        InitEntry(NewEntry,e_VEntry_Dir);
        if(Stat(Key,Info,true))
        {
            if(!Info.IsDir)
            {
                VFS_SetError("There is a file with the same name as the "
                        "folder");
                return false;
            }
            Loc=Find(Key);
            if(Loc.Entry!=NULL || (Stat(Key,Info,false) && Info.IsLink))
                continue;
            NewEntry.Mode=Info.Mode;
            NewEntry.MTimeNS=Info.MTimeNS;
        }
        else
        {
            NewEntry.OnlyRam=true;
            MarkChanged(Key);
        }
        Entries[Key]=NewEntry;
    }
    return true;
}

/*******************************************************************************
 * NAME:
 *    VirtualFolder::Write
 *
 * SYNOPSIS:
 *    bool VirtualFolder::Write(const std::string &Rel,const std::string &Data);
 *
 * PARAMETERS:
 *    Rel [I] -- The file to write
 *    Data [I] -- What to put in it
 *
 * FUNCTION:
 *    Replaces the contents of a file (or adds a new one).  It's only changed
 *    in memory.
 *
 * RETURNS:
 *    true -- The file was changed
 *    false -- There was an error (see VFS_GetLastErrorString())
 *
 * SEE ALSO:
 *    VirtualFolder::Read(), VirtualFolder::SetInfo()
 ******************************************************************************/
bool VirtualFolder::Write(const std::string &Rel,const std::string &Data)
{
    struct VEntry NewEntry;
    OSStatInfo Info;

    InitEntry(NewEntry,e_VEntry_File);
    NewEntry.Data=Data;
    if(Stat(Rel,Info,true))
    {
        if(Info.IsDir)
        {
            VFS_SetError("Is a folder");
            return false;
        }
        NewEntry.Mode=Info.Mode;
    }
    if(!MakeDirs(VFS_RelDir(Rel)))
        return false;
    Entries[Rel]=NewEntry;
    MarkChanged(Rel);
    return true;
}

/*******************************************************************************
 * NAME:
 *    VirtualFolder::SetInfo
 *
 * SYNOPSIS:
 *    void VirtualFolder::SetInfo(const std::string &Rel,uint32_t Mode,
 *          int64_t MTimeNS);
 *
 * PARAMETERS:
 *    Rel [I] -- The file to change
 *    Mode [I] -- The new permissions
 *    MTimeNS [I] -- The new modified time (nano seconds since the epoch)
 *
 * FUNCTION:
 *    Changes the permissions and time of a file.  This doesn't count as
 *    changing the contents.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    VFS_ContentTime()
 ******************************************************************************/
void VirtualFolder::SetInfo(const std::string &Rel,uint32_t Mode,
        int64_t MTimeNS)
{
    struct VLocation Loc;

    FreezeTree(Rel);
    Loc=Find(Rel);
    if(Loc.Entry==NULL)
        return;
    Loc.Entry->Mode=Mode;
    Loc.Entry->MTimeNS=MTimeNS;
}

/*******************************************************************************
 * NAME:
 *    VirtualFolder::Remove
 *
 * SYNOPSIS:
 *    void VirtualFolder::Remove(const std::string &Rel);
 *
 * PARAMETERS:
 *    Rel [I] -- The file / folder to remove
 *
 * FUNCTION:
 *    Removes a file, or a folder and everything in it.  The disk is not
 *    changed.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    VirtualFolder::Rename()
 ******************************************************************************/
void VirtualFolder::Remove(const std::string &Rel)
{
    struct VEntry NewEntry;
    OSStatInfo Info;

    if(!Stat(Rel,Info,false))
        return;
    ForgetTree(Rel);
    InitEntry(NewEntry,e_VEntry_Deleted);
    Entries[Rel]=NewEntry;
    MarkChanged(Rel);
}

/*******************************************************************************
 * NAME:
 *    VirtualFolder::Rename
 *
 * SYNOPSIS:
 *    bool VirtualFolder::Rename(const std::string &Src,const std::string &Dst);
 *
 * PARAMETERS:
 *    Src [I] -- What to rename
 *    Dst [I] -- The new name.  Anything that is already there is replaced.
 *
 * FUNCTION:
 *    Renames a file or folder.
 *
 * RETURNS:
 *    true -- It was renamed
 *    false -- There was an error (see VFS_GetLastErrorString())
 *
 * SEE ALSO:
 *    VirtualFolder::Remove()
 ******************************************************************************/
bool VirtualFolder::Rename(const std::string &Src,const std::string &Dst)
{
    std::map<std::string,struct VEntry>::iterator i;
    std::map<std::string,struct VEntry> Moved;
    std::string Prefix;
    struct VEntry NewEntry;
    OSStatInfo Info;

    /* Nothing is left on the disk to follow, so we need all of it */
    if(!Stat(Src,Info,false))
        return false;
    if(!FreezeTree(Src))
    {
        VFS_SetError("Some of the files could not be read");
        return false;
    }
    if(!MakeDirs(VFS_RelDir(Dst)))
        return false;

    Prefix=Src+"/";
    for(i=Entries.lower_bound(Src);i!=Entries.end() &&
            i->first.compare(0,Src.size(),Src)==0;i++)
    {
        if(i->first==Src || i->first.compare(0,Prefix.size(),Prefix)==0)
            Moved[Dst+i->first.substr(Src.size())]=i->second;
    }
    Remove(Src);
    ForgetTree(Dst);
    Entries.insert(Moved.begin(),Moved.end());
    if(!Moved.count(Dst))
    {
        InitEntry(NewEntry,e_VEntry_Dir);
        NewEntry.OnlyRam=true;
        Entries[Dst]=NewEntry;
    }
    MarkChanged(Dst);
    return true;
}

/*******************************************************************************
 * NAME:
 *    VirtualFolder::UseDisk
 *
 * SYNOPSIS:
 *    bool VirtualFolder::UseDisk(const std::string &Rel,
 *          const std::string &Real);
 *
 * PARAMETERS:
 *    Rel [I] -- The file / folder to change back
 *    Real [I] -- The real file it should be the same as
 *
 * FUNCTION:
 *    Undoes any changes to a file or folder so it's the same as the real one.
 *
 * RETURNS:
 *    true -- It's the same as the real one now
 *    false -- That isn't possible because 'Real' isn't what is under this
 *             file (nothing was changed)
 *
 * SEE ALSO:
 *    VFS_CopyFile()
 ******************************************************************************/
bool VirtualFolder::UseDisk(const std::string &Rel,const std::string &Real)
{
    struct VLocation Loc;

    if(Rel.empty())
        return false;
    Loc=Find(VFS_RelDir(Rel));
    if(!Loc.Exists || Loc.Real.empty() ||
            OS_NormPath(Loc.Real+"/"+OS_BaseName(Rel))!=OS_NormPath(Real))
    {
        return false;
    }
    ForgetTree(Rel);
    MarkChanged(Rel);
    return true;
}

/*******************************************************************************
 * NAME:
 *    VirtualFolder::FreezeTree
 *
 * SYNOPSIS:
 *    bool VirtualFolder::FreezeTree(const std::string &Rel);
 *
 * PARAMETERS:
 *    Rel [I] -- The file / folder to copy
 *
 * FUNCTION:
 *    Copies a file, or a folder and everything in it, from the disk into
 *    memory.  Things that are already in memory are left alone.
 *
 * RETURNS:
 *    true -- Everything was copied
 *    false -- Something could not be read.  It's still there but can't be
 *             opened.
 *
 * SEE ALSO:
 *    VirtualFolder::Freeze()
 ******************************************************************************/
bool VirtualFolder::FreezeTree(const std::string &Rel)
{
    std::vector<std::string> Names;
    struct VEntry NewEntry;
    struct VLocation Loc;
    std::string Error;
    OSStatInfo Info;
    OSStatInfo Target;
    bool RetValue;
    unsigned int r;

    Loc=Find(Rel);
    if(!Loc.Exists)
        return true;
    if(Loc.Entry!=NULL && (Loc.Entry->Type!=e_VEntry_Dir ||
            Loc.Entry->OnlyRam))
    {
        return Loc.Entry->Type!=e_VEntry_File || !Loc.Entry->Unreadable;
    }

    RetValue=true;
    if(Loc.Entry!=NULL)
    {
        NewEntry=*Loc.Entry;
    }
    else
    {
        if(!OS_LStat(Loc.Real,Info))
            return true;
        InitEntry(NewEntry,Info.IsDir?e_VEntry_Dir:e_VEntry_File);
        if(Info.IsLink)
        {
            NewEntry.IsLink=true;
            NewEntry.LinkText=OS_ReadLink(Loc.Real);
            if(!OS_Stat(Loc.Real,Target) || !Target.IsReg)
            {
                NewEntry.Type=e_VEntry_Link;
                NewEntry.LinkTo=NewEntry.LinkText;
                if(!OS_IsAbsPath(NewEntry.LinkTo))
                {
                    NewEntry.LinkTo=OS_DirName(Loc.Real)+"/"+
                            NewEntry.LinkTo;
                }
                NewEntry.LinkTo=OS_NormPath(NewEntry.LinkTo);
            }
        }
        NewEntry.Mode=Info.Mode;
        NewEntry.MTimeNS=Info.MTimeNS;
        if(NewEntry.IsLink && NewEntry.Type==e_VEntry_File)
        {
            NewEntry.Mode=Target.Mode;
            NewEntry.MTimeNS=Target.MTimeNS;
        }
        NewEntry.ContentNS=NewEntry.MTimeNS;
        NewEntry.Inode=(NewEntry.IsLink && NewEntry.Type==e_VEntry_File)?
                Target.Inode:Info.Inode;
        if(NewEntry.Type==e_VEntry_File &&
                (!(Info.IsReg || Info.IsLink) ||
                !OS_ReadWholeFile(Loc.Real,NewEntry.Data)))
        {
            NewEntry.Unreadable=true;
            RetValue=false;
        }
    }

    if(NewEntry.Type==e_VEntry_Dir)
    {
        if(!List(Rel,Names,Error))
            RetValue=false;
        for(r=0;r<Names.size();r++)
            if(!FreezeTree(VFS_JoinRel(Rel,Names[r])))
                RetValue=false;
        NewEntry.OnlyRam=true;
    }
    Entries[Rel]=NewEntry;
    return RetValue;
}

/*******************************************************************************
 * NAME:
 *    VirtualFolder::Freeze
 *
 * SYNOPSIS:
 *    void VirtualFolder::Freeze(const std::string &Rel);
 *
 * PARAMETERS:
 *    Rel [I] -- What is about to change on the disk
 *
 * FUNCTION:
 *    Makes sure that changing something on the disk will not be seen in the
 *    virtual folder.  If it doesn't exist (it's about to be added) then it's
 *    hidden.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    VFS_DiskWillChange()
 ******************************************************************************/
void VirtualFolder::Freeze(const std::string &Rel)
{
    struct VEntry NewEntry;
    struct VLocation Loc;
    OSStatInfo Info;
    std::string Key;
    size_t Pos;

    /* If it's in a new folder then hide the folder */
    Pos=0;
    while(Pos!=std::string::npos && !Rel.empty())
    {
        Pos=Rel.find('/',Pos);
        Key=Rel.substr(0,Pos);
        if(Pos!=std::string::npos)
            Pos++;

        Loc=Find(Key);
        if(!Loc.Exists)
            return;
        if(Loc.Entry==NULL && !OS_LStat(Loc.Real,Info))
        {
            InitEntry(NewEntry,e_VEntry_Deleted);
            Entries[Key]=NewEntry;
            return;
        }
    }
    FreezeTree(Rel);
}

/*******************************************************************************
 * NAME:
 *    VirtualFolder::IsUnsaved
 *
 * SYNOPSIS:
 *    bool VirtualFolder::IsUnsaved(const std::string &Rel);
 *
 * PARAMETERS:
 *    Rel [I] -- The file / folder to check
 *
 * FUNCTION:
 *    Checks if a file or folder is different from the real one.
 *
 * RETURNS:
 *    true -- It's different
 *    false -- The real one is the same
 *
 * SEE ALSO:
 *    VirtualFolder::GetUnsaved()
 ******************************************************************************/
bool VirtualFolder::IsUnsaved(const std::string &Rel)
{
    std::map<std::string,struct VEntry>::iterator i;
    OSStatInfo Ours;
    OSStatInfo Real;
    std::string OurData;
    std::string RealData;
    std::string RealPath;
    std::string Prefix;
    bool HaveOurs;
    bool HaveReal;

    RealPath=Rel.empty()?Base:Base+"/"+Rel;
    HaveOurs=Stat(Rel,Ours,true);
    HaveReal=OS_Stat(RealPath,Real);
    if(HaveOurs!=HaveReal)
        return true;
    if(!HaveOurs)
        return false;
    if(Ours.IsDir!=Real.IsDir)
        return true;
    if(!Ours.IsDir)
    {
        if(VFS_SameDiskFile(Root+"/"+Rel,RealPath))
            return false;
        return !Read(Rel,OurData) || !OS_ReadWholeFile(RealPath,RealData) ||
                OurData!=RealData;
    }

    /* Anything in the folder that isn't in memory is the same */
    Prefix=Rel.empty()?"":Rel+"/";
    for(i=Entries.lower_bound(Prefix);i!=Entries.end() &&
            i->first.compare(0,Prefix.size(),Prefix)==0;i++)
    {
        if(i->first!=Rel && i->second.Type!=e_VEntry_Dir &&
                IsUnsaved(i->first))
        {
            return true;
        }
    }
    return false;
}

/*******************************************************************************
 * NAME:
 *    VirtualFolder::GetUnsaved
 *
 * SYNOPSIS:
 *    std::vector<std::string> VirtualFolder::GetUnsaved(
 *          const std::string &Rel);
 *
 * PARAMETERS:
 *    Rel [I] -- Where to look ("" for everything)
 *
 * FUNCTION:
 *    Gets what the user changed that has not been copied to the real folder.
 *    The changes made by the patch are not included.
 *
 * RETURNS:
 *    The names.
 *
 * SEE ALSO:
 *    VFS_GetUnsaved()
 ******************************************************************************/
std::vector<std::string> VirtualFolder::GetUnsaved(const std::string &Rel)
{
    std::set<std::string>::iterator i;
    std::vector<std::string> Ret;

    for(i=Changed.begin();i!=Changed.end();i++)
    {
        if(!Rel.empty() && *i!=Rel &&
                i->compare(0,Rel.size()+1,Rel+"/")!=0)
        {
            continue;
        }
        if(IsUnsaved(*i))
            Ret.push_back(*i);
    }
    return Ret;
}
