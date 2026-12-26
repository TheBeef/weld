/*******************************************************************************
 * FILENAME:
 *    VFS.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the functions that work on both real and virtual paths.
 *    Real paths are passed to the OS, virtual ones go to the VirtualFolder
 *    they are in.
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
#include "VFS/VFS.h"
#include "VFS/VirtualFolder.h"
#include <algorithm>
#include <filesystem>
#include <map>

/*** DEFINES                  ***/
/* Don't copy more than this many folders deep (links can make a loop) */
#define MAX_COPY_DEPTH              100

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/
static bool MirrorDir(const std::string &Src,const std::string &Dst,
        std::string &Error,int Depth);
static bool CopyVirtualFile(const std::string &Src,const std::string &Dst,
        std::string &Error);

/*** VARIABLE DEFINITIONS     ***/
static std::string m_LastError;     // "" = use the OS's error

/* So we can find the t_VFSHold for a path */
static std::map<int,std::weak_ptr<VirtualFolder> > m_Holds;

/*******************************************************************************
 * NAME:
 *    VFS_SetError
 *
 * SYNOPSIS:
 *    void VFS_SetError(const std::string &Error);
 *
 * PARAMETERS:
 *    Error [I] -- The error message.  "" if the OS has the error.
 *
 * FUNCTION:
 *    Sets what VFS_GetLastErrorString() returns.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    VFS_GetLastErrorString()
 ******************************************************************************/
void VFS_SetError(const std::string &Error)
{
    m_LastError=Error;
}

/*******************************************************************************
 * NAME:
 *    VFS_GetLastErrorString
 *
 * SYNOPSIS:
 *    std::string VFS_GetLastErrorString(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets a readable version of the last error from a VFS_xxx() function that
 *    doesn't return the message.
 *
 * RETURNS:
 *    The error message.
 *
 * SEE ALSO:
 *    OSFile.h/OS_GetLastErrorString()
 ******************************************************************************/
std::string VFS_GetLastErrorString(void)
{
    if(!m_LastError.empty())
        return m_LastError;
    return OS_GetLastErrorString();
}

/*******************************************************************************
 * NAME:
 *    VFS_NewFolder
 *
 * SYNOPSIS:
 *    t_VFSHold VFS_NewFolder(const std::string &Base,const std::string &Label);
 *
 * PARAMETERS:
 *    Base [I] -- The real folder to start from
 *    Label [I] -- What to add to the names shown to the user (so they can
 *                 tell them from the real ones)
 *
 * FUNCTION:
 *    Makes a new virtual folder that is the same as a real folder.
 *
 * RETURNS:
 *    The new folder.  It's freed when there are no more copies of this.
 *
 * SEE ALSO:
 *    VFS_ApplyPatch(), VFS_GetRoot()
 ******************************************************************************/
t_VFSHold VFS_NewFolder(const std::string &Base,const std::string &Label)
{
    t_VFSHold Ret;

    Ret=std::make_shared<VirtualFolder>(Base,Label);
    m_Holds[Ret->ID]=Ret;
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    VFS_GetRoot
 *
 * SYNOPSIS:
 *    std::string VFS_GetRoot(const t_VFSHold &Folder);
 *
 * PARAMETERS:
 *    Folder [I] -- The virtual folder
 *
 * FUNCTION:
 *    Gets the path of a virtual folder.  This can be used with the other
 *    functions here.
 *
 * RETURNS:
 *    The virtual path.
 *
 * SEE ALSO:
 *    VFS_NewFolder()
 ******************************************************************************/
std::string VFS_GetRoot(const t_VFSHold &Folder)
{
    return Folder->Root;
}

/*******************************************************************************
 * NAME:
 *    VFS_Hold
 *
 * SYNOPSIS:
 *    t_VFSHold VFS_Hold(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The path that is going to be used
 *
 * FUNCTION:
 *    Stops the virtual folder a path is in from being freed while the path is
 *    being used.
 *
 * RETURNS:
 *    What to keep until you are done with the path (NULL for a real path).
 *
 * SEE ALSO:
 *    VFS_NewFolder()
 ******************************************************************************/
t_VFSHold VFS_Hold(const std::string &Path)
{
    VirtualFolder *Folder;
    std::string Rel;

    Folder=VFS_FindFolder(Path,Rel);
    if(Folder==NULL)
        return t_VFSHold();
    return m_Holds[Folder->ID].lock();
}

/*******************************************************************************
 * NAME:
 *    VFS_SetOwner
 *
 * SYNOPSIS:
 *    void VFS_SetOwner(const t_VFSHold &Folder,const void *Owner);
 *    const void *VFS_GetOwner(const t_VFSHold &Folder);
 *
 * PARAMETERS:
 *    Folder [I] -- The virtual folder
 *    Owner [I] -- Who the owner is (NULL for no one)
 *
 * FUNCTION:
 *    Sets / gets who will ask the user before the changes in a virtual folder
 *    are lost.  This is only stored, it's not used by the VFS.
 *
 * RETURNS:
 *    The owner (NULL for no one).
 *
 * SEE ALSO:
 *    VFS_GetUnsaved()
 ******************************************************************************/
void VFS_SetOwner(const t_VFSHold &Folder,const void *Owner)
{
    Folder->Owner=Owner;
}

const void *VFS_GetOwner(const t_VFSHold &Folder)
{
    return Folder->Owner;
}

/*******************************************************************************
 * NAME:
 *    VFS_IsVirtual
 *
 * SYNOPSIS:
 *    bool VFS_IsVirtual(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The path to check
 *
 * FUNCTION:
 *    Checks if a path is in a virtual folder.
 *
 * RETURNS:
 *    true -- It's virtual
 *    false -- It's a real path
 *
 * SEE ALSO:
 *    VFS_BasePath()
 ******************************************************************************/
bool VFS_IsVirtual(const std::string &Path)
{
    std::string Rel;

    return VFS_FindFolder(Path,Rel)!=NULL;
}

/*******************************************************************************
 * NAME:
 *    VFS_BasePath
 *
 * SYNOPSIS:
 *    std::string VFS_BasePath(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The path
 *
 * FUNCTION:
 *    Gets where a virtual path would be in the real folder.
 *
 * RETURNS:
 *    The real path (there may not be anything there).  Real paths are not
 *    changed.
 *
 * SEE ALSO:
 *    VFS_DisplayPath()
 ******************************************************************************/
std::string VFS_BasePath(const std::string &Path)
{
    VirtualFolder *Folder;
    std::string Rel;

    Folder=VFS_FindFolder(Path,Rel);
    if(Folder==NULL)
        return Path;
    if(Rel.empty())
        return Folder->Base;
    return OS_NormPath(Folder->Base+"/"+Rel);
}

/*******************************************************************************
 * NAME:
 *    VFS_DisplayPath
 *
 * SYNOPSIS:
 *    std::string VFS_DisplayPath(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The path to show
 *
 * FUNCTION:
 *    Gets a path the way the user should see it.  It uses the OS's
 *    separators, and virtual paths have the name of the patch after them.
 *
 * RETURNS:
 *    What to show.
 *
 * SEE ALSO:
 *    VFS_FromDisplayPath(), VFS_DisplayName()
 ******************************************************************************/
std::string VFS_DisplayPath(const std::string &Path)
{
    VirtualFolder *Folder;
    std::string Rel;

    Folder=VFS_FindFolder(Path,Rel);
    if(Folder==NULL)
        return OS_ToNativePath(Path);
    return OS_ToNativePath(VFS_BasePath(Path))+" ("+Folder->Label+")";
}

/*******************************************************************************
 * NAME:
 *    VFS_FromDisplayPath
 *
 * SYNOPSIS:
 *    bool VFS_FromDisplayPath(const std::string &Text,
 *          const std::string &Current,
 *          std::string &Path);
 *
 * PARAMETERS:
 *    Text [I] -- What the user entered
 *    Current [I] -- The path that is there now
 *    Path [O] -- The virtual path
 *
 * FUNCTION:
 *    Converts what VFS_DisplayPath() returned back to a path.  The user may
 *    have edited it to pick another file from the same virtual folder.
 *
 * RETURNS:
 *    true -- 'Path' was filled in
 *    false -- 'Text' isn't in the same virtual folder as 'Current'
 *
 * SEE ALSO:
 *    VFS_DisplayPath()
 ******************************************************************************/
bool VFS_FromDisplayPath(const std::string &Text,const std::string &Current,
        std::string &Path)
{
    VirtualFolder *Folder;
    std::string Suffix;
    std::string Real;
    std::string Rel;

    Folder=VFS_FindFolder(Current,Rel);
    if(Folder==NULL)
        return false;
    Suffix=" ("+Folder->Label+")";
    if(Text.size()<=Suffix.size() ||
            Text.compare(Text.size()-Suffix.size(),Suffix.size(),Suffix)!=0)
    {
        return false;
    }
    Real=OS_FromNativePath(Text.substr(0,Text.size()-Suffix.size()));
    if(!OS_IsAbsPath(Real))
        return false;
    Real=OS_NormPath(Real);
    Rel=OS_RelPath(Real,Folder->Base);
    if(Rel==Real)
        return false;
    Path=(Rel==".")?Folder->Root:Folder->Root+"/"+Folder->FixCase(Rel);
    return true;
}

/*******************************************************************************
 * NAME:
 *    VFS_DisplayName
 *
 * SYNOPSIS:
 *    std::string VFS_DisplayName(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The path
 *
 * FUNCTION:
 *    Gets the last part of a path to show the user.  Virtual paths have the
 *    name of the patch after it.
 *
 * RETURNS:
 *    The name to show.
 *
 * SEE ALSO:
 *    VFS_DisplayPath()
 ******************************************************************************/
std::string VFS_DisplayName(const std::string &Path)
{
    VirtualFolder *Folder;
    std::string Rel;

    Folder=VFS_FindFolder(Path,Rel);
    if(Folder==NULL)
        return OS_BaseName(Path);
    return OS_BaseName(Path)+" ("+Folder->Label+")";
}

/*******************************************************************************
 * NAME:
 *    VFS_OpenablePath
 *
 * SYNOPSIS:
 *    std::string VFS_OpenablePath(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- What to open
 *
 * FUNCTION:
 *    Gets a real path that can be given to another program.  For a virtual
 *    file this is a read only temp copy (it's deleted when the virtual folder
 *    is freed).
 *
 * RETURNS:
 *    The path or "" if it can't be opened (a virtual folder that isn't on the
 *    disk).
 *
 * SEE ALSO:
 *    VFS_BasePath()
 ******************************************************************************/
std::string VFS_OpenablePath(const std::string &Path)
{
    VirtualFolder *Folder;
    std::string Rel;

    Folder=VFS_FindFolder(Path,Rel);
    if(Folder==NULL)
        return Path;
    return Folder->MakeOpenable(Rel);
}

/*******************************************************************************
 * NAME:
 *    VFS_Stat
 *
 * SYNOPSIS:
 *    bool VFS_Stat(const std::string &Path,OSStatInfo &Info);
 *    bool VFS_LStat(const std::string &Path,OSStatInfo &Info);
 *
 * PARAMETERS:
 *    Path [I] -- The path to get info about
 *    Info [O] -- The info about the file
 *
 * FUNCTION:
 *    Gets info about a file.  VFS_Stat() follows symlinks, VFS_LStat() does
 *    not.
 *
 * RETURNS:
 *    true -- Info was filled in
 *    false -- The file could not be found
 *
 * SEE ALSO:
 *    OSFile.h/OS_Stat()
 ******************************************************************************/
bool VFS_Stat(const std::string &Path,OSStatInfo &Info)
{
    VirtualFolder *Folder;
    std::string Rel;

    Folder=VFS_FindFolder(Path,Rel);
    if(Folder!=NULL)
        return Folder->Stat(Rel,Info,true);
    VFS_SetError("");
    return OS_Stat(Path,Info);
}

bool VFS_LStat(const std::string &Path,OSStatInfo &Info)
{
    VirtualFolder *Folder;
    std::string Rel;

    Folder=VFS_FindFolder(Path,Rel);
    if(Folder!=NULL)
        return Folder->Stat(Rel,Info,false);
    VFS_SetError("");
    return OS_LStat(Path,Info);
}

/*******************************************************************************
 * NAME:
 *    VFS_ReadLink
 *
 * SYNOPSIS:
 *    std::string VFS_ReadLink(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The symlink to read
 *
 * FUNCTION:
 *    Gets where a symlink points.
 *
 * RETURNS:
 *    The target of the link or "" if it is not a link.
 *
 * SEE ALSO:
 *    OSFile.h/OS_ReadLink()
 ******************************************************************************/
std::string VFS_ReadLink(const std::string &Path)
{
    VirtualFolder *Folder;
    std::string Rel;

    Folder=VFS_FindFolder(Path,Rel);
    if(Folder!=NULL)
        return Folder->ReadLink(Rel);
    return OS_ReadLink(Path);
}

/*******************************************************************************
 * NAME:
 *    VFS_ListDir
 *
 * SYNOPSIS:
 *    bool VFS_ListDir(const std::string &Path,std::vector<std::string> &Names,
 *          std::string &Error);
 *
 * PARAMETERS:
 *    Path [I] -- The folder to list
 *    Names [O] -- The names of everything in the folder (not sorted)
 *    Error [O] -- The error message if this fails
 *
 * FUNCTION:
 *    Lists what is in a folder.
 *
 * RETURNS:
 *    true -- The folder was listed
 *    false -- The folder could not be read
 *
 * SEE ALSO:
 *    VFS_Stat()
 ******************************************************************************/
bool VFS_ListDir(const std::string &Path,std::vector<std::string> &Names,
        std::string &Error)
{
    VirtualFolder *Folder;
    std::string Rel;
    std::error_code EC;

    Folder=VFS_FindFolder(Path,Rel);
    if(Folder!=NULL)
        return Folder->List(Rel,Names,Error);

    Names.clear();
    std::filesystem::directory_iterator It(OS_Path(Path),EC);
    if(EC)
    {
        Error=EC.message();
        return false;
    }
    while(It!=std::filesystem::directory_iterator())
    {
        Names.push_back(OS_PathStr(It->path().filename()));
        It.increment(EC);
        if(EC)
            break;
    }
    return true;
}

/*******************************************************************************
 * NAME:
 *    VFS_ReadWholeFile
 *
 * SYNOPSIS:
 *    bool VFS_ReadWholeFile(const std::string &Path,std::string &Data);
 *
 * PARAMETERS:
 *    Path [I] -- The file to read
 *    Data [O] -- The contents of the file
 *
 * FUNCTION:
 *    Reads a whole file into memory.
 *
 * RETURNS:
 *    true -- The file was read
 *    false -- There was an error (see VFS_GetLastErrorString())
 *
 * SEE ALSO:
 *    VFS_WriteWholeFile()
 ******************************************************************************/
bool VFS_ReadWholeFile(const std::string &Path,std::string &Data)
{
    VirtualFolder *Folder;
    std::string Rel;

    Folder=VFS_FindFolder(Path,Rel);
    if(Folder!=NULL)
        return Folder->Read(Rel,Data);
    VFS_SetError("");
    return OS_ReadWholeFile(Path,Data);
}

/*******************************************************************************
 * NAME:
 *    VFS_SameDiskFile
 *
 * SYNOPSIS:
 *    bool VFS_SameDiskFile(const std::string &A,const std::string &B);
 *
 * PARAMETERS:
 *    A [I] -- The first path
 *    B [I] -- The second path
 *
 * FUNCTION:
 *    Checks if 2 paths are both read from the same place on the disk.  This
 *    is true for a real file and a virtual file that has not been changed.
 *
 * RETURNS:
 *    true -- They are the same file (so they have the same contents)
 *    false -- They may be different
 *
 * SEE ALSO:
 *    VFS_Stat()
 ******************************************************************************/
bool VFS_SameDiskFile(const std::string &A,const std::string &B)
{
    VirtualFolder *Folder;
    struct VLocation Loc;
    std::string Real[2];
    std::string Rel;
    int r;

    for(r=0;r<2;r++)
    {
        Real[r]=(r==0)?A:B;
        Folder=VFS_FindFolder(Real[r],Rel);
        if(Folder==NULL)
            continue;
        Loc=Folder->Find(Rel);
        if(!Loc.Exists || Loc.Entry!=NULL)
            return false;
        Real[r]=Loc.Real;
    }
    return Real[0]==Real[1] || OS_NormPath(Real[0])==OS_NormPath(Real[1]);
}

/*******************************************************************************
 * NAME:
 *    VFS_NameExists
 *
 * SYNOPSIS:
 *    bool VFS_NameExists(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The path to check
 *
 * FUNCTION:
 *    Checks if a virtual folder has something with this name.  Unlike
 *    VFS_LStat() the case of the name must match, even on Windows.
 *
 * RETURNS:
 *    true -- There is something with this name
 *    false -- There isn't or it's a real path
 *
 * SEE ALSO:
 *    VFS_LStat()
 ******************************************************************************/
bool VFS_NameExists(const std::string &Path)
{
    VirtualFolder *Folder;
    std::string Rel;

    Folder=VFS_FindFolder(Path,Rel);
    return Folder!=NULL && Folder->HasName(Rel);
}

/*******************************************************************************
 * NAME:
 *    VFS_ContentTime
 *
 * SYNOPSIS:
 *    int64_t VFS_ContentTime(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The file
 *
 * FUNCTION:
 *    Gets when the contents of a file changed.  For a virtual file this isn't
 *    always the time VFS_Stat() has, that is updated to match the real file
 *    when it's copied to the disk.
 *
 * RETURNS:
 *    Nano seconds since the epoch (0 if the file doesn't exist).
 *
 * SEE ALSO:
 *    VFS_Stat()
 ******************************************************************************/
int64_t VFS_ContentTime(const std::string &Path)
{
    VirtualFolder *Folder;
    struct VLocation Loc;
    OSStatInfo Info;
    std::string Rel;

    Folder=VFS_FindFolder(Path,Rel);
    if(Folder!=NULL)
    {
        Loc=Folder->Find(Rel);
        if(Loc.Entry!=NULL && Loc.Entry->Type==e_VEntry_File)
            return Loc.Entry->ContentNS;
    }
    if(!VFS_Stat(Path,Info))
        return 0;
    return Info.MTimeNS;
}

/*******************************************************************************
 * NAME:
 *    VFS_GetUnsaved
 *
 * SYNOPSIS:
 *    std::vector<std::string> VFS_GetUnsaved(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The virtual file / folder to check
 *
 * FUNCTION:
 *    Gets the changes the user made to a virtual folder that are not in the
 *    real folder (so will be lost).  What the patch changed isn't included.
 *
 * RETURNS:
 *    The real paths of the files, with the OS's separators.
 *
 * SEE ALSO:
 *    VFS_SetOwner()
 ******************************************************************************/
std::vector<std::string> VFS_GetUnsaved(const std::string &Path)
{
    VirtualFolder *Folder;
    std::vector<std::string> Ret;
    std::string Rel;
    unsigned int r;

    Folder=VFS_FindFolder(Path,Rel);
    if(Folder==NULL)
        return Ret;
    Ret=Folder->GetUnsaved(Rel);
    for(r=0;r<Ret.size();r++)
        Ret[r]=OS_ToNativePath(VFS_BasePath(Folder->Root+"/"+Ret[r]));
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    VFS_WriteWholeFile
 *
 * SYNOPSIS:
 *    bool VFS_WriteWholeFile(const std::string &Path,const std::string &Data);
 *
 * PARAMETERS:
 *    Path [I] -- The file to write
 *    Data [I] -- What to write
 *
 * FUNCTION:
 *    Writes a whole file, replacing anything that was there.
 *
 * RETURNS:
 *    true -- The file was written
 *    false -- There was an error (see VFS_GetLastErrorString())
 *
 * SEE ALSO:
 *    VFS_ReadWholeFile()
 ******************************************************************************/
bool VFS_WriteWholeFile(const std::string &Path,const std::string &Data)
{
    VirtualFolder *Folder;
    std::string Rel;

    Folder=VFS_FindFolder(Path,Rel);
    if(Folder!=NULL)
        return Folder->Write(Rel,Data);
    VFS_DiskWillChange(Path);
    VFS_SetError("");
    return OS_WriteWholeFile(Path,Data);
}

/*******************************************************************************
 * NAME:
 *    VFS_CopyFile
 *
 * SYNOPSIS:
 *    bool VFS_CopyFile(const std::string &Src,const std::string &Dst,
 *          std::string &Error);
 *
 * PARAMETERS:
 *    Src [I] -- The file to copy
 *    Dst [I] -- Where to copy it to.  Any file that is already there is
 *               replaced.
 *    Error [O] -- The error message if this fails
 *
 * FUNCTION:
 *    Copies a file (with its time and permissions).  The folder it's going in
 *    is made if it doesn't exist.
 *
 * RETURNS:
 *    true -- The file was copied
 *    false -- There was an error
 *
 * NOTES:
 *    A real file that is copied from a virtual one gets the current time (so
 *    programs like make see that it changed).  The virtual file's time is
 *    changed to match.
 *
 * SEE ALSO:
 *    VFS_CopyDir()
 ******************************************************************************/
bool VFS_CopyFile(const std::string &Src,const std::string &Dst,
        std::string &Error)
{
    std::error_code EC;

    if(VFS_IsVirtual(Src) || VFS_IsVirtual(Dst))
        return CopyVirtualFile(Src,Dst,Error);

    VFS_DiskWillChange(Dst);
    std::filesystem::create_directories(OS_Path(OS_DirName(Dst)),EC);
    EC.clear();
    std::filesystem::copy_file(OS_Path(Src),OS_Path(Dst),
            std::filesystem::copy_options::overwrite_existing,EC);
    if(EC)
    {
        Error=EC.message();
        return false;
    }
    std::filesystem::last_write_time(OS_Path(Dst),
            std::filesystem::last_write_time(OS_Path(Src),EC),EC);
    std::filesystem::permissions(OS_Path(Dst),
            std::filesystem::status(OS_Path(Src),EC).permissions(),EC);
    if(EC)
    {
        Error=EC.message();
        return false;
    }
    return true;
}

/*******************************************************************************
 * NAME:
 *    CopyVirtualFile
 *
 * SYNOPSIS:
 *    static bool CopyVirtualFile(const std::string &Src,const std::string &Dst,
 *          std::string &Error);
 *
 * PARAMETERS:
 *    Src [I] -- The file to copy
 *    Dst [I] -- Where to copy it to
 *    Error [O] -- The error message if this fails
 *
 * FUNCTION:
 *    Does VFS_CopyFile() when at least one of the files is virtual.
 *
 * RETURNS:
 *    true -- The file was copied
 *    false -- There was an error
 *
 * SEE ALSO:
 *    VFS_CopyFile()
 ******************************************************************************/
static bool CopyVirtualFile(const std::string &Src,const std::string &Dst,
        std::string &Error)
{
    VirtualFolder *SrcFolder;
    VirtualFolder *DstFolder;
    std::string SrcRel;
    std::string DstRel;
    std::string Data;
    std::error_code EC;
    OSStatInfo Info;
    OSStatInfo NewInfo;

    if(VFS_SameDiskFile(Src,Dst))
        return true;
    if(!VFS_Stat(Src,Info) || !VFS_ReadWholeFile(Src,Data))
    {
        Error=VFS_GetLastErrorString();
        return false;
    }

    SrcFolder=VFS_FindFolder(Src,SrcRel);
    DstFolder=VFS_FindFolder(Dst,DstRel);
    if(DstFolder!=NULL)
    {
        if(SrcFolder==NULL && DstFolder->UseDisk(DstRel,Src))
            return true;
        if(!DstFolder->Write(DstRel,Data))
        {
            Error=VFS_GetLastErrorString();
            return false;
        }
        DstFolder->SetInfo(DstRel,Info.Mode,Info.MTimeNS);
        return true;
    }

    VFS_DiskWillChange(Dst);
    std::filesystem::create_directories(OS_Path(OS_DirName(Dst)),EC);
    if(!OS_WriteWholeFile(Dst,Data))
    {
        Error=OS_GetLastErrorString();
        return false;
    }
    std::filesystem::permissions(OS_Path(Dst),
            (std::filesystem::perms)Info.Mode,EC);
    if(SrcFolder->Find(SrcRel).Entry==NULL)
    {
        /* The patch didn't change this one, so do what we do for a normal
           copy */
        std::filesystem::last_write_time(OS_Path(Dst),
                std::filesystem::last_write_time(OS_Path(
                VFS_BasePath(Src)),EC),EC);
    }
    else if(OS_Stat(Dst,NewInfo))
    {
        SrcFolder->SetInfo(SrcRel,Info.Mode,NewInfo.MTimeNS);
    }
    return true;
}

/*******************************************************************************
 * NAME:
 *    VFS_CopyDir
 *
 * SYNOPSIS:
 *    bool VFS_CopyDir(const std::string &Src,const std::string &Dst,
 *          std::string &Error);
 *
 * PARAMETERS:
 *    Src [I] -- The folder to copy
 *    Dst [I] -- Where to copy it to.  Any folder that is already there is
 *               replaced.
 *    Error [O] -- The error message if this fails
 *
 * FUNCTION:
 *    Copies a folder and everything in it.
 *
 * RETURNS:
 *    true -- The folder was copied
 *    false -- There was an error.  Some of the files may have been copied.
 *
 * SEE ALSO:
 *    VFS_CopyFile()
 ******************************************************************************/
bool VFS_CopyDir(const std::string &Src,const std::string &Dst,
        std::string &Error)
{
    VirtualFolder *Folder;
    std::error_code EC;
    std::string Rel;
    OSStatInfo Info;

    if(VFS_IsVirtual(Src) || VFS_IsVirtual(Dst))
    {
        Folder=VFS_FindFolder(Dst,Rel);
        if(Folder!=NULL && !VFS_IsVirtual(Src) && Folder->UseDisk(Rel,Src))
            return true;
        return MirrorDir(Src,Dst,Error,0);
    }

    VFS_DiskWillChange(Dst);
    if(OS_Stat(Dst,Info))
    {
        std::filesystem::remove_all(OS_Path(Dst),EC);
        EC.clear();
    }
    std::filesystem::copy(OS_Path(Src),OS_Path(Dst),
            std::filesystem::copy_options::recursive|
            std::filesystem::copy_options::overwrite_existing,EC);
    if(EC)
    {
        Error=EC.message();
        return false;
    }
    return true;
}

/*******************************************************************************
 * NAME:
 *    MirrorDir
 *
 * SYNOPSIS:
 *    static bool MirrorDir(const std::string &Src,const std::string &Dst,
 *          std::string &Error,int Depth);
 *
 * PARAMETERS:
 *    Src [I] -- The folder to copy
 *    Dst [I] -- The folder to change
 *    Error [O] -- The last error message if this fails
 *    Depth [I] -- How many folders deep we are (start with 0)
 *
 * FUNCTION:
 *    Makes a folder the same as another one.  Only the files that are
 *    different are written or deleted, so copying a folder from a patch
 *    doesn't touch the files the patch didn't change.
 *
 * RETURNS:
 *    true -- The folders are the same now
 *    false -- There was an error (everything that could be copied was)
 *
 * SEE ALSO:
 *    VFS_CopyDir()
 ******************************************************************************/
static bool MirrorDir(const std::string &Src,const std::string &Dst,
        std::string &Error,int Depth)
{
    std::vector<std::string> SrcNames;
    std::vector<std::string> DstNames;
    std::string SrcPath;
    std::string DstPath;
    std::string SrcData;
    std::string DstData;
    std::string DstRel;
    VirtualFolder *DstFolder;
    std::error_code EC;
    OSStatInfo SrcInfo;
    OSStatInfo DstInfo;
    bool HaveDst;
    bool RetValue;
    unsigned int r;

    if(Depth>MAX_COPY_DEPTH)
    {
        Error="Too many levels of folders";
        return false;
    }
    if(!VFS_ListDir(Src,SrcNames,Error))
        return false;

    RetValue=true;
    if(VFS_Stat(Dst,DstInfo) && !DstInfo.IsDir && !VFS_RemoveAll(Dst,Error))
        return false;
    if(!VFS_Stat(Dst,DstInfo))
    {
        DstFolder=VFS_FindFolder(Dst,DstRel);
        if(DstFolder!=NULL)
        {
            if(!DstFolder->MakeDirs(DstRel))
            {
                Error=VFS_GetLastErrorString();
                return false;
            }
        }
        else
        {
            VFS_DiskWillChange(Dst);
            std::filesystem::create_directories(OS_Path(Dst),EC);
            if(EC)
            {
                Error=EC.message();
                return false;
            }
        }
    }

    /* Do the deletes first, if only the case of a name is different then on
       Windows the old one is in the way */
    if(!VFS_ListDir(Dst,DstNames,Error))
        return false;
    for(r=0;r<DstNames.size();r++)
    {
        if(std::find(SrcNames.begin(),SrcNames.end(),DstNames[r])==
                SrcNames.end() &&
                !VFS_RemoveAll(Dst+"/"+DstNames[r],Error))
        {
            RetValue=false;
        }
    }

    for(r=0;r<SrcNames.size();r++)
    {
        SrcPath=Src+"/"+SrcNames[r];
        DstPath=Dst+"/"+SrcNames[r];
        if(!VFS_LStat(SrcPath,SrcInfo))
            continue;
        if(SrcInfo.IsLink && VFS_SameDiskFile(SrcPath,DstPath))
            continue;
        if(!VFS_Stat(SrcPath,SrcInfo))
            continue;       // A link to nothing
        if(SrcInfo.IsDir)
        {
            if(!MirrorDir(SrcPath,DstPath,Error,Depth+1))
                RetValue=false;
            continue;
        }
        if(!SrcInfo.IsReg || VFS_SameDiskFile(SrcPath,DstPath))
            continue;

        HaveDst=VFS_Stat(DstPath,DstInfo);
        if(HaveDst && DstInfo.IsDir)
        {
            if(!VFS_RemoveAll(DstPath,Error))
            {
                RetValue=false;
                continue;
            }
            HaveDst=false;
        }
        if(HaveDst && DstInfo.Size==SrcInfo.Size &&
                DstInfo.Mode==SrcInfo.Mode &&
                VFS_ReadWholeFile(SrcPath,SrcData) &&
                VFS_ReadWholeFile(DstPath,DstData) && SrcData==DstData)
        {
            continue;
        }
        if(!VFS_CopyFile(SrcPath,DstPath,Error))
            RetValue=false;
    }
    return RetValue;
}

/*******************************************************************************
 * NAME:
 *    VFS_Rename
 *
 * SYNOPSIS:
 *    bool VFS_Rename(const std::string &Src,const std::string &Dst,
 *          std::string &Error);
 *
 * PARAMETERS:
 *    Src [I] -- What to rename
 *    Dst [I] -- The new name (it must be in the same real / virtual folder)
 *    Error [O] -- The error message if this fails
 *
 * FUNCTION:
 *    Renames a file or folder.
 *
 * RETURNS:
 *    true -- It was renamed
 *    false -- There was an error
 *
 * SEE ALSO:
 *    VFS_RemoveAll()
 ******************************************************************************/
bool VFS_Rename(const std::string &Src,const std::string &Dst,
        std::string &Error)
{
    VirtualFolder *Folder;
    std::error_code EC;
    std::string SrcRel;
    std::string DstRel;

    Folder=VFS_FindFolder(Src,SrcRel);
    if(Folder!=NULL)
    {
        if(VFS_FindFolder(Dst,DstRel)!=Folder)
        {
            Error="Not in the same folder";
            return false;
        }
        if(!Folder->Rename(SrcRel,DstRel))
        {
            Error=VFS_GetLastErrorString();
            return false;
        }
        return true;
    }

    VFS_DiskWillChange(Src);
    VFS_DiskWillChange(Dst);
    std::filesystem::rename(OS_Path(Src),OS_Path(Dst),EC);
    if(EC)
    {
        Error=EC.message();
        return false;
    }
    return true;
}

/*******************************************************************************
 * NAME:
 *    VFS_RemoveAll
 *
 * SYNOPSIS:
 *    bool VFS_RemoveAll(const std::string &Path,std::string &Error);
 *
 * PARAMETERS:
 *    Path [I] -- What to delete
 *    Error [O] -- The error message if this fails
 *
 * FUNCTION:
 *    Deletes a file, or a folder and everything in it.
 *
 * RETURNS:
 *    true -- It was deleted
 *    false -- There was an error
 *
 * SEE ALSO:
 *    VFS_Rename()
 ******************************************************************************/
bool VFS_RemoveAll(const std::string &Path,std::string &Error)
{
    VirtualFolder *Folder;
    std::error_code EC;
    std::string Rel;

    Folder=VFS_FindFolder(Path,Rel);
    if(Folder!=NULL)
    {
        Folder->Remove(Rel);
        return true;
    }

    VFS_DiskWillChange(Path);
    std::filesystem::remove_all(OS_Path(Path),EC);
    if(EC)
    {
        Error=EC.message();
        return false;
    }
    return true;
}
