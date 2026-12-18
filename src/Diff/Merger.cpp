/*******************************************************************************
 * FILENAME:
 *    Merger.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file builds merged text out of the chunks found by a Differ.  It
 *    is a port of Meld's merge.Merger class.
 *
 * COPYRIGHT:
 *    Copyright 2026 by Paul Hutchinson
 *    Derived from Meld, Copyright (C) 2009-2010 Piotr Piastucki.
 *
 *    This program is free software; you can redistribute it and/or modify
 *    it under the terms of the GNU General Public License as published by
 *    the Free Software Foundation; either version 2 of the License, or (at
 *    your option) any later version.
 *
 ******************************************************************************/

/*** HEADER FILES TO INCLUDE  ***/
#include "Diff/Merger.h"
#include <algorithm>

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    Merger::Merger
 *
 * SYNOPSIS:
 *    Merger::Merger(Differ *UseDiffer,DiffLineSource **UseTexts);
 *
 * PARAMETERS:
 *    UseDiffer [I] -- The differ that has the chunks to merge
 *    UseTexts [I] -- The (unfiltered) texts to take lines from.  This is
 *                    an array of 3 (the 3rd may be NULL for 2 way).
 *
 * FUNCTION:
 *    Makes a merger.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    Merger::Merge3Files(), Merger::Merge2Files()
 ******************************************************************************/
Merger::Merger(Differ *UseDiffer,DiffLineSource **UseTexts)
{
    int r;

    TheDiffer=UseDiffer;
    for(r=0;r<DIFFER_MAX_SEQ;r++)
        Texts[r]=UseTexts[r];
}

/*******************************************************************************
 * NAME:
 *    Merger::ApplyChange
 *
 * SYNOPSIS:
 *    int Merger::ApplyChange(DiffLineSource *Text,const DiffChunk &Change,
 *          std::vector<std::string> &MergedText);
 *
 * PARAMETERS:
 *    Text [I] -- The text to take the new lines from (the B side)
 *    Change [I] -- The change to apply
 *    MergedText [I/O] -- The output lines
 *
 * FUNCTION:
 *    Applies one change to the merged output.
 *
 * RETURNS:
 *    The number of lines of the A side the change consumed.
 *
 * SEE ALSO:
 *    Merger::Merge3Files()
 ******************************************************************************/
int Merger::ApplyChange(DiffLineSource *Text,const DiffChunk &Change,
        std::vector<std::string> &MergedText)
{
    int i;

    if(Change.Tag==e_ChunkTag_Insert)
    {
        for(i=Change.StartB;i<Change.EndB && i<Text->LineCount();i++)
            MergedText.push_back(Text->Line(i));
        return 0;
    }
    else if(Change.Tag==e_ChunkTag_Replace)
    {
        for(i=Change.StartB;i<Change.EndB && i<Text->LineCount();i++)
            MergedText.push_back(Text->Line(i));
        return Change.EndA-Change.StartA;
    }
    return Change.EndA-Change.StartA;
}

/*******************************************************************************
 * NAME:
 *    Merger::Merge3Files
 *
 * SYNOPSIS:
 *    std::string Merger::Merge3Files(bool MarkConflicts);
 *
 * PARAMETERS:
 *    MarkConflicts [I] -- true = add the (??) marker to conflicting lines,
 *                         false = leave the middle text alone where there
 *                         are conflicts.
 *
 * FUNCTION:
 *    Merges the changes from the left and right texts into the middle
 *    text.  'Unresolved' is filled with the conflicting lines.
 *
 * RETURNS:
 *    The merged text with lines joined by "\n".
 *
 * SEE ALSO:
 *    Merger::Merge2Files()
 ******************************************************************************/
std::string Merger::Merge3Files(bool MarkConflicts)
{
    const std::vector<MergedChunk> &Changes=TheDiffer->AllChanges();
    std::vector<std::string> MergedText;
    unsigned int r;
    int LastLine;
    int MergedLine;
    int LowMark;
    int HighMark;
    int i;
    int BaseLen;

    Unresolved.clear();
    LastLine=0;
    MergedLine=0;
    BaseLen=Texts[1]->LineCount();
    for(r=0;r<Changes.size();r++)
    {
        const MergedChunk &C=Changes[r];
        LowMark=LastLine;
        if(C.C[0].Valid)
            LowMark=C.C[0].StartA;
        if(C.C[1].Valid)
            LowMark=std::max(LowMark,C.C[1].StartA);
        for(i=LastLine;i<LowMark && i<BaseLen;i++)
            MergedText.push_back(Texts[1]->Line(i));
        MergedLine+=LowMark-LastLine;
        LastLine=LowMark;
        if(C.C[0].Valid && C.C[1].Valid && C.C[0].Tag==e_ChunkTag_Conflict)
        {
            HighMark=std::max(C.C[0].EndA,C.C[1].EndA);
            if(MarkConflicts)
            {
                if(LowMark<HighMark)
                {
                    for(i=LowMark;i<HighMark;i++)
                    {
                        MergedText.push_back(std::string(
                                MERGER_CONFLICT_MARKER)+
                                (i<BaseLen?Texts[1]->Line(i):""));
                        Unresolved.push_back(MergedLine);
                        MergedLine++;
                    }
                }
                else
                {
                    MergedText.push_back(MERGER_CONFLICT_MARKER);
                    Unresolved.push_back(MergedLine);
                    MergedLine++;
                }
                LastLine=HighMark;
            }
        }
        else if(C.C[0].Valid)
        {
            LastLine+=ApplyChange(Texts[0],C.C[0],MergedText);
            MergedLine+=C.C[0].EndB-C.C[0].StartB;
        }
        else
        {
            LastLine+=ApplyChange(Texts[2],C.C[1],MergedText);
            MergedLine+=C.C[1].EndB-C.C[1].StartB;
        }
    }
    for(i=LastLine;i<BaseLen;i++)
        MergedText.push_back(Texts[1]->Line(i));

    return JoinLines(MergedText,"\n");
}

/*******************************************************************************
 * NAME:
 *    Merger::Merge2Files
 *
 * SYNOPSIS:
 *    std::string Merger::Merge2Files(int FromIndex,int ToIndex);
 *
 * PARAMETERS:
 *    FromIndex [I] -- The text to take the changes from
 *    ToIndex [I] -- The text to apply the changes to
 *
 * FUNCTION:
 *    Applies all the non-conflicting changes from one text to another.
 *
 * RETURNS:
 *    The new text for 'ToIndex' with lines joined by "\n".
 *
 * SEE ALSO:
 *    Merger::Merge3Files()
 ******************************************************************************/
std::string Merger::Merge2Files(int FromIndex,int ToIndex)
{
    std::vector<DiffChunk> Changes;
    std::vector<std::string> MergedText;
    unsigned int r;
    int LastLine;
    int LowMark;
    int i;
    int BaseLen;

    Unresolved.clear();
    LastLine=0;
    BaseLen=Texts[ToIndex]->LineCount();
    Changes=TheDiffer->PairChanges(ToIndex,FromIndex);
    for(r=0;r<Changes.size();r++)
    {
        if(Changes[r].Tag==e_ChunkTag_Conflict)
            LowMark=Changes[r].EndA;
        else
            LowMark=Changes[r].StartA;
        for(i=LastLine;i<LowMark && i<BaseLen;i++)
            MergedText.push_back(Texts[ToIndex]->Line(i));
        LastLine=LowMark;
        if(Changes[r].Tag!=e_ChunkTag_Conflict)
            LastLine+=ApplyChange(Texts[FromIndex],Changes[r],MergedText);
    }
    for(i=LastLine;i<BaseLen;i++)
        MergedText.push_back(Texts[ToIndex]->Line(i));

    return JoinLines(MergedText,"\n");
}

/*******************************************************************************
 * NAME:
 *    AutoMerge3Files
 *
 * SYNOPSIS:
 *    std::string AutoMerge3Files(DiffLineSource **FilteredTexts,
 *          DiffLineSource **Texts,std::vector<int> &Unresolved);
 *
 * PARAMETERS:
 *    FilteredTexts [I] -- The 3 texts to compare (with filters applied)
 *    Texts [I] -- The 3 unfiltered texts to build the merge from
 *    Unresolved [O] -- The lines in the merged text that conflicted
 *
 * FUNCTION:
 *    Does an automatic 3 way merge (used for the --auto-merge option).
 *    The changes from the left and right are merged into the middle text,
 *    resolving as many conflicts as possible.
 *
 * RETURNS:
 *    The merged text with lines joined by "\n".
 *
 * SEE ALSO:
 *    Merger::Merge3Files()
 ******************************************************************************/
std::string AutoMerge3Files(DiffLineSource **FilteredTexts,
        DiffLineSource **Texts,std::vector<int> &Unresolved)
{
    Differ TmpDiffer;
    std::string Ret;

    TmpDiffer.AutoMerge=true;
    TmpDiffer.SetSequences(FilteredTexts,3);
    Merger M(&TmpDiffer,Texts);
    Ret=M.Merge3Files(true);
    Unresolved=M.Unresolved;
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    JoinLines
 *
 * SYNOPSIS:
 *    std::string JoinLines(const std::vector<std::string> &Lines,
 *          const char *Sep);
 *
 * PARAMETERS:
 *    Lines [I] -- The lines to join
 *    Sep [I] -- What to put between each line
 *
 * FUNCTION:
 *    Joins a list of lines together.
 *
 * RETURNS:
 *    The joined text.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
std::string JoinLines(const std::vector<std::string> &Lines,const char *Sep)
{
    std::string Ret;
    unsigned int r;

    for(r=0;r<Lines.size();r++)
    {
        if(r>0)
            Ret+=Sep;
        Ret+=Lines[r];
    }
    return Ret;
}
