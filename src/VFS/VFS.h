/*******************************************************************************
 * FILENAME:
 *    VFS.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the API for virtual folders.  A virtual folder looks like
 *    a copy of a real folder (the base folder) with some changes made to it.
 *    The changes are only kept in memory, nothing is written to the disk.
 *
 *    A virtual folder is given a path that can't be a real one.  The
 *    functions here take any path (real or virtual), so code that uses them
 *    doesn't need to know what kind of folder it is working on.  Virtual
 *    paths can be taken apart and joined like any other path (OS_DirName(),
 *    OS_NormPath(), etc), but don't give them to the other OS_xxx() functions
 *    or show them to the user (use VFS_DisplayPath()).
 *
 *    Files that have not been changed are read from the base folder when
 *    they are needed.  Before anything here changes a real file, any virtual
 *    folder that is using that file takes a copy of it.  This way changing
 *    the real folder in Weld doesn't change the virtual one.
 *
 *    A virtual folder is freed when the last t_VFSHold for it is.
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
#ifndef __VFS_H_
#define __VFS_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "Diff/PatchFile.h"
#include "OS/OSFile.h"
#include <memory>
#include <stdint.h>
#include <string>
#include <vector>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
class VirtualFolder;

/* Keeps a virtual folder from being freed (NULL for a real path) */
typedef std::shared_ptr<VirtualFolder> t_VFSHold;

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
/* Virtual folders */
t_VFSHold VFS_NewFolder(const std::string &Base,const std::string &Label);
void VFS_ApplyPatch(const t_VFSHold &Folder,
        const std::vector<struct PatchEntry> &Entries,
        std::vector<std::string> &Problems);
std::string VFS_GetRoot(const t_VFSHold &Folder);
t_VFSHold VFS_Hold(const std::string &Path);
void VFS_SetOwner(const t_VFSHold &Folder,const void *Owner);
const void *VFS_GetOwner(const t_VFSHold &Folder);

/* Paths */
bool VFS_IsVirtual(const std::string &Path);
std::string VFS_DisplayPath(const std::string &Path);
bool VFS_FromDisplayPath(const std::string &Text,const std::string &Current,
        std::string &Path);
std::string VFS_DisplayName(const std::string &Path);
std::string VFS_BasePath(const std::string &Path);
std::string VFS_OpenablePath(const std::string &Path);

/* Reading */
bool VFS_Stat(const std::string &Path,OSStatInfo &Info);
bool VFS_LStat(const std::string &Path,OSStatInfo &Info);
std::string VFS_ReadLink(const std::string &Path);
bool VFS_ListDir(const std::string &Path,std::vector<std::string> &Names,
        std::string &Error);
bool VFS_ReadWholeFile(const std::string &Path,std::string &Data);
bool VFS_SameDiskFile(const std::string &A,const std::string &B);
bool VFS_NameExists(const std::string &Path);
int64_t VFS_ContentTime(const std::string &Path);
std::vector<std::string> VFS_GetUnsaved(const std::string &Path);
std::string VFS_GetLastErrorString(void);

/* Changing */
void VFS_DiskWillChange(const std::string &Path);
bool VFS_WriteWholeFile(const std::string &Path,const std::string &Data);
bool VFS_CopyFile(const std::string &Src,const std::string &Dst,
        std::string &Error);
bool VFS_CopyDir(const std::string &Src,const std::string &Dst,
        std::string &Error);
bool VFS_Rename(const std::string &Src,const std::string &Dst,
        std::string &Error);
bool VFS_RemoveAll(const std::string &Path,std::string &Error);

#endif   /* end of "#ifndef __VFS_H_" */
