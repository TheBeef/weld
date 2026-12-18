/*******************************************************************************
 * FILENAME:
 *    VC.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the API for the version control backends.  Each backend
 *    knows how to get the state of the files in a working copy and builds
 *    the command lines for the version control actions (commit, add, etc).
 *
 * COPYRIGHT:
 *    Copyright 2026 by Paul Hutchinson
 *    Derived from Meld, Copyright (C) 2002-2005 Stephen Kennedy,
 *    2010-2015 Kai Willadsen and others.
 *
 *    This program is free software; you can redistribute it and/or modify
 *    it under the terms of the GNU General Public License as published by
 *    the Free Software Foundation; either version 2 of the License, or (at
 *    your option) any later version.
 *
 ******************************************************************************/
#ifndef __VC_H_
#define __VC_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "DirCompare/FileState.h"
#include "OS/OSProcess.h"
#include <map>
#include <set>
#include <string>
#include <vector>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
typedef enum
{
    e_VCConflict_Merged=0,
    e_VCConflict_Base,
    e_VCConflict_Local,     // "This"
    e_VCConflict_Remote,    // "Other"
    e_VCConflictMAX
} e_VCConflictType;

typedef enum
{
    e_VCAction_Compare=0,
    e_VCAction_Update,
    e_VCAction_Push,
    e_VCAction_Commit,
    e_VCAction_Add,
    e_VCAction_Remove,
    e_VCAction_Revert,
    e_VCAction_Resolve,
    e_VCAction_Unstage,
    e_VCActionMAX
} e_VCActionType;

struct VCEntry
{
    std::string Path;       // Full path
    std::string Name;       // Display name
    e_FileStateType State;
    bool IsDir;
    std::string Options;    // Extra info (staged, revision, etc)
};

/* A command to run for an action.  The selected files are added to the
   end of Args (relative to WorkingDir) if AddFiles is set. */
struct VCCommand
{
    std::vector<std::string> Args;
    std::string WorkingDir;
    std::vector<std::string> Files;
};

/***  CLASS DEFINITIONS                ***/
class VCBase
{
    public:
        std::string Root;       // The root of the working copy
        std::string Location;   // The folder the user asked to look at

        VCBase();
        virtual ~VCBase();

        virtual const char *GetName(void)=0;
        virtual const char *GetCmd(void)=0;
        virtual const char *GetVCDir(void)=0;
        virtual bool RootWalk(void);
        virtual bool CheckRepoRoot(const std::string &Dir);
        virtual bool IsInstalled(void);

        bool FindRepo(const std::string &Path,std::string &FoundRoot,
                std::string &FoundLocation);
        bool Init(const std::string &Path);
        void RefreshState(const std::string &Path);
        std::vector<VCEntry> GetEntries(const std::string &Dir);
        VCEntry GetEntry(const std::string &Path);
        virtual std::set<e_VCActionType> GetValidActions(
                const std::map<std::string,e_FileStateType> &PathStates);
        virtual bool SupportsAction(e_VCActionType Action);

        virtual bool GetPathForRepoFile(const std::string &Path,
                std::string &TempFile,std::string &Error);
        virtual bool GetPathForConflict(const std::string &Path,
                e_VCConflictType Conflict,std::string &OutFile,bool &IsTemp,
                std::string &Error);
        virtual std::string GetCommitMessagePrefill(void);
        virtual std::string GetCommitsToPushSummary(void);
        virtual std::vector<std::string> GetFilesToCommit(
                const std::vector<std::string> &Paths);

        virtual std::vector<VCCommand> MakeCommand(e_VCActionType Action,
                const std::vector<std::string> &Files,
                const std::string &Message);

    protected:
        std::map<std::string,e_FileStateType> TreeCache;
        std::map<std::string,std::string> TreeMetaCache;
        std::map<std::string,std::set<std::string> > TreeMissingCache;

        virtual void UpdateTreeStateCache(const std::string &Path)=0;
        OSProcessResult Run(const std::vector<std::string> &Args);
        OSProcessResult RunIn(const std::vector<std::string> &Args,
                const std::string &Dir);
        void AddMissingCacheEntry(const std::string &Path,
                e_FileStateType State);
        bool TempFileFromCommand(const std::vector<std::string> &Args,
                const std::string &Dir,const std::string &FileId,
                const std::string &Suffix,std::string &TempFile,
                std::string &Error);
        std::string RepoRelative(const std::string &Path);
        VCCommand SimpleCommand(const std::vector<std::string> &Args,
                const std::vector<std::string> &Files);
};

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
std::vector<VCBase *> VC_AllBackends(void);
VCBase *VC_FindForLocation(const std::string &Location,
        std::vector<std::string> &AvailableNames);
VCBase *VC_NewByName(const std::string &Name);
const char *VC_StateName(e_FileStateType State);
const char *VC_ConflictName(e_VCConflictType Conflict);
bool VC_IsModified(const VCEntry &Entry);
bool VC_IsNormal(const VCEntry &Entry);
bool VC_IsNonVC(const VCEntry &Entry);
bool VC_IsIgnored(const VCEntry &Entry);
std::vector<std::string> VC_SplitLines(const std::string &Text);
std::string VC_NormPath(const std::string &Path);
std::string VC_Extension(const std::string &Path);

VCBase *VC_NewGit(void);
VCBase *VC_NewMercurial(void);
VCBase *VC_NewBazaar(void);
VCBase *VC_NewSVN(void);
VCBase *VC_NewDarcs(void);
VCBase *VC_NewCVS(void);

#endif   /* end of "#ifndef __VC_H_" */
