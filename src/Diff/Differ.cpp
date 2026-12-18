/*******************************************************************************
 * FILENAME:
 *    Differ.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Differ.  It is a port of Meld's diffutil.Differ and
 *    merge.AutoMergeDiffer classes.  It holds the 2 or 3 way differences
 *    and keeps them up to date as the texts are changed.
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

/*** HEADER FILES TO INCLUDE  ***/
#include "Diff/Differ.h"
#include <algorithm>
#include <deque>
#include <unordered_map>

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/
static DiffChunk ConsumeBlankLines(const DiffChunk &Chunk,
        DiffLineSource **Texts,int Pane1,int Pane2);
static void FindBlankLines(DiffLineSource *Txt,int &Lo,int &Hi);
static void AssignRange(std::vector<ChunkLocation> &List,int Start,int End,
        const ChunkLocation &Value);
static ChunkLocation MakeLoc(int Cur,int Prev,int Next);

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    DiffStringLines::DiffStringLines
 *
 * SYNOPSIS:
 *    DiffStringLines::DiffStringLines(
 *          const std::vector<std::string> &NewLines);
 *
 * PARAMETERS:
 *    NewLines [I] -- The lines to copy in
 *
 * FUNCTION:
 *    Makes a line source from a list of strings.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    DiffLineSource
 ******************************************************************************/
DiffStringLines::DiffStringLines(const std::vector<std::string> &NewLines)
{
    Lines=NewLines;
}

/*******************************************************************************
 * NAME:
 *    DiffStringLines::LineCount
 *
 * SYNOPSIS:
 *    int DiffStringLines::LineCount(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets the number of lines.
 *
 * RETURNS:
 *    The number of lines.
 *
 * SEE ALSO:
 *    DiffStringLines::Line()
 ******************************************************************************/
int DiffStringLines::LineCount(void)
{
    return Lines.size();
}

/*******************************************************************************
 * NAME:
 *    DiffStringLines::Line
 *
 * SYNOPSIS:
 *    const std::string &DiffStringLines::Line(int Index);
 *
 * PARAMETERS:
 *    Index [I] -- The line to get
 *
 * FUNCTION:
 *    Gets a line of text.
 *
 * RETURNS:
 *    The text of the line.
 *
 * SEE ALSO:
 *    DiffStringLines::LineCount()
 ******************************************************************************/
const std::string &DiffStringLines::Line(int Index)
{
    return Lines[Index];
}

/*******************************************************************************
 * NAME:
 *    DiffLineRanges
 *
 * SYNOPSIS:
 *    std::vector<DiffChunk> DiffLineRanges(DiffLineSource *TextA,
 *          int StartA,int EndA,DiffLineSource *TextB,int StartB,int EndB,
 *          const t_SyncPointList *SyncPoints,bool AllOpcodes);
 *
 * PARAMETERS:
 *    TextA [I] -- The "A" text
 *    StartA [I] -- The first line of A to compare
 *    EndA [I] -- One past the last line of A to compare
 *    TextB [I] -- The "B" text
 *    StartB [I] -- The first line of B to compare
 *    EndB [I] -- One past the last line of B to compare
 *    SyncPoints [I] -- Sync points to use (relative to StartA/StartB) or
 *                      NULL for none.
 *    AllOpcodes [I] -- true = include the 'equal' chunks, false = only
 *                      return the differences.
 *
 * FUNCTION:
 *    Compares a range of lines from one text with a range of lines from
 *    another.  The ranges are clamped to the size of the texts.  The
 *    returned chunks are offset so they are in the texts' line numbers.
 *
 * RETURNS:
 *    The list of chunks.
 *
 * SEE ALSO:
 *    MyersMatcher
 ******************************************************************************/
std::vector<DiffChunk> DiffLineRanges(DiffLineSource *TextA,int StartA,
        int EndA,DiffLineSource *TextB,int StartB,int EndB,
        const t_SyncPointList *SyncPoints,bool AllOpcodes)
{
    std::unordered_map<std::string,int32_t> Ids;
    t_MyersSeq SeqA;
    t_MyersSeq SeqB;
    std::vector<DiffChunk> Ret;
    unsigned int r;
    int l;

    StartA=std::max(0,std::min(StartA,TextA->LineCount()));
    EndA=std::max(StartA,std::min(EndA,TextA->LineCount()));
    StartB=std::max(0,std::min(StartB,TextB->LineCount()));
    EndB=std::max(StartB,std::min(EndB,TextB->LineCount()));

    SeqA.reserve(EndA-StartA);
    SeqB.reserve(EndB-StartB);
    for(l=StartA;l<EndA;l++)
        SeqA.push_back(Ids.emplace(TextA->Line(l),Ids.size()).first->second);
    for(l=StartB;l<EndB;l++)
        SeqB.push_back(Ids.emplace(TextB->Line(l),Ids.size()).first->second);

    MyersMatcher Matcher(SeqA,SeqB,e_MyersMode_Line);
    if(SyncPoints!=NULL)
        Matcher.SetSyncPoints(*SyncPoints);
    if(AllOpcodes)
        Ret=Matcher.GetOpcodes();
    else
        Ret=Matcher.GetDifferenceOpcodes();

    for(r=0;r<Ret.size();r++)
    {
        Ret[r].StartA+=StartA;
        Ret[r].EndA+=StartA;
        Ret[r].StartB+=StartB;
        Ret[r].EndB+=StartB;
    }
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    LineRangesEqual
 *
 * SYNOPSIS:
 *    bool LineRangesEqual(DiffLineSource *TextA,int StartA,int EndA,
 *          DiffLineSource *TextB,int StartB,int EndB);
 *
 * PARAMETERS:
 *    TextA [I] -- The "A" text
 *    StartA [I] -- The first line of A to compare
 *    EndA [I] -- One past the last line of A
 *    TextB [I] -- The "B" text
 *    StartB [I] -- The first line of B to compare
 *    EndB [I] -- One past the last line of B
 *
 * FUNCTION:
 *    Checks if two ranges of lines are the same (the same as comparing
 *    two Python list slices).
 *
 * RETURNS:
 *    true -- The ranges have the same lines
 *    false -- The ranges are different
 *
 * SEE ALSO:
 *    DiffLineRanges()
 ******************************************************************************/
bool LineRangesEqual(DiffLineSource *TextA,int StartA,int EndA,
        DiffLineSource *TextB,int StartB,int EndB)
{
    int l;

    StartA=std::max(0,std::min(StartA,TextA->LineCount()));
    EndA=std::max(StartA,std::min(EndA,TextA->LineCount()));
    StartB=std::max(0,std::min(StartB,TextB->LineCount()));
    EndB=std::max(StartB,std::min(EndB,TextB->LineCount()));

    if(EndA-StartA!=EndB-StartB)
        return false;
    for(l=0;l<EndA-StartA;l++)
        if(TextA->Line(StartA+l)!=TextB->Line(StartB+l))
            return false;
    return true;
}

/*******************************************************************************
 * NAME:
 *    Differ::Differ
 *
 * SYNOPSIS:
 *    Differ::Differ();
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Makes a new empty differ.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    Differ::SetSequences()
 ******************************************************************************/
Differ::Differ()
{
    int r;

    IgnoreBlanks=false;
    AutoMerge=false;
    NumSeq=0;
    for(r=0;r<DIFFER_MAX_SEQ;r++)
        SeqLength[r]=0;
    Initialised=false;
    for(r=0;r<4;r++)
        Mergeable[r]=false;
}

/*******************************************************************************
 * NAME:
 *    Differ::SetSyncPoints
 *
 * SYNOPSIS:
 *    void Differ::SetSyncPoints(int Which,const t_SyncPointList &Points);
 *
 * PARAMETERS:
 *    Which [I] -- Which pair of texts this is for.  0 = middle/left,
 *                 1 = middle/right.
 *    Points [I] -- The list of (middle line, other line) sync points.
 *                  An empty list removes the sync points.
 *
 * FUNCTION:
 *    Sets the sync points to use the next time SetSequences() is called.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    Differ::HaveSyncPoints()
 ******************************************************************************/
void Differ::SetSyncPoints(int Which,const t_SyncPointList &Points)
{
    if(Which<0 || Which>1)
        return;
    SyncPoints[Which]=Points;
}

/*******************************************************************************
 * NAME:
 *    Differ::HaveSyncPoints
 *
 * SYNOPSIS:
 *    bool Differ::HaveSyncPoints(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Checks if any sync points are set.  When there are sync points the
 *    live updating of differences is turned off.
 *
 * RETURNS:
 *    true -- There are sync points
 *    false -- There are no sync points
 *
 * SEE ALSO:
 *    Differ::SetSyncPoints()
 ******************************************************************************/
bool Differ::HaveSyncPoints(void)
{
    return !SyncPoints[0].empty() || !SyncPoints[1].empty();
}

/*******************************************************************************
 * NAME:
 *    Differ::SetSequences
 *
 * SYNOPSIS:
 *    void Differ::SetSequences(DiffLineSource **Texts,int NumSeq);
 *
 * PARAMETERS:
 *    Texts [I] -- An array of 'NumSeq' texts to compare
 *    NumSeq [I] -- The number of texts (1 to 3)
 *
 * FUNCTION:
 *    Does a full comparison of the texts.  DiffsChanged is called when
 *    done.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    Differ::ChangeSequence()
 ******************************************************************************/
void Differ::SetSequences(DiffLineSource **Texts,int NewNumSeq)
{
    int i;

    if(NewNumSeq<0)
        NewNumSeq=0;
    if(NewNumSeq>DIFFER_MAX_SEQ)
        NewNumSeq=DIFFER_MAX_SEQ;

    Diffs[0].clear();
    Diffs[1].clear();
    NumSeq=NewNumSeq;
    for(i=0;i<DIFFER_MAX_SEQ;i++)
        SeqLength[i]=(i<NumSeq?Texts[i]->LineCount():0);

    for(i=0;i<NumSeq-1;i++)
    {
        Diffs[i]=DiffLineRanges(Texts[1],0,SeqLength[1],Texts[i*2],0,
                SeqLength[i*2],SyncPoints[i].empty()?NULL:&SyncPoints[i],
                false);
    }
    Initialised=true;
    UpdateMergeCache(Texts);
}

/*******************************************************************************
 * NAME:
 *    Differ::Clear
 *
 * SYNOPSIS:
 *    void Differ::Clear(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Removes all the differences.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    Differ::SetSequences()
 ******************************************************************************/
void Differ::Clear(void)
{
    DiffStringLines Empty;
    DiffLineSource *Texts[DIFFER_MAX_SEQ];
    int r;

    Diffs[0].clear();
    Diffs[1].clear();
    for(r=0;r<DIFFER_MAX_SEQ;r++)
    {
        SeqLength[r]=0;
        Texts[r]=&Empty;
    }
    Initialised=false;
    UpdateMergeCache(Texts);
}

/*******************************************************************************
 * NAME:
 *    Differ::UpdateMergeCache
 *
 * SYNOPSIS:
 *    void Differ::UpdateMergeCache(DiffLineSource **Texts);
 *
 * PARAMETERS:
 *    Texts [I] -- The texts being compared
 *
 * FUNCTION:
 *    Rebuilds the list of paired changes, the conflict list and the line
 *    lookup cache from the current differences.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    Differ::UpdateLineCache()
 ******************************************************************************/
void Differ::UpdateMergeCache(DiffLineSource **Texts)
{
    std::vector<MergedChunk> NewCache;
    MergedChunk MC;
    unsigned int r;
    bool M0;
    bool M1;

    MergeCache.clear();
    if(NumSeq==3)
    {
        MergeDiffs(MergeCache,Texts);
    }
    else
    {
        for(r=0;r<Diffs[0].size();r++)
        {
            MC.C[0]=Diffs[0][r];
            MC.C[1]=DiffChunk();
            MergeCache.push_back(MC);
        }
    }

    if(IgnoreBlanks)
    {
        /* We don't handle altering the chunk-type of conflicts in three-way
           comparisons where e.g., pane 1 and 3 differ in blank lines */
        for(r=0;r<MergeCache.size();r++)
        {
            MC.C[0]=ConsumeBlankLines(MergeCache[r].C[0],Texts,1,0);
            MC.C[1]=ConsumeBlankLines(MergeCache[r].C[1],Texts,1,2);
            if(MC.C[0].Valid || MC.C[1].Valid)
                NewCache.push_back(MC);
        }
        MergeCache=NewCache;
    }

    M0=false;
    M1=false;
    for(r=0;r<MergeCache.size();r++)
    {
        if(MergeCache[r].C[0].Valid &&
                MergeCache[r].C[0].Tag!=e_ChunkTag_Conflict)
        {
            M0=true;
        }
        if(MergeCache[r].C[1].Valid &&
                MergeCache[r].C[1].Tag!=e_ChunkTag_Conflict)
        {
            M1=true;
        }
        if(M0 && M1)
            break;
    }
    Mergeable[0]=false;
    Mergeable[1]=M0;
    Mergeable[2]=M1;
    Mergeable[3]=false;

    /* Conflicts can only occur when there are three panes, and will always
       involve the middle pane */
    Conflicts.clear();
    for(r=0;r<MergeCache.size();r++)
    {
        if((MergeCache[r].C[0].Valid &&
                MergeCache[r].C[0].Tag==e_ChunkTag_Conflict) ||
                (MergeCache[r].C[1].Valid &&
                MergeCache[r].C[1].Tag==e_ChunkTag_Conflict))
        {
            Conflicts.push_back(r);
        }
    }

    UpdateLineCache();
    if(DiffsChanged)
        DiffsChanged();
}

/*******************************************************************************
 * NAME:
 *    Differ::FindNext
 *
 * SYNOPSIS:
 *    int Differ::FindNext(int Diff,int Seq,int Current);
 *
 * PARAMETERS:
 *    Diff [I] -- Which side of the merged chunk to look at
 *    Seq [I] -- Which text we are working on
 *    Current [I] -- The current chunk index
 *
 * FUNCTION:
 *    Finds the next chunk after 'Current' that affects text 'Seq'.
 *
 * RETURNS:
 *    The index of the next chunk or -1 if there is none.
 *
 * SEE ALSO:
 *    Differ::UpdateLineCache()
 ******************************************************************************/
int Differ::FindNext(int Diff,int Seq,int Current)
{
    int LastChunk;
    int j;

    LastChunk=MergeCache.size();
    if(Seq==1 && Current+1<LastChunk)
        return Current+1;

    for(j=Current+1;j<LastChunk;j++)
        if(MergeCache[j].C[Diff].Valid)
            return j;
    return -1;
}

/*******************************************************************************
 * NAME:
 *    Differ::UpdateLineCache
 *
 * SYNOPSIS:
 *    void Differ::UpdateLineCache(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Caches a mapping from line index to per-pane chunk indices.  This lets
 *    the UI quickly find the current, next and previous chunks when the
 *    cursor moves.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    Differ::LocateChunk()
 ******************************************************************************/
void Differ::UpdateLineCache(void)
{
    static const int SeqParams[3][4]=
    {
        {0,0,3,4},
        {0,1,1,2},
        {1,2,3,4}
    };
    int Prev[3];
    int Next[3];
    int OldEnd[3];
    unsigned int i;
    int p;
    int Diff;
    int Seq;
    int Lo;
    int Hi;
    int Start;
    int End;
    int Last;
    int Vals[5];
    const DiffChunk *C;

    for(p=0;p<DIFFER_MAX_SEQ;p++)
    {
        LineCache[p].clear();
        if(p<NumSeq)
            LineCache[p].assign(SeqLength[p]+1,MakeLoc(-1,-1,-1));
    }

    for(p=0;p<3;p++)
    {
        Prev[p]=-1;
        OldEnd[p]=0;
    }
    Next[0]=FindNext(0,0,-1);
    Next[1]=FindNext(0,1,-1);
    Next[2]=FindNext(1,2,-1);

    for(i=0;i<MergeCache.size();i++)
    {
        for(p=0;p<3;p++)
        {
            Diff=SeqParams[p][0];
            Seq=SeqParams[p][1];
            Lo=SeqParams[p][2];
            Hi=SeqParams[p][3];
            if(!MergeCache[i].C[Diff].Valid)
            {
                if(Seq==1)
                    Diff=1;
                else
                    continue;
            }
            C=&MergeCache[i].C[Diff];
            Vals[1]=C->StartA;
            Vals[2]=C->EndA;
            Vals[3]=C->StartB;
            Vals[4]=C->EndB;
            Start=Vals[Lo];
            End=Vals[Hi];
            Last=OldEnd[Seq];
            if(Start>Last)
            {
                AssignRange(LineCache[Seq],Last,Start,
                        MakeLoc(-1,Prev[Seq],Next[Seq]));
            }

            /* For insert chunks, claim the subsequent line */
            if(Start==End)
                End++;

            Next[Seq]=FindNext(Diff,Seq,i);
            AssignRange(LineCache[Seq],Start,End,MakeLoc(i,Prev[Seq],
                    Next[Seq]));
            Prev[Seq]=i;
            OldEnd[Seq]=End;
        }
    }

    for(Seq=0;Seq<3;Seq++)
    {
        Last=OldEnd[Seq];
        End=LineCache[Seq].size();
        if(Last<End)
            AssignRange(LineCache[Seq],Last,End,MakeLoc(-1,Prev[Seq],
                    Next[Seq]));
    }
}

/*******************************************************************************
 * NAME:
 *    Differ::ChangeSequence
 *
 * SYNOPSIS:
 *    void Differ::ChangeSequence(int Sequence,int StartIdx,int SizeChange,
 *          DiffLineSource **Texts);
 *
 * PARAMETERS:
 *    Sequence [I] -- The text that changed (0-2)
 *    StartIdx [I] -- The first line that changed
 *    SizeChange [I] -- The number of lines added (positive) or removed
 *                      (negative)
 *    Texts [I] -- The texts being compared (with the change already done)
 *
 * FUNCTION:
 *    Updates the differences after one of the texts has been edited.  Only
 *    the area around the change is compared again.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    Differ::SetSequences()
 ******************************************************************************/
void Differ::ChangeSequence(int Sequence,int StartIdx,int SizeChange,
        DiffLineSource **Texts)
{
    unsigned int Lo;
    unsigned int Hi;
    unsigned int r;

    if(Sequence<0 || Sequence>=NumSeq)
        return;

    /* AutoMergeDiffer: keep the unresolved list in step with the middle */
    if(Sequence==1)
    {
        Lo=0;
        for(r=0;r<Unresolved.size();r++)
        {
            if(StartIdx<=Unresolved[r])
                break;
            Lo++;
        }
        if(Lo<Unresolved.size())
        {
            Hi=Lo;
            if(SizeChange<0)
            {
                for(r=Lo;r<Unresolved.size();r++)
                {
                    if(StartIdx-SizeChange<=Unresolved[r])
                        break;
                    Hi++;
                }
            }
            else if(SizeChange==0 && StartIdx==Unresolved[Lo])
            {
                Hi++;
            }
            for(r=Hi;r<Unresolved.size();r++)
                Unresolved[r]+=SizeChange;
            Unresolved.erase(Unresolved.begin()+Lo,Unresolved.begin()+Hi);
        }
    }

    if(Sequence==0 || Sequence==1)
        DoChangeSequence(0,Sequence,StartIdx,SizeChange,Texts);
    if(Sequence==2 || (Sequence==1 && NumSeq==3))
        DoChangeSequence(1,Sequence,StartIdx,SizeChange,Texts);
    SeqLength[Sequence]+=SizeChange;

    UpdateMergeCache(Texts);
}

/*******************************************************************************
 * NAME:
 *    Differ::LocateChunkInDiffs
 *
 * SYNOPSIS:
 *    int Differ::LocateChunkInDiffs(int WhichDiffs,int Sequence,int Line);
 *
 * PARAMETERS:
 *    WhichDiffs [I] -- Which list of differences to look in
 *    Sequence [I] -- Which text 'Line' is in
 *    Line [I] -- The line to find
 *
 * FUNCTION:
 *    Finds the index of the first chunk that ends after 'Line'.
 *
 * RETURNS:
 *    The index of the chunk or the number of chunks if there is none.
 *
 * SEE ALSO:
 *    Differ::DoChangeSequence()
 ******************************************************************************/
int Differ::LocateChunkInDiffs(int WhichDiffs,int Sequence,int Line)
{
    unsigned int r;
    int High;

    for(r=0;r<Diffs[WhichDiffs].size();r++)
    {
        if(Sequence==1)
            High=Diffs[WhichDiffs][r].EndA;
        else
            High=Diffs[WhichDiffs][r].EndB;
        if(Line<High)
            return r;
    }
    return Diffs[WhichDiffs].size();
}

/*******************************************************************************
 * NAME:
 *    Differ::DoChangeSequence
 *
 * SYNOPSIS:
 *    void Differ::DoChangeSequence(int Which,int Sequence,int StartIdx,
 *          int SizeChange,DiffLineSource **Texts);
 *
 * PARAMETERS:
 *    Which [I] -- Which list of differences to update
 *    Sequence [I] -- The text that changed
 *    StartIdx [I] -- The first line that changed
 *    SizeChange [I] -- The number of lines added / removed
 *    Texts [I] -- The texts being compared
 *
 * FUNCTION:
 *    Compares the area around a change again and updates one of the
 *    difference lists.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    Differ::ChangeSequence()
 ******************************************************************************/
void Differ::DoChangeSequence(int Which,int Sequence,int StartIdx,
        int SizeChange,DiffLineSource **Texts)
{
    std::vector<DiffChunk> &D=Diffs[Which];
    std::vector<DiffChunk> NewDiffs;
    int LinesAdded[3];
    int LoIdx;
    int HiIdx;
    int LoRange[2];
    int HiRange[2];
    int RangeX[2];
    int Range1[2];
    int x;
    unsigned int r;

    LinesAdded[0]=0;
    LinesAdded[1]=0;
    LinesAdded[2]=0;
    LinesAdded[Sequence]=SizeChange;

    LoIdx=LocateChunkInDiffs(Which,Sequence,StartIdx);
    if(SizeChange<0)
        HiIdx=LocateChunkInDiffs(Which,Sequence,StartIdx-SizeChange);
    else
        HiIdx=LoIdx;

    if(LoIdx>0)
    {
        LoIdx--;
        LoRange[0]=D[LoIdx].StartB;
        LoRange[1]=D[LoIdx].StartA;
    }
    else
    {
        LoRange[0]=0;
        LoRange[1]=0;
    }

    x=Which*2;
    if(HiIdx<(int)D.size())
    {
        HiIdx++;
        HiRange[0]=D[HiIdx-1].EndB;
        HiRange[1]=D[HiIdx-1].EndA;
    }
    else
    {
        HiRange[0]=SeqLength[x];
        HiRange[1]=SeqLength[1];
    }

    RangeX[0]=LoRange[0];
    RangeX[1]=HiRange[0]+LinesAdded[x];
    Range1[0]=LoRange[1];
    Range1[1]=HiRange[1]+LinesAdded[1];

    NewDiffs=DiffLineRanges(Texts[1],Range1[0],Range1[1],Texts[x],RangeX[0],
            RangeX[1],NULL,false);

    for(r=HiIdx;r<D.size();r++)
    {
        D[r].StartA+=LinesAdded[1];
        D[r].EndA+=LinesAdded[1];
        D[r].StartB+=LinesAdded[x];
        D[r].EndB+=LinesAdded[x];
    }
    D.erase(D.begin()+LoIdx,D.begin()+HiIdx);
    D.insert(D.begin()+LoIdx,NewDiffs.begin(),NewDiffs.end());
}

/*******************************************************************************
 * NAME:
 *    Differ::LocateChunk
 *
 * SYNOPSIS:
 *    ChunkLocation Differ::LocateChunk(int Pane,int Line);
 *
 * PARAMETERS:
 *    Pane [I] -- The text the line is in
 *    Line [I] -- The line to look up
 *
 * FUNCTION:
 *    Finds the chunk that contains a line along with the previous and next
 *    chunks.
 *
 * RETURNS:
 *    The current, previous and next chunk indexes.  Any of them may be -1
 *    if there is no such chunk.
 *
 * SEE ALSO:
 *    Differ::GetChunk()
 ******************************************************************************/
ChunkLocation Differ::LocateChunk(int Pane,int Line)
{
    if(Pane<0 || Pane>=DIFFER_MAX_SEQ || Line<0 ||
            Line>=(int)LineCache[Pane].size())
    {
        return MakeLoc(-1,-1,-1);
    }
    return LineCache[Pane][Line];
}

/*******************************************************************************
 * NAME:
 *    Differ::DiffCount
 *
 * SYNOPSIS:
 *    int Differ::DiffCount(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets the number of merged chunks.
 *
 * RETURNS:
 *    The number of chunks.
 *
 * SEE ALSO:
 *    Differ::AllChanges()
 ******************************************************************************/
int Differ::DiffCount(void)
{
    return MergeCache.size();
}

/*******************************************************************************
 * NAME:
 *    Differ::GetChunk
 *
 * SYNOPSIS:
 *    DiffChunk Differ::GetChunk(int Index,int FromPane,int ToPane);
 *
 * PARAMETERS:
 *    Index [I] -- The chunk index
 *    FromPane [I] -- The pane the chunk is seen from (the A side)
 *    ToPane [I] -- The other pane or -1 to use any change starting at
 *                  'FromPane'.
 *
 * FUNCTION:
 *    Gets the index-th change as seen from 'FromPane'.
 *
 * RETURNS:
 *    The chunk (may be invalid if there is no such change).
 *
 * SEE ALSO:
 *    Differ::LocateChunk()
 ******************************************************************************/
DiffChunk Differ::GetChunk(int Index,int FromPane,int ToPane)
{
    int Sequence;
    DiffChunk Chunk;

    if(Index<0 || Index>=(int)MergeCache.size())
        return DiffChunk();

    Sequence=(FromPane==2 || ToPane==2)?1:0;
    Chunk=MergeCache[Index].C[Sequence];
    if(FromPane==0 || FromPane==2)
        return ReverseChunk(Chunk);

    if(ToPane<0 && !Chunk.Valid)
        Chunk=MergeCache[Index].C[1];
    return Chunk;
}

/*******************************************************************************
 * NAME:
 *    Differ::GetChunkStarts
 *
 * SYNOPSIS:
 *    void Differ::GetChunkStarts(int Index,int *Starts);
 *
 * PARAMETERS:
 *    Index [I] -- The chunk index
 *    Starts [O] -- An array of 3 ints that is filled with the first line
 *                  of the chunk in each pane (-1 if not in that pane)
 *
 * FUNCTION:
 *    Gets the starting lines of all chunks at an index.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    Differ::GetChunk()
 ******************************************************************************/
void Differ::GetChunkStarts(int Index,int *Starts)
{
    Starts[0]=-1;
    Starts[1]=-1;
    Starts[2]=-1;
    if(Index<0 || Index>=(int)MergeCache.size())
        return;
    if(MergeCache[Index].C[0].Valid)
    {
        Starts[0]=MergeCache[Index].C[0].StartB;
        Starts[1]=MergeCache[Index].C[0].StartA;
    }
    if(MergeCache[Index].C[1].Valid)
        Starts[2]=MergeCache[Index].C[1].StartB;
}

/*******************************************************************************
 * NAME:
 *    Differ::HasChunk
 *
 * SYNOPSIS:
 *    bool Differ::HasChunk(int ToPane,const DiffChunk &Chunk);
 *
 * PARAMETERS:
 *    ToPane [I] -- The other pane the chunk goes to (0 or 2)
 *    Chunk [I] -- The chunk (as seen from the middle) to look for
 *
 * FUNCTION:
 *    Checks if a chunk still exists in the current differences.
 *
 * RETURNS:
 *    true -- The chunk exists
 *    false -- The chunk is gone
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool Differ::HasChunk(int ToPane,const DiffChunk &Chunk)
{
    ChunkLocation Loc;
    int Sequence;

    Sequence=(ToPane==2)?1:0;
    Loc=LocateChunk(1,Chunk.StartA);
    if(Loc.Cur<0)
        return false;
    return MergeCache[Loc.Cur].C[Sequence]==Chunk;
}

/*******************************************************************************
 * NAME:
 *    Differ::HasMergeableChanges
 *
 * SYNOPSIS:
 *    void Differ::HasMergeableChanges(int Which,bool *Left,bool *Right);
 *
 * PARAMETERS:
 *    Which [I] -- The pane to check
 *    Left [O] -- true if there are changes that can be merged from the left
 *    Right [O] -- true if there are changes that can be merged from the
 *                 right
 *
 * FUNCTION:
 *    Checks if there are non-conflicting changes that can be merged into a
 *    pane.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void Differ::HasMergeableChanges(int Which,bool *Left,bool *Right)
{
    *Left=false;
    *Right=false;
    if(Which<0 || Which>2)
        return;
    *Left=Mergeable[Which];
    *Right=Mergeable[Which+1];
}

/*******************************************************************************
 * NAME:
 *    Differ::AllChanges
 *
 * SYNOPSIS:
 *    const std::vector<MergedChunk> &Differ::AllChanges(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets all the merged chunks.
 *
 * RETURNS:
 *    A reference to the list of merged chunks.
 *
 * SEE ALSO:
 *    Differ::PairChanges()
 ******************************************************************************/
const std::vector<MergedChunk> &Differ::AllChanges(void)
{
    return MergeCache;
}

/*******************************************************************************
 * NAME:
 *    Differ::RangeFromLines
 *
 * SYNOPSIS:
 *    bool Differ::RangeFromLines(int TextIndex,int Lo,int Hi,int *Start,
 *          int *End);
 *
 * PARAMETERS:
 *    TextIndex [I] -- The text the lines are in
 *    Lo [I] -- The first line
 *    Hi [I] -- The last line
 *    Start [O] -- The first chunk index (-1 for none)
 *    End [O] -- The last chunk index (-1 for none)
 *
 * FUNCTION:
 *    Finds the range of chunks that covers a range of lines.
 *
 * RETURNS:
 *    true -- Both start and end are valid
 *    false -- Start or End is -1
 *
 * SEE ALSO:
 *    Differ::PairChangesInRange()
 ******************************************************************************/
bool Differ::RangeFromLines(int TextIndex,int Lo,int Hi,int *Start,int *End)
{
    ChunkLocation Top;
    ChunkLocation Bottom;

    Top=LocateChunk(TextIndex,Lo);
    *Start=Top.Cur;
    if(*Start<0)
        *Start=Top.Next;
    Bottom=LocateChunk(TextIndex,Hi);
    *End=Bottom.Cur;
    if(*End<0)
        *End=Bottom.Prev;
    return *Start>=0 && *End>=0;
}

/*******************************************************************************
 * NAME:
 *    Differ::PairChanges
 *
 * SYNOPSIS:
 *    std::vector<DiffChunk> Differ::PairChanges(int FromIndex,int ToIndex);
 *    std::vector<DiffChunk> Differ::PairChangesInRange(int FromIndex,
 *          int ToIndex,const int *Lines);
 *
 * PARAMETERS:
 *    FromIndex [I] -- The "A" text
 *    ToIndex [I] -- The "B" text (one of the texts must be the middle)
 *    Lines [I] -- 4 ints.  The first / last visible line in FromIndex
 *                 and the first / last visible line in ToIndex.
 *
 * FUNCTION:
 *    Gets all the changes between the middle text and one of the other
 *    texts as seen from 'FromIndex'.  The InRange version only returns
 *    the chunks near the given lines.
 *
 * RETURNS:
 *    The list of chunks.
 *
 * SEE ALSO:
 *    Differ::SingleChanges()
 ******************************************************************************/
std::vector<DiffChunk> Differ::PairChanges(int FromIndex,int ToIndex)
{
    std::vector<DiffChunk> Ret;
    unsigned int r;
    int Seq;

    if(FromIndex==1)
    {
        Seq=ToIndex/2;
        for(r=0;r<MergeCache.size();r++)
            if(MergeCache[r].C[Seq].Valid)
                Ret.push_back(MergeCache[r].C[Seq]);
    }
    else
    {
        Seq=FromIndex/2;
        for(r=0;r<MergeCache.size();r++)
            if(MergeCache[r].C[Seq].Valid)
                Ret.push_back(ReverseChunk(MergeCache[r].C[Seq]));
    }
    return Ret;
}

std::vector<DiffChunk> Differ::PairChangesInRange(int FromIndex,int ToIndex,
        const int *Lines)
{
    std::vector<DiffChunk> Ret;
    int Start1;
    int End1;
    int Start2;
    int End2;
    int Start;
    int End;
    int r;
    int Seq;

    RangeFromLines(FromIndex,Lines[0],Lines[1],&Start1,&End1);
    RangeFromLines(ToIndex,Lines[2],Lines[3],&Start2,&End2);
    if((Start1<0 || End1<0) && (Start2<0 || End2<0))
        return Ret;

    if(Start1<0 && Start2<0)
        return Ret;
    if(End1<0 && End2<0)
        return Ret;
    if(Start1<0)
        Start=Start2;
    else if(Start2<0)
        Start=Start1;
    else
        Start=std::min(Start1,Start2);
    End=std::max(End1,End2);

    for(r=Start;r<=End && r<(int)MergeCache.size();r++)
    {
        if(FromIndex==1)
        {
            Seq=ToIndex/2;
            if(MergeCache[r].C[Seq].Valid)
                Ret.push_back(MergeCache[r].C[Seq]);
        }
        else
        {
            Seq=FromIndex/2;
            if(MergeCache[r].C[Seq].Valid)
                Ret.push_back(ReverseChunk(MergeCache[r].C[Seq]));
        }
    }
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    Differ::SingleChanges
 *
 * SYNOPSIS:
 *    std::vector<DiffChunk> Differ::SingleChanges(int TextIndex);
 *    std::vector<DiffChunk> Differ::SingleChangesInRange(int TextIndex,
 *          int FirstLine,int LastLine);
 *
 * PARAMETERS:
 *    TextIndex [I] -- The text to get the changes for
 *    FirstLine [I] -- The first line to get changes for
 *    LastLine [I] -- The last line to get changes for
 *
 * FUNCTION:
 *    Gets the changes for one text only (the A side of each chunk is in
 *    'TextIndex').
 *
 * RETURNS:
 *    The list of chunks.
 *
 * SEE ALSO:
 *    Differ::PairChanges()
 ******************************************************************************/
std::vector<DiffChunk> Differ::SingleChanges(int TextIndex)
{
    std::vector<DiffChunk> Ret;
    unsigned int r;
    int Seq;

    if(TextIndex==0 || TextIndex==2)
    {
        Seq=TextIndex/2;
        for(r=0;r<MergeCache.size();r++)
            if(MergeCache[r].C[Seq].Valid)
                Ret.push_back(ReverseChunk(MergeCache[r].C[Seq]));
    }
    else
    {
        for(r=0;r<MergeCache.size();r++)
        {
            if(MergeCache[r].C[0].Valid)
                Ret.push_back(MergeCache[r].C[0]);
            else
                Ret.push_back(MergeCache[r].C[1]);
        }
    }
    return Ret;
}

std::vector<DiffChunk> Differ::SingleChangesInRange(int TextIndex,
        int FirstLine,int LastLine)
{
    std::vector<DiffChunk> Ret;
    int Start;
    int End;
    int r;
    int Seq;

    if(!RangeFromLines(TextIndex,FirstLine,LastLine,&Start,&End))
        return Ret;

    for(r=Start;r<=End && r<(int)MergeCache.size();r++)
    {
        if(TextIndex==0 || TextIndex==2)
        {
            Seq=TextIndex/2;
            if(MergeCache[r].C[Seq].Valid)
                Ret.push_back(ReverseChunk(MergeCache[r].C[Seq]));
        }
        else
        {
            if(MergeCache[r].C[0].Valid)
                Ret.push_back(MergeCache[r].C[0]);
            else
                Ret.push_back(MergeCache[r].C[1]);
        }
    }
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    Differ::SequencesIdentical
 *
 * SYNOPSIS:
 *    bool Differ::SequencesIdentical(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Checks if all the texts are the same.  An uninitialised comparison is
 *    never considered identical.
 *
 * RETURNS:
 *    true -- The texts are the same
 *    false -- There are differences (or no comparison has been done)
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool Differ::SequencesIdentical(void)
{
    return Diffs[0].empty() && Diffs[1].empty() && Initialised;
}

/*******************************************************************************
 * NAME:
 *    Differ::MergeBlocks
 *
 * SYNOPSIS:
 *    void Differ::MergeBlocks(const std::vector<DiffChunk> *Using,
 *          int *Vals);
 *
 * PARAMETERS:
 *    Using [I] -- Two lists of chunks that overlap in the middle text
 *    Vals [O] -- 6 ints: low0, high0, low1, high1, low2, high2
 *
 * FUNCTION:
 *    Works out the range of lines in each text that is covered by a group
 *    of overlapping chunks.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    Differ::DoAutoMerge()
 ******************************************************************************/
void Differ::MergeBlocks(const std::vector<DiffChunk> *Using,int *Vals)
{
    int LowC;
    int HighC;
    int Low[2];
    int High[2];
    int i;

    LowC=std::min(Using[0].front().StartA,Using[1].front().StartA);
    HighC=std::max(Using[0].back().EndA,Using[1].back().EndA);
    for(i=0;i<2;i++)
    {
        Low[i]=LowC-Using[i].front().StartA+Using[i].front().StartB;
        High[i]=HighC-Using[i].back().EndA+Using[i].back().EndB;
    }
    Vals[0]=Low[0];
    Vals[1]=High[0];
    Vals[2]=LowC;
    Vals[3]=HighC;
    Vals[4]=Low[1];
    Vals[5]=High[1];
}

/*******************************************************************************
 * NAME:
 *    Differ::DoAutoMerge
 *
 * SYNOPSIS:
 *    void Differ::DoAutoMerge(const std::vector<DiffChunk> *Using,
 *          DiffLineSource **Texts,std::vector<MergedChunk> &Out);
 *
 * PARAMETERS:
 *    Using [I] -- Two lists of chunks that overlap in the middle text
 *    Texts [I] -- The texts being compared
 *    Out [I/O] -- The merged chunks are appended to this list
 *
 * FUNCTION:
 *    Merges two groups of overlapping change blocks.  If both sides made
 *    the same change it is not a conflict.  If 'AutoMerge' is set then
 *    more complex conflicts are resolved where possible.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    Differ::MergeDiffs()
 ******************************************************************************/
void Differ::DoAutoMerge(const std::vector<DiffChunk> *Using,
        DiffLineSource **Texts,std::vector<MergedChunk> &Out)
{
    std::deque<DiffChunk> UseQ[2];
    std::vector<DiffChunk> Ops;
    e_ChunkTagType Tag;
    e_ChunkTagType ChunkType;
    MergedChunk MC;
    DiffChunk Seq0;
    DiffChunk Seq1;
    int V[6];
    int l0,h0,l1,h1,l2,h2;
    int Len0,Len1,Len2;
    int s1,e1;
    int i0,i1,End0,End1;
    int HighStart;
    int LowEnd;
    bool TypeOK;
    unsigned int r;
    unsigned int c;
    int u;

    MergeBlocks(Using,V);
    l0=V[0];
    h0=V[1];
    l1=V[2];
    h1=V[3];
    l2=V[4];
    h2=V[5];

    if(h0-l0==h2-l2 && LineRangesEqual(Texts[0],l0,h0,Texts[2],l2,h2))
    {
        if(l1!=h1 && l0==h0)
            Tag=e_ChunkTag_Delete;
        else if(l1!=h1)
            Tag=e_ChunkTag_Replace;
        else
            Tag=e_ChunkTag_Insert;
    }
    else
    {
        Tag=e_ChunkTag_Conflict;
    }
    MC.C[0]=DiffChunk(Tag,l1,h1,l0,h0);
    MC.C[1]=DiffChunk(Tag,l1,h1,l2,h2);

    if(!AutoMerge || Tag!=e_ChunkTag_Conflict)
    {
        Out.push_back(MC);
        return;
    }

    /* We will try to resolve more complex conflicts automatically here...
       if possible */
    Len0=h0-l0;
    Len1=h1-l1;
    Len2=h2-l2;
    if((Len0>0 && Len2>0) && (Len0==Len1 || Len2==Len1 || Len1==0))
    {
        Ops=DiffLineRanges(Texts[0],l0,h0,Texts[2],l2,h2,NULL,true);
        for(r=0;r<Ops.size();r++)
        {
            /* Ops are offset into the texts, make them relative again */
            int c1=Ops[r].StartA-l0;
            int c2=Ops[r].EndA-l0;
            int c3=Ops[r].StartB-l2;
            int c4=Ops[r].EndB-l2;

            s1=l1;
            e1=l1;
            if(Len0==Len1)
            {
                s1+=c1;
                e1+=c2;
            }
            else if(Len2==Len1)
            {
                s1+=c3;
                e1+=c4;
            }
            Tag=(Ops[r].Tag==e_ChunkTag_Equal)?e_ChunkTag_Replace:
                    e_ChunkTag_Conflict;
            MC.C[0]=DiffChunk(Tag,s1,e1,l0+c1,l0+c2);
            MC.C[1]=DiffChunk(Tag,s1,e1,l2+c3,l2+c4);
            Out.push_back(MC);
        }
        return;
    }

    /* Some tricks to resolve even more conflicts automatically.
       Unfortunately the resulting chunks cannot be used to highlight
       changes but they are good enough to merge the resulting file */
    ChunkType=Using[0].front().Tag;
    TypeOK=true;
    for(u=0;u<2 && TypeOK;u++)
    {
        for(c=0;c<Using[u].size();c++)
        {
            if(Using[u][c].Tag!=ChunkType)
            {
                TypeOK=false;
                break;
            }
        }
    }
    if(!TypeOK || ChunkType!=e_ChunkTag_Delete)
    {
        MC.C[0]=DiffChunk(e_ChunkTag_Conflict,l1,h1,l0,h0);
        MC.C[1]=DiffChunk(e_ChunkTag_Conflict,l1,h1,l2,h2);
        Out.push_back(MC);
        return;
    }

    /* delete + delete -> split into delete/conflict */
    UseQ[0].assign(Using[0].begin(),Using[0].end());
    UseQ[1].assign(Using[1].begin(),Using[1].end());
    i0=0;
    i1=0;
    End0=0;
    End1=0;
    for(;;)
    {
        if(!Seq0.Valid)
        {
            if(UseQ[0].empty())
                break;
            Seq0=UseQ[0].front();
            UseQ[0].pop_front();
            i0=Seq0.StartA;
            End0=Seq0.EndB;
        }
        if(!Seq1.Valid)
        {
            if(UseQ[1].empty())
                break;
            Seq1=UseQ[1].front();
            UseQ[1].pop_front();
            i1=Seq1.StartA;
            End1=Seq1.EndB;
        }
        HighStart=std::max(i0,i1);
        if(i0!=i1)
        {
            MC.C[0]=DiffChunk(e_ChunkTag_Conflict,i0-HighStart+i1,HighStart,
                    Seq0.StartB-HighStart+i1,Seq0.StartB);
            MC.C[1]=DiffChunk(e_ChunkTag_Conflict,i1-HighStart+i0,HighStart,
                    Seq1.StartB-HighStart+i0,Seq1.StartB);
            Out.push_back(MC);
        }
        LowEnd=std::min(Seq0.EndA,Seq1.EndA);
        if(HighStart!=LowEnd)
        {
            MC.C[0]=DiffChunk(e_ChunkTag_Delete,HighStart,LowEnd,Seq0.StartB,
                    Seq0.EndB);
            MC.C[1]=DiffChunk(e_ChunkTag_Delete,HighStart,LowEnd,Seq1.StartB,
                    Seq1.EndB);
            Out.push_back(MC);
        }
        i0=LowEnd;
        i1=LowEnd;
        if(LowEnd==Seq0.EndA)
            Seq0=DiffChunk();
        if(LowEnd==Seq1.EndA)
            Seq1=DiffChunk();
    }

    if(Seq0.Valid)
    {
        MC.C[0]=DiffChunk(e_ChunkTag_Conflict,i0,Seq0.EndA,Seq0.StartB,
                Seq0.EndB);
        MC.C[1]=DiffChunk(e_ChunkTag_Conflict,i0,Seq0.EndA,End1,
                End1+Seq0.EndA-i0);
        Out.push_back(MC);
    }
    else if(Seq1.Valid)
    {
        MC.C[0]=DiffChunk(e_ChunkTag_Conflict,i1,Seq1.EndA,End0,
                End0+Seq1.EndA-i1);
        MC.C[1]=DiffChunk(e_ChunkTag_Conflict,i1,Seq1.EndA,Seq1.StartB,
                Seq1.EndB);
        Out.push_back(MC);
    }
}

/*******************************************************************************
 * NAME:
 *    Differ::MergeDiffs
 *
 * SYNOPSIS:
 *    void Differ::MergeDiffs(std::vector<MergedChunk> &Out,
 *          DiffLineSource **Texts);
 *
 * PARAMETERS:
 *    Out [O] -- The merged chunk list
 *    Texts [I] -- The texts being compared
 *
 * FUNCTION:
 *    Joins the middle/left and middle/right differences into one list of
 *    paired chunks, finding the conflicts as it goes.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    Differ::DoAutoMerge()
 ******************************************************************************/
void Differ::MergeDiffs(std::vector<MergedChunk> &Out,DiffLineSource **Texts)
{
    std::deque<DiffChunk> Seq[2];
    std::vector<DiffChunk> Using[2];
    DiffChunk HighDiff;
    DiffChunk OtherDiff;
    MergedChunk MC;
    int HighSeq;
    int OtherSeq;
    int HighMark;
    int Tmp;

    Seq[0].assign(Diffs[0].begin(),Diffs[0].end());
    Seq[1].assign(Diffs[1].begin(),Diffs[1].end());
    while(!Seq[0].empty() || !Seq[1].empty())
    {
        if(Seq[0].empty())
        {
            HighSeq=1;
        }
        else if(Seq[1].empty())
        {
            HighSeq=0;
        }
        else
        {
            HighSeq=(Seq[0].front().StartA>Seq[1].front().StartA)?1:0;
            if(Seq[0].front().StartA==Seq[1].front().StartA)
            {
                if(Seq[0].front().Tag==e_ChunkTag_Insert)
                    HighSeq=0;
                else if(Seq[1].front().Tag==e_ChunkTag_Insert)
                    HighSeq=1;
            }
        }

        HighDiff=Seq[HighSeq].front();
        Seq[HighSeq].pop_front();
        HighMark=HighDiff.EndA;
        OtherSeq=(HighSeq==1)?0:1;

        Using[0].clear();
        Using[1].clear();
        Using[HighSeq].push_back(HighDiff);

        while(!Seq[OtherSeq].empty())
        {
            OtherDiff=Seq[OtherSeq].front();
            if(HighMark<OtherDiff.StartA)
                break;
            if(HighMark==OtherDiff.StartA &&
                    !(HighDiff.Tag==e_ChunkTag_Insert &&
                    OtherDiff.Tag==e_ChunkTag_Insert))
            {
                break;
            }

            Using[OtherSeq].push_back(OtherDiff);
            Seq[OtherSeq].pop_front();

            if(HighMark<OtherDiff.EndA)
            {
                Tmp=HighSeq;
                HighSeq=OtherSeq;
                OtherSeq=Tmp;
                HighMark=OtherDiff.EndA;
            }
        }

        if(Using[0].empty())
        {
            MC.C[0]=DiffChunk();
            MC.C[1]=Using[1][0];
            Out.push_back(MC);
        }
        else if(Using[1].empty())
        {
            MC.C[0]=Using[0][0];
            MC.C[1]=DiffChunk();
            Out.push_back(MC);
        }
        else
        {
            DoAutoMerge(Using,Texts,Out);
        }
    }
}

/*******************************************************************************
 * NAME:
 *    ConsumeBlankLines
 *
 * SYNOPSIS:
 *    static DiffChunk ConsumeBlankLines(const DiffChunk &Chunk,
 *          DiffLineSource **Texts,int Pane1,int Pane2);
 *
 * PARAMETERS:
 *    Chunk [I] -- The chunk to trim
 *    Texts [I] -- The texts being compared
 *    Pane1 [I] -- The text for the A side of the chunk
 *    Pane2 [I] -- The text for the B side of the chunk
 *
 * FUNCTION:
 *    Trims blank lines from the start and end of both sides of a chunk.
 *
 * RETURNS:
 *    The trimmed chunk, or an invalid chunk if it was all blank lines.
 *
 * SEE ALSO:
 *    FindBlankLines()
 ******************************************************************************/
static DiffChunk ConsumeBlankLines(const DiffChunk &Chunk,
        DiffLineSource **Texts,int Pane1,int Pane2)
{
    e_ChunkTagType Tag;
    int c1,c2,c3,c4;

    if(!Chunk.Valid)
        return DiffChunk();

    Tag=Chunk.Tag;
    c1=Chunk.StartA;
    c2=Chunk.EndA;
    FindBlankLines(Texts[Pane1],c1,c2);
    c3=Chunk.StartB;
    c4=Chunk.EndB;
    FindBlankLines(Texts[Pane2],c3,c4);

    if(c1==c2 && c3==c4)
        return DiffChunk();
    if(c1==c2 && Tag==e_ChunkTag_Replace)
        Tag=e_ChunkTag_Insert;
    else if(c3==c4 && Tag==e_ChunkTag_Replace)
        Tag=e_ChunkTag_Delete;
    return DiffChunk(Tag,c1,c2,c3,c4);
}

/*******************************************************************************
 * NAME:
 *    FindBlankLines
 *
 * SYNOPSIS:
 *    static void FindBlankLines(DiffLineSource *Txt,int &Lo,int &Hi);
 *
 * PARAMETERS:
 *    Txt [I] -- The text to look at
 *    Lo [I/O] -- The first line of the range.  Moved past blank lines.
 *    Hi [I/O] -- One past the last line.  Moved back past blank lines.
 *
 * FUNCTION:
 *    Shrinks a range of lines to remove leading and trailing blank lines.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    ConsumeBlankLines()
 ******************************************************************************/
static void FindBlankLines(DiffLineSource *Txt,int &Lo,int &Hi)
{
    int Count;

    Count=Txt->LineCount();
    while(Lo<Hi && Lo<Count && Txt->Line(Lo).empty())
        Lo++;
    while(Lo<Hi && Hi-1<Count && Txt->Line(Hi-1).empty())
        Hi--;
}

/*******************************************************************************
 * NAME:
 *    AssignRange
 *
 * SYNOPSIS:
 *    static void AssignRange(std::vector<ChunkLocation> &List,int Start,
 *          int End,const ChunkLocation &Value);
 *
 * PARAMETERS:
 *    List [I/O] -- The list to change
 *    Start [I] -- The first index
 *    End [I] -- One past the last index
 *    Value [I] -- The value to store
 *
 * FUNCTION:
 *    Does the same as the Python "List[Start:End]=[Value]*(End-Start)",
 *    including growing the list if needed.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    Differ::UpdateLineCache()
 ******************************************************************************/
static void AssignRange(std::vector<ChunkLocation> &List,int Start,int End,
        const ChunkLocation &Value)
{
    int Count;
    int S;
    int E;

    Count=End-Start;
    if(Count<0)
        Count=0;
    S=std::min(std::max(Start,0),(int)List.size());
    E=std::min(std::max(End,S),(int)List.size());
    List.erase(List.begin()+S,List.begin()+E);
    List.insert(List.begin()+S,Count,Value);
}

/*******************************************************************************
 * NAME:
 *    MakeLoc
 *
 * SYNOPSIS:
 *    static ChunkLocation MakeLoc(int Cur,int Prev,int Next);
 *
 * PARAMETERS:
 *    Cur [I] -- The current chunk
 *    Prev [I] -- The previous chunk
 *    Next [I] -- The next chunk
 *
 * FUNCTION:
 *    Fills in a ChunkLocation.
 *
 * RETURNS:
 *    The filled in location.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static ChunkLocation MakeLoc(int Cur,int Prev,int Next)
{
    ChunkLocation Ret;

    Ret.Cur=Cur;
    Ret.Prev=Prev;
    Ret.Next=Next;
    return Ret;
}
