/*******************************************************************************
 * FILENAME:
 *    Myers.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the API for the Myers O(NP) sequence matcher.  It
 *    compares two sequences of integers (line ids or characters) and
 *    returns the list of differences between them.
 *
 * COPYRIGHT:
 *    Copyright 2026 by Paul Hutchinson
 *    Derived from Meld, Copyright (C) 2009-2013 Piotr Piastucki,
 *    2012-2013 Kai Willadsen.
 *
 *    This program is free software; you can redistribute it and/or modify
 *    it under the terms of the GNU General Public License as published by
 *    the Free Software Foundation; either version 2 of the License, or (at
 *    your option) any later version.
 *
 ******************************************************************************/
#ifndef __MYERS_H_
#define __MYERS_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "Diff/DiffChunk.h"
#include <stdint.h>
#include <utility>
#include <vector>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
typedef enum
{
    e_MyersMode_Line=0,     // Discard lines that don't appear in other seq
    e_MyersMode_Inline,     // Discard chars not part of a matching 3-mer
    e_MyersModeMAX
} e_MyersModeType;

/* A run of matching items: A[A..A+Len] == B[B..B+Len] */
struct MatchBlock
{
    int A;
    int B;
    int Len;
};

typedef std::vector<int32_t> t_MyersSeq;
typedef std::vector<std::pair<int,int> > t_SyncPointList;

/***  CLASS DEFINITIONS                ***/
class MyersMatcher
{
    public:
        MyersMatcher(const t_MyersSeq &SeqA,const t_MyersSeq &SeqB,
                e_MyersModeType Mode=e_MyersMode_Line);
        void SetSyncPoints(const t_SyncPointList &Points);
        const std::vector<MatchBlock> &GetMatchingBlocks(void);
        std::vector<DiffChunk> GetOpcodes(void);
        std::vector<DiffChunk> GetDifferenceOpcodes(void);

    private:
        struct SnakeNode
        {
            int Prev;
            int X;
            int Y;
            int Snake;
        };

        t_MyersSeq A;
        t_MyersSeq B;
        e_MyersModeType Mode;
        t_SyncPointList SyncPoints;
        bool Done;
        std::vector<MatchBlock> MatchingBlocks;
        std::vector<std::vector<MatchBlock> > SplitMatchingBlocks;
        std::vector<int> AIndex;
        std::vector<int> BIndex;
        int CommonPrefix;
        int CommonSuffix;
        bool LinesDiscarded;
        std::vector<SnakeNode> Nodes;

        void Run(void);
        void RunPlain(void);
        void RunSyncPoints(void);
        void Preprocess(t_MyersSeq &OutA,t_MyersSeq &OutB);
        void DiscardNonMatchingLines(t_MyersSeq &OutA,t_MyersSeq &OutB);
        void DiscardNonMatchingKmers(t_MyersSeq &OutA,t_MyersSeq &OutB);
        void BuildMatchingBlocks(int LastSnake);
        void Postprocess(void);
        int AddNode(int Prev,int X,int Y,int Snake);
};

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
std::vector<DiffChunk> OpcodesFromBlocks(const std::vector<MatchBlock> &Blocks);

#endif   /* end of "#ifndef __MYERS_H_" */
