/*******************************************************************************
 * FILENAME:
 *    VirtualFolder.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the class that keeps the changes for one virtual folder.
 *    It's only for the files in the VFS directory, everything else uses
 *    VFS.h.
 *
 *    The names in this class ("Rel") are from the top of the virtual folder,
 *    use '/' and don't start with one.  "" is the top folder.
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
#ifndef __VIRTUALFOLDER_H_
#define __VIRTUALFOLDER_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "OS/OSFile.h"
#include <map>
#include <set>
#include <stdint.h>
#include <string>
#include <vector>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
typedef enum
{
    e_VEntry_File=0,            // The contents are in 'Data'
    e_VEntry_Dir,
    e_VEntry_Link,              // A link to a real folder (or nothing)
    e_VEntry_Deleted,           // Hides what is on the disk
    e_VEntryMAX
} e_VEntryType;

struct VEntry
{
    e_VEntryType Type;
    std::string Data;
    bool Unreadable;            // We couldn't read the real file
    bool OnlyRam;               // Folder: Don't look on the disk for more
    bool IsLink;                // Was a link
    std::string LinkText;       // What the link says
    std::string LinkTo;         // Full path of where the link goes
    uint32_t Mode;
    int64_t MTimeNS;            // The time to show
    int64_t ContentNS;          // When 'Data' last changed
    uint64_t Inode;             // Different for each version of 'Data'
};

/* Where something in the virtual folder is */
struct VLocation
{
    bool Exists;                // false = no (true + no Entry = ask the disk)
    struct VEntry *Entry;       // NULL if it's not in memory
    std::string Real;           // Path on the disk ("" if it's not there)
};

/***  CLASS DEFINITIONS                ***/
class VirtualFolder
{
    public:
        int ID;
        std::string Base;           // The real folder
        std::string Root;           // Our virtual path
        std::string Label;          // What to call us (the patch's name)
        const void *Owner;          // Who asks before losing changes
        bool UserChanges;           // Changes are being made by the user

        VirtualFolder(const std::string &NewBase,
                const std::string &NewLabel);
        ~VirtualFolder();

        struct VLocation Find(const std::string &Rel);
        bool Stat(const std::string &Rel,OSStatInfo &Info,bool Follow);
        std::string ReadLink(const std::string &Rel);
        bool List(const std::string &Rel,std::vector<std::string> &Names,
                std::string &Error);
        bool Read(const std::string &Rel,std::string &Data);
        bool HasName(const std::string &Rel);
        std::string FixCase(const std::string &Rel);
        std::string MakeOpenable(const std::string &Rel);

        bool Write(const std::string &Rel,const std::string &Data);
        bool MakeDirs(const std::string &Rel);
        void Remove(const std::string &Rel);
        bool Rename(const std::string &Src,const std::string &Dst);
        bool UseDisk(const std::string &Rel,const std::string &Real);
        void SetInfo(const std::string &Rel,uint32_t Mode,int64_t MTimeNS);
        void Freeze(const std::string &Rel);
        std::vector<std::string> GetUnsaved(const std::string &Rel);

    private:
        std::map<std::string,struct VEntry> Entries;
        std::set<std::string> Changed;      // What the user changed
        std::vector<std::string> TempFiles;

        void InitEntry(struct VEntry &E,e_VEntryType Type);
        bool FreezeTree(const std::string &Rel);
        void ForgetTree(const std::string &Rel);
        void MarkChanged(const std::string &Rel);
        bool IsUnsaved(const std::string &Rel);
};

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
VirtualFolder *VFS_FindFolder(const std::string &Path,std::string &Rel);
void VFS_SetError(const std::string &Error);
std::string VFS_JoinRel(const std::string &Dir,const std::string &Name);
std::string VFS_RelDir(const std::string &Rel);

#endif   /* end of "#ifndef __VIRTUALFOLDER_H_" */
