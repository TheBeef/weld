/*******************************************************************************
 * FILENAME:
 *    DirCompare.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the API for comparing folders.  It builds a tree of
 *    nodes where each node has the entry for each of the 2 or 3 folders
 *    being compared.  The scan is done one folder at a time so the UI can
 *    stay responsive.
 *
 * COPYRIGHT:
 *    Copyright 2026 by Paul Hutchinson
 *    Derived from Meld, Copyright (C) 2002-2006 Stephen Kennedy,
 *    2009-2026 Kai Willadsen.
 *
 *    This program is free software; you can redistribute it and/or modify
 *    it under the terms of the GNU General Public License as published by
 *    the Free Software Foundation; either version 2 of the License, or (at
 *    your option) any later version.
 *
 ******************************************************************************/
#ifndef __DIRCOMPARE_H_
#define __DIRCOMPARE_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "DirCompare/FileState.h"
#include "Filters/Filters.h"
#include <stdint.h>
#include <string>
#include <vector>

/***  DEFINES                          ***/
#define DIRCMP_MAX_PANES            3

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
typedef enum
{
    e_DirCmpResult_Same=0,
    e_DirCmpResult_SameFiltered,
    e_DirCmpResult_DodgySame,
    e_DirCmpResult_DodgyDifferent,
    e_DirCmpResult_Different,
    e_DirCmpResult_FileError,
    e_DirCmpResultMAX
} e_DirCmpResultType;

typedef enum
{
    e_DirNodeKind_Entry=0,      // A normal file / folder row
    e_DirNodeKind_Empty,        // "(Empty)" place holder row
    e_DirNodeKind_Error,        // An error message row
    e_DirNodeKindMAX
} e_DirNodeKindType;

struct DirCmpOptions
{
    bool ShallowComparison;
    int TimeResolutionNS;       // -1 to ignore timestamps
    bool IgnoreBlankLines;
    bool ApplyTextFilters;
    bool IgnoreSymlinks;
    bool IgnoreCase;
    bool NormalizeEncoding;
    bool ShowSame;
    bool ShowNew[DIRCMP_MAX_PANES]; // Show new entries that are in this pane
    bool ShowModified;
};

struct DirNode
{
    DirNode *Parent;
    std::vector<DirNode *> Children;
    e_DirNodeKindType Kind;
    std::string Paths[DIRCMP_MAX_PANES];    // Full path in each pane
    std::string Names[DIRCMP_MAX_PANES];    // What to show for each pane
    e_FileStateType State[DIRCMP_MAX_PANES];
    bool Exists[DIRCMP_MAX_PANES];
    bool IsDir[DIRCMP_MAX_PANES];
    bool IsLink[DIRCMP_MAX_PANES];
    int64_t Size[DIRCMP_MAX_PANES];
    double MTime[DIRCMP_MAX_PANES];
    uint32_t Perms[DIRCMP_MAX_PANES];
    bool Different;
    bool Expand;                // The UI should expand this row
    void *UIData;               // For the UI to link this node to a row
};

/***  CLASS DEFINITIONS                ***/
class DirScanner
{
    public:
        /* Warnings found during the scan (shown to the user at the end) */
        std::vector<std::string> Warnings;

        DirScanner(DirNode *Root,int NumPanes,const DirCmpOptions &Opts,
                const std::vector<FilterEntry> &NameFilters,
                const std::vector<FilterEntry> &TextFilters);
        bool Step(std::string &StatusMsg);
        bool IsDone(void);
        std::vector<DirNode *> TakeChangedNodes(void);

    private:
        DirNode *Root;
        int NumPanes;
        DirCmpOptions Opts;
        std::vector<FilterEntry> NameFilters;
        std::vector<FilterEntry> TextFilters;
        std::vector<DirNode *> Todo;
        std::vector<DirNode *> Changed;
        std::vector<std::pair<uint64_t,uint64_t> > SymlinksFollowed;
        bool Done;

        void ScanFolder(DirNode *Node);
        bool FilterOnState(const std::string *Roots,
                const std::vector<std::string> &Names);
};

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
DirNode *DirCmp_NewNode(DirNode *Parent,e_DirNodeKindType Kind);
void DirCmp_FreeNode(DirNode *Node);
void DirCmp_RemoveNode(DirNode *Node);
void DirCmp_ClearChildren(DirNode *Node);
bool DirCmp_UpdateNodeState(DirNode *Node,int NumPanes,
        const DirCmpOptions &Opts,const std::vector<FilterEntry> &TextFilters,
        bool IsRoot);
e_DirCmpResultType DirCmp_FilesSame(const std::vector<std::string> &Files,
        const DirCmpOptions &Opts,const std::vector<FilterEntry> &TextFilters);
void DirCmp_ClearCache(void);
std::string DirCmp_JoinPath(const std::string &Dir,const std::string &Name);
std::string DirCmp_BaseName(const std::string &Path);
std::string DirCmp_DirName(const std::string &Path);

#endif   /* end of "#ifndef __DIRCOMPARE_H_" */
