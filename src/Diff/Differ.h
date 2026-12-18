/*******************************************************************************
 * FILENAME:
 *    Differ.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the API for the Differ.  The Differ holds the
 *    differences for a 2 or 3 way comparison and keeps them up to date as
 *    the texts are edited.  For 3 way comparisons it also works out the
 *    conflicts and can automatically merge non-conflicting changes.
 *
 *    Internally differences are stored from text 1 -> text 0 and
 *    text 1 -> text 2 (the middle pane is always the "A" side).
 *
 * COPYRIGHT:
 *    Copyright 2026 by Paul Hutchinson
 *    Derived from Meld, Copyright (C) 2002-2006 Stephen Kennedy,
 *    2009-2013 Kai Willadsen, 2009-2010 Piotr Piastucki.
 *
 *    This program is free software; you can redistribute it and/or modify
 *    it under the terms of the GNU General Public License as published by
 *    the Free Software Foundation; either version 2 of the License, or (at
 *    your option) any later version.
 *
 ******************************************************************************/
#ifndef __DIFFER_H_
#define __DIFFER_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "Diff/DiffChunk.h"
#include "Diff/Myers.h"
#include <functional>
#include <string>
#include <vector>

/***  DEFINES                          ***/
#define DIFFER_MAX_SEQ          3

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
/* Result of looking up what chunk a line is in.  -1 means none. */
struct ChunkLocation
{
    int Cur;
    int Prev;
    int Next;
};

/***  CLASS DEFINITIONS                ***/
/* Something that can give the Differ lines of text */
class DiffLineSource
{
    public:
        virtual ~DiffLineSource() {}
        virtual int LineCount(void)=0;
        virtual const std::string &Line(int Index)=0;
};

/* A simple line source that holds a list of strings */
class DiffStringLines : public DiffLineSource
{
    public:
        std::vector<std::string> Lines;

        DiffStringLines() {}
        DiffStringLines(const std::vector<std::string> &NewLines);
        int LineCount(void);
        const std::string &Line(int Index);
};

class Differ
{
    public:
        /* Set to ignore blank lines when finding chunks */
        bool IgnoreBlanks;
        /* Set to try to resolve conflicts automatically (AutoMergeDiffer) */
        bool AutoMerge;
        /* Lines in the middle text that are unresolved after a merge */
        std::vector<int> Unresolved;
        /* Indexes (into AllChanges()) of the conflicting chunks */
        std::vector<int> Conflicts;
        /* Called whenever the list of differences changes */
        std::function<void(void)> DiffsChanged;

        Differ();
        void SetSyncPoints(int Which,const t_SyncPointList &Points);
        bool HaveSyncPoints(void);
        void SetSequences(DiffLineSource **Texts,int NumSeq);
        void ChangeSequence(int Sequence,int StartIdx,int SizeChange,
                DiffLineSource **Texts);
        void Clear(void);

        int NumSequences(void) {return NumSeq;}
        int DiffCount(void);
        ChunkLocation LocateChunk(int Pane,int Line);
        DiffChunk GetChunk(int Index,int FromPane,int ToPane=-1);
        void GetChunkStarts(int Index,int *Starts);
        bool HasChunk(int ToPane,const DiffChunk &Chunk);
        void HasMergeableChanges(int Which,bool *Left,bool *Right);
        const std::vector<MergedChunk> &AllChanges(void);
        std::vector<DiffChunk> PairChanges(int FromIndex,int ToIndex);
        std::vector<DiffChunk> PairChangesInRange(int FromIndex,int ToIndex,
                const int *Lines);
        std::vector<DiffChunk> SingleChanges(int TextIndex);
        std::vector<DiffChunk> SingleChangesInRange(int TextIndex,
                int FirstLine,int LastLine);
        bool SequencesIdentical(void);

    private:
        int NumSeq;
        int SeqLength[DIFFER_MAX_SEQ];
        std::vector<DiffChunk> Diffs[2];
        t_SyncPointList SyncPoints[2];
        std::vector<MergedChunk> MergeCache;
        std::vector<ChunkLocation> LineCache[DIFFER_MAX_SEQ];
        bool Initialised;
        bool Mergeable[4];

        void UpdateMergeCache(DiffLineSource **Texts);
        void UpdateLineCache(void);
        int FindNext(int Diff,int Seq,int Current);
        void DoChangeSequence(int Which,int Sequence,int StartIdx,
                int SizeChange,DiffLineSource **Texts);
        int LocateChunkInDiffs(int WhichDiffs,int Sequence,int Line);
        bool RangeFromLines(int TextIndex,int Lo,int Hi,int *Start,
                int *End);
        void MergeDiffs(std::vector<MergedChunk> &Out,DiffLineSource **Texts);
        void DoAutoMerge(const std::vector<DiffChunk> *Using,
                DiffLineSource **Texts,std::vector<MergedChunk> &Out);
        void MergeBlocks(const std::vector<DiffChunk> *Using,int *Vals);
};

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
std::vector<DiffChunk> DiffLineRanges(DiffLineSource *TextA,int StartA,
        int EndA,DiffLineSource *TextB,int StartB,int EndB,
        const t_SyncPointList *SyncPoints,bool AllOpcodes);
bool LineRangesEqual(DiffLineSource *TextA,int StartA,int EndA,
        DiffLineSource *TextB,int StartB,int EndB);

#endif   /* end of "#ifndef __DIFFER_H_" */
