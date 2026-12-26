/*******************************************************************************
 * FILENAME:
 *    FileDiff.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the file comparison document.  It connects the UI file
 *    comparison view to the Differ: it keeps the differences up to date as
 *    the user edits, tells the UI what to highlight, and does the chunk
 *    actions (push / pull / copy / delete), merging, navigation, saving,
 *    and scroll syncing.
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
#ifndef __FILEDIFF_H_
#define __FILEDIFF_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "App/Doc.h"
#include "App/MainWindow.h"
#include "App/TextFile.h"
#include "Diff/Differ.h"
#include "Filters/Filters.h"
#include "UI/UIFileDiffView.h"
#include "UI/UISystem.h"
#include "VFS/VFS.h"
#include <map>
#include <stdint.h>
#include <string>
#include <vector>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
class FileDiff;

/***  CLASS DEFINITIONS                ***/
/* Gives the Differ the (optionally filtered) lines of one pane, caching
   them so the UI isn't asked for the same line over and over */
class FileDiffLines : public DiffLineSource
{
    public:
        FileDiffLines();
        void Setup(FileDiff *NewOwner,int NewPane,bool NewFiltered);
        int LineCount(void);
        const std::string &Line(int Index);
        void Changed(int StartLine,int Added,int Removed);
        void Reset(void);
        const t_FilterRanges &DimRanges(int Index);

    private:
        FileDiff *Owner;
        int Pane;
        bool Filtered;
        std::vector<std::string> Cache;
        std::vector<t_FilterRanges> Dims;
        std::vector<char> Valid;
        std::string Empty;

        void Fill(int Index);
};

class FileDiff : public Doc
{
    friend class FileDiffLines;

    public:
        /* What a file on disk looked like (to see if it changed) */
        struct DiskState
        {
            bool Exists;
            int64_t Size;
            int64_t MTimeNS;
            uint64_t Inode;             // Changes if an editor replaces it
        };

        FileDiff(MainWindow *Owner,int Panes);
        ~FileDiff();
        bool Init(void);
        void SetFiles(const std::vector<std::string> &Paths,
                const struct FileDiffOptions *Opts);
        bool HandleEvent(const struct UIFDVEvent *Event);

        e_DocTypeType GetDocType(void) {return e_DocType_FileDiff;}
        t_UITabContent *GetTabContent(void);
        std::string GetLabel(void);
        std::string GetToolTip(void);
        void HandleCmd(e_CmdType Cmd);
        void UpdateCmdStates(void);
        bool RequestClose(void);
        void SettingsChanged(unsigned int What);
        void FileChanged(const std::string &Path);
        void CheckDiskChanges(void);
        void Activated(void);

    private:
        struct PaneInfo
        {
            std::string Path;           // "" for a blank pane
            t_VFSHold Hold;             // If the path is virtual
            std::string Label;          // Custom label ("" for none)
            struct TextFileInfo Info;
            bool Loaded;
            bool Watching;              // Check the file for changes
            struct DiskState Disk;      // When we last loaded / saved it
            struct DiskState Seen;      // At the last check
        };
        struct CursorInfo
        {
            int Pane;
            int Line;
            int Chunk;
            int Prev;
            int Next;
            int PrevConflict;
            int NextConflict;
        };
        struct SyncPoint
        {
            int Lines[3];
        };

        t_UIFileDiffView *View;
        int NumPanes;
        struct PaneInfo Panes[3];
        Differ TheDiffer;
        FileDiffLines FilteredLines[3];
        FileDiffLines RawLines[3];
        struct CursorInfo Cursor;
        int LastFocusedPane;
        std::vector<FilterEntry> TextFilters;
        std::vector<struct SyncPoint> SyncPoints;
        std::map<std::string,std::vector<DiffChunk> > InlineCache;
        std::string MergeOutput;
        bool AutoMerge;
        bool PromptResolve;
        bool InScrollSync;
        bool Loading;
        bool InChunkAction;
        bool ShowedIdentical;
        bool IgnoreFilters;
        std::vector<std::string> TempFiles;
        std::string TabLabel;
        class VCView *ParentVC;
        t_UITimer *DiskTimer;

        /* Loading / saving */
        bool LoadPane(int Pane);
        bool OpenInPane(int Pane,const std::string &Path);
        void PathEntered(int Pane,const std::string &Path);
        void RecomputeLabels(void);
        bool SavePane(int Pane,bool SaveAs);
        bool AskSaveModified(void);
        bool AskLoseChanges(void);
        void RevertAll(void);
        std::string PaneDisplayName(int Pane);

        /* Watching the files for changes on disk */
        void RememberDiskState(int Pane);
        void CheckPaneOnDisk(int Pane,bool Settled);
        void ReloadPane(int Pane);

        /* Comparing */
        void CompileTextFilters(void);
        void ResetLineCaches(void);
        void DoFullDiff(void);
        void OnDiffsChanged(void);
        void OnTextChanged(int Pane,int StartLine,int Added,int Removed);
        void PushHighlights(void);
        void PushInlineHighlights(void);
        void PushDimmedRanges(void);
        void ShowStatusMessages(void);
        std::string ChunkText(int Pane,int Start,int End);
        DiffLineSource **FilteredTexts(void);
        DiffLineSource **RawTexts(void);

        /* Cursor / navigation */
        void UpdateCursor(int Pane,bool Force);
        void GoToChunk(int Target,int Pane,bool Centered);
        void ScrollToChunkIndex(int Index);
        void NextDiff(int Direction);
        int FocusedPane(bool UseLast);

        /* Chunk actions */
        void ReplaceChunk(int Src,int Dst,const DiffChunk &Chunk);
        void CopyChunk(int Src,int Dst,const DiffChunk &Chunk,bool CopyUp);
        void DeleteChunk(int Src,const DiffChunk &Chunk);
        bool GetActionChunk(int Src,int Dst,DiffChunk &Chunk);
        void DoChunkAction(const struct UIFDVEventChunk &Info,
                e_UIChunkActionType Action);
        void ChunkClicked(const struct UIFDVEventChunkClick &Click);
        void PushChange(int Direction);
        void PullChange(int Direction);
        void CopyChange(int Direction,bool CopyUp);
        void DeleteChange(void);
        void MergeAllFrom(int Direction);
        void MergeAll(void);
        void ActionSensitivity(bool *States);

        /* Scrolling */
        void SyncScroll(int Master);

        /* Find / replace */
        int FindPane(void);
        void HandleFindBar(e_UIFDVFindBarType What);
        void FindNext(bool Backwards);
        bool DoFind(const struct UIFDVFindOptions &Opts,bool Backwards);
        void DoReplace(const struct UIFDVFindOptions &Opts);
        void DoReplaceAll(const struct UIFDVFindOptions &Opts);

        /* Misc */
        void ApplyViewSettings(void);
        void AddSyncPoint(void);
        void ClearSyncPoints(void);
        void RefreshSyncPoints(void);
        void SwapPanes(void);
        void FormatAsPatch(void);
        void OpenExternal(void);
        void GoToLine(void);
};

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/

#endif   /* end of "#ifndef __FILEDIFF_H_" */
