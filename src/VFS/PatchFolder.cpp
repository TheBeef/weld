/*******************************************************************************
 * FILENAME:
 *    PatchFolder.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file applies a patch to a virtual folder.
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
/* The file types in a git file mode */
#define GITMODE_TYPE_MASK           0170000
#define GITMODE_TYPE_FILE           0100000

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/
/* How the names in a patch turn into names in the folder.  'Strip' parts are
   removed from the start of each name.  The first one can be anything (it's
   normally "a" and "b"), but the others must be the same as 'Parent'. */
struct PatchStrip
{
    int Strip;
    std::string Parent;

    bool operator<(const PatchStrip &o) const
    {
        if(Strip!=o.Strip)
            return Strip<o.Strip;
        return Parent<o.Parent;
    }
};

/* What a file was like before a commit changed it */
struct PatchOldFile
{
    std::string Data;
    uint32_t Mode;
};

/* Applies the entries of a patch to a virtual folder */
class PatchApplier
{
    public:
        PatchApplier(VirtualFolder *NewFolder,
                std::vector<std::string> &NewProblems);
        void Apply(const std::vector<struct PatchEntry> &Entries);

    private:
        VirtualFolder *Folder;
        std::vector<std::string> &Problems;
        struct PatchStrip Strip;
        int Commit;                 // The commit the next 2 are for
        std::map<std::string,struct PatchOldFile> Before;
        std::map<std::string,bool> Written;         // Files made by a rename

        void FindStrip(const std::vector<struct PatchEntry> &Entries);
        bool GetRel(const std::string &Name,std::string &Rel);
        bool IsFile(const std::string &Rel);
        void AddProblem(const std::string &Rel,const std::string &Text);
        bool PickNames(const struct PatchEntry &Entry,std::string &Old,
                std::string &New);
        void ApplyEntry(const struct PatchEntry &Entry);
        void RemoveFile(const std::string &Rel);
        void Remember(const std::string &Rel);
};

/*** FUNCTION PROTOTYPES      ***/
static std::vector<std::string> SplitName(const std::string &Name);
static std::string JoinParts(const std::vector<std::string> &Parts,
        size_t First,size_t End);
static uint32_t ApplyExecBit(uint32_t Mode,unsigned int GitMode);

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    VFS_ApplyPatch
 *
 * SYNOPSIS:
 *    void VFS_ApplyPatch(const t_VFSHold &Folder,
 *          const std::vector<struct PatchEntry> &Entries,
 *          std::vector<std::string> &Problems);
 *
 * PARAMETERS:
 *    Folder [I] -- The virtual folder to change
 *    Entries [I] -- The changes to make (see ParsePatch())
 *    Problems [I/O] -- Messages for the user about anything that could not be
 *                      applied are added to this
 *
 * FUNCTION:
 *    Applies a patch to a virtual folder.  The number of folders to remove
 *    from the start of the names (the -p option of the patch program) is
 *    worked out by looking at what files exist.  Names that are not inside
 *    the folder are never used.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    PatchFile.h/ParsePatch()
 ******************************************************************************/
void VFS_ApplyPatch(const t_VFSHold &Folder,
        const std::vector<struct PatchEntry> &Entries,
        std::vector<std::string> &Problems)
{
    bool OldUserChanges;

    OldUserChanges=Folder->UserChanges;
    Folder->UserChanges=false;
    PatchApplier(Folder.get(),Problems).Apply(Entries);
    Folder->UserChanges=OldUserChanges;
}

/*******************************************************************************
 * NAME:
 *    SplitName
 *
 * SYNOPSIS:
 *    static std::vector<std::string> SplitName(const std::string &Name);
 *
 * PARAMETERS:
 *    Name [I] -- The name from the patch
 *
 * FUNCTION:
 *    Splits a name into its parts.  Empty parts and "." are removed.
 *
 * RETURNS:
 *    The parts.
 *
 * SEE ALSO:
 *    JoinParts()
 ******************************************************************************/
static std::vector<std::string> SplitName(const std::string &Name)
{
    std::vector<std::string> Ret;
    std::string Fixed;
    std::string Part;
    size_t Start;
    size_t End;

    /* Made on Windows */
    Fixed=Name;
    if(Fixed.find('/')==std::string::npos)
        std::replace(Fixed.begin(),Fixed.end(),'\\','/');

    for(Start=0;Start<Fixed.size();Start=End+1)
    {
        End=Fixed.find('/',Start);
        if(End==std::string::npos)
            End=Fixed.size();
        Part=Fixed.substr(Start,End-Start);
        if(!Part.empty() && Part!=".")
            Ret.push_back(Part);
    }
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    JoinParts
 *
 * SYNOPSIS:
 *    static std::string JoinParts(const std::vector<std::string> &Parts,
 *          size_t First,size_t End);
 *
 * PARAMETERS:
 *    Parts [I] -- The parts of a name
 *    First [I] -- The first part to use
 *    End [I] -- The part to stop before
 *
 * FUNCTION:
 *    Puts some of the parts of a name back together.
 *
 * RETURNS:
 *    The name ("" if there are no parts to use).
 *
 * SEE ALSO:
 *    SplitName()
 ******************************************************************************/
static std::string JoinParts(const std::vector<std::string> &Parts,
        size_t First,size_t End)
{
    std::string Ret;
    size_t r;

    for(r=First;r<End && r<Parts.size();r++)
        Ret=VFS_JoinRel(Ret,Parts[r]);
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    ApplyExecBit
 *
 * SYNOPSIS:
 *    static uint32_t ApplyExecBit(uint32_t Mode,unsigned int GitMode);
 *
 * PARAMETERS:
 *    Mode [I] -- The permissions the file has now
 *    GitMode [I] -- The mode from the patch
 *
 * FUNCTION:
 *    Git only keeps if a file can be run or not.  This sets that in the
 *    permissions (for everyone that can read the file).
 *
 * RETURNS:
 *    The new permissions.
 *
 * SEE ALSO:
 *    PatchApplier::ApplyEntry()
 ******************************************************************************/
static uint32_t ApplyExecBit(uint32_t Mode,unsigned int GitMode)
{
    if(GitMode&0111)
        return Mode|((Mode&0444)>>2);
    return Mode&~0111;
}

/*******************************************************************************
 * NAME:
 *    PatchApplier::PatchApplier
 *
 * SYNOPSIS:
 *    PatchApplier::PatchApplier(VirtualFolder *NewFolder,
 *          std::vector<std::string> &NewProblems) : Problems(NewProblems);
 *
 * PARAMETERS:
 *    NewFolder [I] -- The folder to change
 *    NewProblems [I/O] -- Where to add messages for the user
 *
 * FUNCTION:
 *    Sets up to apply a patch.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    PatchApplier::Apply()
 ******************************************************************************/
PatchApplier::PatchApplier(VirtualFolder *NewFolder,
        std::vector<std::string> &NewProblems) : Problems(NewProblems)
{
    Folder=NewFolder;
    Strip.Strip=0;
    Commit=0;
}

/*******************************************************************************
 * NAME:
 *    PatchApplier::Apply
 *
 * SYNOPSIS:
 *    void PatchApplier::Apply(const std::vector<struct PatchEntry> &Entries);
 *
 * PARAMETERS:
 *    Entries [I] -- The changes to make
 *
 * FUNCTION:
 *    Applies all the entries in order (a patch can have more than one commit
 *    that changes the same file).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    VFS_ApplyPatch()
 ******************************************************************************/
void PatchApplier::Apply(const std::vector<struct PatchEntry> &Entries)
{
    unsigned int r;

    FindStrip(Entries);
    for(r=0;r<Entries.size();r++)
    {
        if(Entries[r].Commit!=Commit)
        {
            Commit=Entries[r].Commit;
            Before.clear();
            Written.clear();
        }
        ApplyEntry(Entries[r]);
    }
}

/*******************************************************************************
 * NAME:
 *    PatchApplier::FindStrip
 *
 * SYNOPSIS:
 *    void PatchApplier::FindStrip(
 *          const std::vector<struct PatchEntry> &Entries);
 *
 * PARAMETERS:
 *    Entries [I] -- The changes in the patch
 *
 * FUNCTION:
 *    Works out how to change the names in the patch to names in the folder.
 *    This picks the way that finds the most files.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    PatchApplier::GetRel()
 ******************************************************************************/
void PatchApplier::FindStrip(const std::vector<struct PatchEntry> &Entries)
{
    std::map<struct PatchStrip,int> Votes;
    std::map<struct PatchStrip,int>::iterator i;
    std::map<struct PatchStrip,bool> Used;
    std::vector<std::string> Parts;
    std::vector<std::string> OtherParts;
    struct PatchStrip Try;
    std::string Rel;
    const std::string *Names[2];
    bool HavePrefix;
    int BestVotes;
    int Normal;
    unsigned int r;
    unsigned int s;
    int n;

    HavePrefix=false;
    for(r=0;r<Entries.size();r++)
    {
        const struct PatchEntry &Entry=Entries[r];

        Names[0]=&Entry.OldName;
        Names[1]=&Entry.NewName;

        /* Most programs put something in front of the names ("a/" and "b/"),
           so see if this patch does */
        Parts=SplitName(Entry.OldName);
        OtherParts=SplitName(Entry.NewName);
        if(Entry.IsGit)
        {
            if(!Entry.NoPrefix)
                HavePrefix=true;
        }
        else if(Parts.empty() || OtherParts.empty())
        {
            if((Parts.size()>1 && Parts[0]=="a") ||
                    (OtherParts.size()>1 && OtherParts[0]=="b"))
            {
                HavePrefix=true;
            }
        }
        else if(Parts.size()>1 && OtherParts.size()>1 &&
                Parts[0]!=OtherParts[0])
        {
            HavePrefix=true;
        }

        if(Entry.Create)
            continue;
        Used.clear();
        for(n=0;n<2;n++)
        {
            Parts=SplitName(*Names[n]);
            for(s=0;s<Parts.size();s++)
            {
                Try.Strip=s;
                Try.Parent=JoinParts(Parts,1,s);
                Rel=JoinParts(Parts,s,Parts.size());
                if(std::find(Parts.begin()+s,Parts.end(),"..")!=Parts.end() ||
                        Used.count(Try) || !IsFile(Rel))
                {
                    continue;
                }
                Used[Try]=true;
                Votes[Try]++;
            }
        }
    }

    /* Use the normal way if nothing is better */
    Normal=HavePrefix?1:0;
    Strip.Strip=Normal;
    Strip.Parent="";
    BestVotes=0;
    i=Votes.find(Strip);
    if(i!=Votes.end())
        BestVotes=i->second;
    for(i=Votes.begin();i!=Votes.end();i++)
    {
        if(i->second>BestVotes)
        {
            BestVotes=i->second;
            Strip=i->first;
        }
    }
}

/*******************************************************************************
 * NAME:
 *    PatchApplier::GetRel
 *
 * SYNOPSIS:
 *    bool PatchApplier::GetRel(const std::string &Name,std::string &Rel);
 *
 * PARAMETERS:
 *    Name [I] -- The name from the patch
 *    Rel [O] -- The name in the folder
 *
 * FUNCTION:
 *    Changes a name in the patch to a name in the folder.
 *
 * RETURNS:
 *    true -- 'Rel' was filled in
 *    false -- The file isn't inside the folder
 *
 * SEE ALSO:
 *    PatchApplier::FindStrip()
 ******************************************************************************/
bool PatchApplier::GetRel(const std::string &Name,std::string &Rel)
{
    std::vector<std::string> Parts;
    unsigned int r;

    Rel="";
    Parts=SplitName(Name);
    if((int)Parts.size()<=Strip.Strip ||
            JoinParts(Parts,1,Strip.Strip)!=Strip.Parent)
    {
        return false;
    }
    /* Never let a patch get out of the folder (copying to the left would
       write the file) */
    for(r=Strip.Strip;r<Parts.size();r++)
    {
        if(Parts[r]==".." || Parts[r].find('\0')!=std::string::npos)
            return false;
        if(std::filesystem::path::preferred_separator=='\\' &&
                Parts[r].find_first_of("\\:")!=std::string::npos)
        {
            return false;
        }
    }
    Rel=Folder->FixCase(JoinParts(Parts,Strip.Strip,Parts.size()));
    return true;
}

/*******************************************************************************
 * NAME:
 *    PatchApplier::IsFile
 *
 * SYNOPSIS:
 *    bool PatchApplier::IsFile(const std::string &Rel);
 *
 * PARAMETERS:
 *    Rel [I] -- The name to check
 *
 * FUNCTION:
 *    Checks if there is a file (not a folder) with a name.
 *
 * RETURNS:
 *    true -- There is a file
 *    false -- There isn't
 *
 * SEE ALSO:
 *    VirtualFolder::Stat()
 ******************************************************************************/
bool PatchApplier::IsFile(const std::string &Rel)
{
    OSStatInfo Info;

    return !Rel.empty() && Folder->Stat(Rel,Info,true) && Info.IsReg;
}

/*******************************************************************************
 * NAME:
 *    PatchApplier::AddProblem
 *
 * SYNOPSIS:
 *    void PatchApplier::AddProblem(const std::string &Rel,
 *          const std::string &Text);
 *
 * PARAMETERS:
 *    Rel [I] -- The file the problem is with
 *    Text [I] -- What is wrong
 *
 * FUNCTION:
 *    Adds a message for the user.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    VFS_ApplyPatch()
 ******************************************************************************/
void PatchApplier::AddProblem(const std::string &Rel,const std::string &Text)
{
    Problems.push_back(OS_ToNativePath(Rel)+": "+Text);
}

/*******************************************************************************
 * NAME:
 *    PatchApplier::Remember
 *
 * SYNOPSIS:
 *    void PatchApplier::Remember(const std::string &Rel);
 *
 * PARAMETERS:
 *    Rel [I] -- The file that is about to change
 *
 * FUNCTION:
 *    Keeps what was in a file before this commit changed it.  In a git patch
 *    the source of a rename or copy is the file from before any of the
 *    changes.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    PatchApplier::ApplyEntry()
 ******************************************************************************/
void PatchApplier::Remember(const std::string &Rel)
{
    struct PatchOldFile OldFile;
    OSStatInfo Info;

    if(Before.count(Rel) || !IsFile(Rel) || !Folder->Stat(Rel,Info,true) ||
            !Folder->Read(Rel,OldFile.Data))
    {
        return;
    }
    OldFile.Mode=Info.Mode;
    Before[Rel]=OldFile;
}

/*******************************************************************************
 * NAME:
 *    PatchApplier::RemoveFile
 *
 * SYNOPSIS:
 *    void PatchApplier::RemoveFile(const std::string &Rel);
 *
 * PARAMETERS:
 *    Rel [I] -- The file to remove
 *
 * FUNCTION:
 *    Removes a file, and any folders that are empty because of it (the same
 *    as git and patch do).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    VirtualFolder::Remove()
 ******************************************************************************/
void PatchApplier::RemoveFile(const std::string &Rel)
{
    std::vector<std::string> Names;
    std::string Error;
    std::string Dir;

    Folder->Remove(Rel);
    for(Dir=VFS_RelDir(Rel);!Dir.empty();Dir=VFS_RelDir(Dir))
    {
        if(!Folder->List(Dir,Names,Error) || !Names.empty())
            break;
        Folder->Remove(Dir);
    }
}

/*******************************************************************************
 * NAME:
 *    PatchApplier::PickNames
 *
 * SYNOPSIS:
 *    bool PatchApplier::PickNames(const struct PatchEntry &Entry,
 *          std::string &Old,
 *          std::string &New);
 *
 * PARAMETERS:
 *    Entry [I] -- The change
 *    Old [O] -- The file to read ("" for a new file)
 *    New [O] -- The file to write
 *
 * FUNCTION:
 *    Works out what files a change is for.
 *
 * RETURNS:
 *    true -- The names were filled in
 *    false -- The change can't be used (the user will be told)
 *
 * SEE ALSO:
 *    PatchApplier::GetRel()
 ******************************************************************************/
bool PatchApplier::PickNames(const struct PatchEntry &Entry,std::string &Old,
        std::string &New)
{
    std::string Name;
    std::string OldRel;
    std::string NewRel;
    bool HaveOld;
    bool HaveNew;

    HaveOld=GetRel(Entry.OldName,OldRel);
    HaveNew=GetRel(Entry.NewName,NewRel);
    Name=Entry.NewName.empty()?Entry.OldName:Entry.NewName;
    if(Name.empty())
    {
        Problems.push_back("Part of the patch doesn't have a file name");
        return false;
    }
    if(!HaveOld && !HaveNew)
    {
        AddProblem(Name,"Not in this folder, skipped");
        return false;
    }

    if(Entry.Rename || Entry.Copy)
    {
        if(!HaveOld || !HaveNew)
        {
            AddProblem(Name,"Moved to or from outside of this folder, "
                    "skipped");
            return false;
        }
        Old=OldRel;
        New=NewRel;
        return true;
    }

    /* Without a git header the names can be different (like "a.c.orig" and
       "a.c").  Use the one that exists. */
    if(!HaveNew || (HaveOld && !IsFile(NewRel) && IsFile(OldRel)))
        New=OldRel;
    else
        New=NewRel;
    Old=New;

    if(!IsFile(New))
    {
        if(!Entry.Create && !(Entry.Hunks.size()==1 &&
                Entry.Hunks[0].OldCount==0 && Entry.Hunks[0].OldStart==0))
        {
            AddProblem(New,"File not found, skipped");
            return false;
        }
        /* Use the new name for a new file */
        if(HaveNew)
            New=NewRel;
        Old="";
    }
    return true;
}

/*******************************************************************************
 * NAME:
 *    PatchApplier::ApplyEntry
 *
 * SYNOPSIS:
 *    void PatchApplier::ApplyEntry(const struct PatchEntry &Entry);
 *
 * PARAMETERS:
 *    Entry [I] -- The change to make
 *
 * FUNCTION:
 *    Makes the changes to one file.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    PatchApplier::Apply()
 ******************************************************************************/
void PatchApplier::ApplyEntry(const struct PatchEntry &Entry)
{
    std::map<std::string,struct PatchOldFile>::iterator i;
    std::vector<std::string> HunkProblems;
    std::string OldData;
    std::string NewData;
    std::string DstData;
    std::string Old;
    std::string New;
    OSStatInfo Info;
    uint32_t Mode;
    bool Existed;
    bool Ok;
    unsigned int r;

    if(!PickNames(Entry,Old,New))
        return;
    if((Entry.OldMode!=0 &&
            (Entry.OldMode&GITMODE_TYPE_MASK)!=GITMODE_TYPE_FILE) ||
            (Entry.NewMode!=0 &&
            (Entry.NewMode&GITMODE_TYPE_MASK)!=GITMODE_TYPE_FILE))
    {
        AddProblem(New,"Changes to links and submodules are not supported, "
                "skipped");
        return;
    }
    if(Entry.Binary && !Entry.Delete)
    {
        AddProblem(New,"Binary changes are not supported, skipped");
        return;
    }

    /* Get what we are changing */
    Mode=0644;
    if(!Old.empty())
    {
        i=Before.find(Old);
        if((Entry.Rename || Entry.Copy) && i!=Before.end())
        {
            OldData=i->second.Data;
            Mode=i->second.Mode;
        }
        else if(!IsFile(Old))
        {
            AddProblem(Old,"File not found, skipped");
            return;
        }
        else if(!Folder->Read(Old,OldData))
        {
            AddProblem(Old,VFS_GetLastErrorString()+", skipped");
            return;
        }
        else if(Folder->Stat(Old,Info,true))
        {
            Mode=Info.Mode;
        }
    }

    /* Adding a file that is already there */
    Existed=IsFile(New);
    if(Entry.Create && Existed && !OldData.empty())
    {
        ApplyHunks("",Entry,NewData,HunkProblems);
        if(NewData==OldData)
        {
            AddProblem(New,"The patch adds this file but it's already there");
            return;
        }
        AddProblem(New,"The patch adds this file but there is already a "
                "different one, the one from the patch is shown");
        OldData="";
        HunkProblems.clear();
    }

    Ok=ApplyHunks(OldData,Entry,NewData,HunkProblems);
    for(r=0;r<HunkProblems.size();r++)
        AddProblem(New,HunkProblems[r]);

    if(Entry.Delete)
    {
        if(!Entry.Binary && (!Ok || !NewData.empty()))
        {
            AddProblem(New,"The patch deletes this file but it isn't the same "
                    "as the one in the patch, so it was left");
            return;
        }
        Remember(New);
        RemoveFile(New);
        return;
    }

    if(!Entry.Rename && !Entry.Copy && Existed && NewData==OldData &&
            Entry.NewMode==0)
    {
        return;     // Nothing changed
    }

    Remember(Old);
    Remember(New);
    if(Existed && !Entry.Create && Folder->Read(New,DstData) &&
            DstData==NewData)
    {
        Ok=true;    // Only the permissions are changing
    }
    else
    {
        Ok=Folder->Write(New,NewData);
    }
    if(!Ok)
    {
        AddProblem(New,VFS_GetLastErrorString()+", skipped");
        return;
    }
    if(Entry.NewMode!=0)
        Mode=ApplyExecBit(Mode,Entry.NewMode);
    if(Folder->Stat(New,Info,true) && Info.Mode!=Mode)
        Folder->SetInfo(New,Mode,Info.MTimeNS);

    if(Entry.Rename || Entry.Copy)
        Written[New]=true;
    if(Entry.Rename && Old!=New && !Written.count(Old))
        RemoveFile(Old);
}
