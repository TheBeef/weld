/*******************************************************************************
 * FILENAME:
 *    Myers.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has an optimised implementation of the O(NP) sequence
 *    comparison algorithm described by Sun Wu, Udi Manber, Gene Myers and
 *    Webb Miller ("An O(NP) Sequence Comparison Algorithm", 1989).
 *
 *    It is a direct port of Meld's MyersSequenceMatcher,
 *    InlineMyersSequenceMatcher and SyncPointMyersSequenceMatcher.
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

/*** HEADER FILES TO INCLUDE  ***/
#include "Diff/Myers.h"
#include <algorithm>
#include <unordered_set>

/*** DEFINES                  ***/
/* The number of discarded lines before the discard optimisation is used */
#define DISCARD_WORTHWHILE      10

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/
static int FindCommonPrefix(const t_MyersSeq &A,const t_MyersSeq &B);
static int FindCommonSuffix(const t_MyersSeq &A,const t_MyersSeq &B);
static uint64_t MakeKmerKey(const t_MyersSeq &Seq,int Index);

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    MyersMatcher::MyersMatcher
 *
 * SYNOPSIS:
 *    MyersMatcher::MyersMatcher(const t_MyersSeq &SeqA,
 *          const t_MyersSeq &SeqB,e_MyersModeType Mode);
 *
 * PARAMETERS:
 *    SeqA [I] -- The first sequence ("A").  This is copied.
 *    SeqB [I] -- The second sequence ("B").  This is copied.
 *    Mode [I] -- What pre-processing optimisation to use.  Line mode is
 *                used for comparing lines, inline mode for comparing
 *                characters inside lines.
 *
 * FUNCTION:
 *    Makes a new matcher.  No work is done until the results are asked
 *    for.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    MyersMatcher::GetOpcodes()
 ******************************************************************************/
MyersMatcher::MyersMatcher(const t_MyersSeq &SeqA,const t_MyersSeq &SeqB,
        e_MyersModeType NewMode)
{
    A=SeqA;
    B=SeqB;
    Mode=NewMode;
    Done=false;
    CommonPrefix=0;
    CommonSuffix=0;
    LinesDiscarded=false;
}

/*******************************************************************************
 * NAME:
 *    MyersMatcher::SetSyncPoints
 *
 * SYNOPSIS:
 *    void MyersMatcher::SetSyncPoints(const t_SyncPointList &Points);
 *
 * PARAMETERS:
 *    Points [I] -- A list of (line in A, line in B) pairs that the user
 *                  has said must line up.  These must be in increasing
 *                  order.
 *
 * FUNCTION:
 *    Sets synchronization points.  Each section between sync points is
 *    compared on its own.  This must be called before any results are
 *    asked for.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void MyersMatcher::SetSyncPoints(const t_SyncPointList &Points)
{
    SyncPoints=Points;
}

/*******************************************************************************
 * NAME:
 *    MyersMatcher::GetMatchingBlocks
 *
 * SYNOPSIS:
 *    const std::vector<MatchBlock> &MyersMatcher::GetMatchingBlocks(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets the list of blocks that match between the two sequences.  The
 *    list always ends with a zero length sentinel block at
 *    (len(A),len(B)).
 *
 * RETURNS:
 *    A reference to the list of matching blocks.
 *
 * SEE ALSO:
 *    MyersMatcher::GetOpcodes()
 ******************************************************************************/
const std::vector<MatchBlock> &MyersMatcher::GetMatchingBlocks(void)
{
    if(!Done)
        Run();
    return MatchingBlocks;
}

/*******************************************************************************
 * NAME:
 *    MyersMatcher::GetOpcodes
 *
 * SYNOPSIS:
 *    std::vector<DiffChunk> MyersMatcher::GetOpcodes(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets the list of operations needed to turn sequence A into sequence
 *    B.  This includes the 'equal' operations.
 *
 * RETURNS:
 *    The list of chunks.
 *
 * SEE ALSO:
 *    MyersMatcher::GetDifferenceOpcodes()
 ******************************************************************************/
std::vector<DiffChunk> MyersMatcher::GetOpcodes(void)
{
    std::vector<MatchBlock> All;
    unsigned int r;

    if(!Done)
        Run();

    if(SplitMatchingBlocks.empty())
        return OpcodesFromBlocks(MatchingBlocks);

    /* With sync points we walk all the split block lists in order (the
       running positions carry across lists) */
    for(r=0;r<SplitMatchingBlocks.size();r++)
    {
        All.insert(All.end(),SplitMatchingBlocks[r].begin(),
                SplitMatchingBlocks[r].end());
    }
    return OpcodesFromBlocks(All);
}

/*******************************************************************************
 * NAME:
 *    MyersMatcher::GetDifferenceOpcodes
 *
 * SYNOPSIS:
 *    std::vector<DiffChunk> MyersMatcher::GetDifferenceOpcodes(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    The same as GetOpcodes() except the 'equal' chunks are removed.
 *
 * RETURNS:
 *    The list of chunks that are differences.
 *
 * SEE ALSO:
 *    MyersMatcher::GetOpcodes()
 ******************************************************************************/
std::vector<DiffChunk> MyersMatcher::GetDifferenceOpcodes(void)
{
    std::vector<DiffChunk> All;
    std::vector<DiffChunk> Ret;
    unsigned int r;

    All=GetOpcodes();
    for(r=0;r<All.size();r++)
        if(All[r].Tag!=e_ChunkTag_Equal)
            Ret.push_back(All[r]);
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    MyersMatcher::Run
 *
 * SYNOPSIS:
 *    void MyersMatcher::Run(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Does the comparison (with or without sync points).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    MyersMatcher::RunPlain(), MyersMatcher::RunSyncPoints()
 ******************************************************************************/
void MyersMatcher::Run(void)
{
    if(SyncPoints.empty())
        RunPlain();
    else
        RunSyncPoints();
    Done=true;
}

/*******************************************************************************
 * NAME:
 *    MyersMatcher::RunSyncPoints
 *
 * SYNOPSIS:
 *    void MyersMatcher::RunSyncPoints(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Splits the sequences at the sync points and compares each section on
 *    its own, joining the results.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    MyersMatcher::Run()
 ******************************************************************************/
void MyersMatcher::RunSyncPoints(void)
{
    struct Section
    {
        int AI;
        int BI;
        int AJ;
        int BJ;
    };
    std::vector<Section> Sections;
    Section Sec;
    int AI;
    int BI;
    unsigned int r;
    unsigned int b;
    std::vector<MatchBlock> Blocks;
    std::vector<MatchBlock> Local;
    MatchBlock MB;

    AI=0;
    BI=0;
    for(r=0;r<SyncPoints.size();r++)
    {
        Sec.AI=AI;
        Sec.BI=BI;
        Sec.AJ=std::min(std::max(SyncPoints[r].first,AI),(int)A.size());
        Sec.BJ=std::min(std::max(SyncPoints[r].second,BI),(int)B.size());
        Sections.push_back(Sec);
        AI=Sec.AJ;
        BI=Sec.BJ;
    }
    if(AI<(int)A.size() || BI<(int)B.size())
    {
        Sec.AI=AI;
        Sec.BI=BI;
        Sec.AJ=A.size();
        Sec.BJ=B.size();
        Sections.push_back(Sec);
    }

    SplitMatchingBlocks.clear();
    MatchingBlocks.clear();
    for(r=0;r<Sections.size();r++)
    {
        t_MyersSeq SubA(A.begin()+Sections[r].AI,A.begin()+Sections[r].AJ);
        t_MyersSeq SubB(B.begin()+Sections[r].BI,B.begin()+Sections[r].BJ);
        MyersMatcher Sub(SubA,SubB,e_MyersMode_Line);

        Blocks=Sub.GetMatchingBlocks();
        Local.clear();
        for(b=0;b+1<Blocks.size();b++)
        {
            MB.A=Sections[r].AI+Blocks[b].A;
            MB.B=Sections[r].BI+Blocks[b].B;
            MB.Len=Blocks[b].Len;
            Local.push_back(MB);
        }
        MatchingBlocks.insert(MatchingBlocks.end(),Local.begin(),Local.end());
        MB.A=Sections[r].AJ;
        MB.B=Sections[r].BJ;
        MB.Len=0;
        Local.push_back(MB);
        SplitMatchingBlocks.push_back(Local);
    }
    MB.A=A.size();
    MB.B=B.size();
    MB.Len=0;
    MatchingBlocks.push_back(MB);
}

/*******************************************************************************
 * NAME:
 *    MyersMatcher::Preprocess
 *
 * SYNOPSIS:
 *    void MyersMatcher::Preprocess(t_MyersSeq &OutA,t_MyersSeq &OutB);
 *
 * PARAMETERS:
 *    OutA [O] -- The reduced A sequence
 *    OutB [O] -- The reduced B sequence
 *
 * FUNCTION:
 *    Does the pre-processing optimisations: removes the common prefix and
 *    suffix, and then removes items that can not match anything in the
 *    other sequence.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    MyersMatcher::BuildMatchingBlocks()
 ******************************************************************************/
void MyersMatcher::Preprocess(t_MyersSeq &OutA,t_MyersSeq &OutB)
{
    CommonPrefix=0;
    CommonSuffix=0;
    OutA=A;
    OutB=B;

    CommonPrefix=FindCommonPrefix(OutA,OutB);
    if(CommonPrefix>0)
    {
        OutA.erase(OutA.begin(),OutA.begin()+CommonPrefix);
        OutB.erase(OutB.begin(),OutB.begin()+CommonPrefix);
    }
    if(!OutA.empty() && !OutB.empty())
    {
        CommonSuffix=FindCommonSuffix(OutA,OutB);
        if(CommonSuffix>0)
        {
            OutA.resize(OutA.size()-CommonSuffix);
            OutB.resize(OutB.size()-CommonSuffix);
        }
    }

    if(Mode==e_MyersMode_Inline)
        DiscardNonMatchingKmers(OutA,OutB);
    else
        DiscardNonMatchingLines(OutA,OutB);
}

/*******************************************************************************
 * NAME:
 *    MyersMatcher::DiscardNonMatchingLines
 *
 * SYNOPSIS:
 *    void MyersMatcher::DiscardNonMatchingLines(t_MyersSeq &OutA,
 *          t_MyersSeq &OutB);
 *
 * PARAMETERS:
 *    OutA [I/O] -- The A sequence to reduce
 *    OutB [I/O] -- The B sequence to reduce
 *
 * FUNCTION:
 *    Removes the items in each sequence that don't appear anywhere in the
 *    other sequence.  The index of the kept items is remembered so the
 *    results can be mapped back.  The reduction is only used if it removes
 *    enough items to be worth while.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    MyersMatcher::DiscardNonMatchingKmers()
 ******************************************************************************/
void MyersMatcher::DiscardNonMatchingLines(t_MyersSeq &OutA,t_MyersSeq &OutB)
{
    std::unordered_set<int32_t> SetA;
    std::unordered_set<int32_t> SetB;
    t_MyersSeq IndexedA;
    t_MyersSeq IndexedB;
    unsigned int r;

    AIndex.clear();
    BIndex.clear();
    if(OutA.empty() || OutB.empty())
        return;

    SetA.insert(OutA.begin(),OutA.end());
    SetB.insert(OutB.begin(),OutB.end());

    for(r=0;r<OutB.size();r++)
    {
        if(SetA.count(OutB[r]))
        {
            IndexedB.push_back(OutB[r]);
            BIndex.push_back(r);
        }
    }
    for(r=0;r<OutA.size();r++)
    {
        if(SetB.count(OutA[r]))
        {
            IndexedA.push_back(OutA[r]);
            AIndex.push_back(r);
        }
    }

    LinesDiscarded=(OutB.size()-IndexedB.size()>DISCARD_WORTHWHILE ||
            OutA.size()-IndexedA.size()>DISCARD_WORTHWHILE);
    if(LinesDiscarded)
    {
        OutA=IndexedA;
        OutB=IndexedB;
    }
}

/*******************************************************************************
 * NAME:
 *    MyersMatcher::DiscardNonMatchingKmers
 *
 * SYNOPSIS:
 *    void MyersMatcher::DiscardNonMatchingKmers(t_MyersSeq &OutA,
 *          t_MyersSeq &OutB);
 *
 * PARAMETERS:
 *    OutA [I/O] -- The A sequence to reduce
 *    OutB [I/O] -- The B sequence to reduce
 *
 * FUNCTION:
 *    The inline (character) version of DiscardNonMatchingLines().  An item
 *    is kept only if it is part of a 3 item run that also appears in the
 *    other sequence.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    MyersMatcher::DiscardNonMatchingLines()
 ******************************************************************************/
void MyersMatcher::DiscardNonMatchingKmers(t_MyersSeq &OutA,t_MyersSeq &OutB)
{
    t_MyersSeq IndexedA;
    t_MyersSeq IndexedB;
    int Pass;
    int i;
    int j;
    int NextPossMatch;

    AIndex.clear();
    BIndex.clear();
    if(OutA.size()<=2 && OutB.size()<=2)
        return;

    for(Pass=0;Pass<2;Pass++)
    {
        /* Pass 0 indexes B against A, pass 1 indexes A against B */
        const t_MyersSeq &Src=(Pass==0?OutA:OutB);
        const t_MyersSeq &Dst=(Pass==0?OutB:OutA);
        t_MyersSeq &Matches=(Pass==0?IndexedB:IndexedA);
        std::vector<int> &Index=(Pass==0?BIndex:AIndex);
        std::unordered_set<uint64_t> Set;

        for(i=0;i+2<(int)Src.size();i++)
            Set.insert(MakeKmerKey(Src,i));

        NextPossMatch=0;
        for(i=2;i<(int)Dst.size();i++)
        {
            if(!Set.count(MakeKmerKey(Dst,i-2)))
                continue;
            /* Make sure we don't re-record matches from overlapping kmers */
            for(j=std::max(NextPossMatch,i-2);j<i+1;j++)
            {
                Matches.push_back(Dst[j]);
                Index.push_back(j);
            }
            NextPossMatch=i+1;
        }
    }

    LinesDiscarded=((int)OutB.size()-(int)IndexedB.size()>DISCARD_WORTHWHILE
            || (int)OutA.size()-(int)IndexedA.size()>DISCARD_WORTHWHILE);
    if(LinesDiscarded)
    {
        OutA=IndexedA;
        OutB=IndexedB;
    }
}

/*******************************************************************************
 * NAME:
 *    MyersMatcher::AddNode
 *
 * SYNOPSIS:
 *    int MyersMatcher::AddNode(int Prev,int X,int Y,int Snake);
 *
 * PARAMETERS:
 *    Prev [I] -- The index of the previous node (-1 for none)
 *    X [I] -- The start of the snake in A
 *    Y [I] -- The start of the snake in B
 *    Snake [I] -- The length of the snake
 *
 * FUNCTION:
 *    Adds a node to the linked list of snakes.
 *
 * RETURNS:
 *    The index of the new node.
 *
 * SEE ALSO:
 *    MyersMatcher::RunPlain()
 ******************************************************************************/
int MyersMatcher::AddNode(int Prev,int X,int Y,int Snake)
{
    SnakeNode Node;

    Node.Prev=Prev;
    Node.X=X;
    Node.Y=Y;
    Node.Snake=Snake;
    Nodes.push_back(Node);
    return Nodes.size()-1;
}

/*******************************************************************************
 * NAME:
 *    MyersMatcher::RunPlain
 *
 * SYNOPSIS:
 *    void MyersMatcher::RunPlain(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Runs the O(NP) algorithm on the whole of the two sequences.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    MyersMatcher::Run()
 ******************************************************************************/
void MyersMatcher::RunPlain(void)
{
    t_MyersSeq a;
    t_MyersSeq b;
    int m;
    int n;
    int Middle;
    int LastSnake;
    int Delta;
    int DMin;
    int DMax;
    int Size;
    int p;
    int km;
    int yv;
    int yh;
    int y;
    int x;
    int Node;
    int Snake;
    std::vector<std::pair<int,int> > fp;

    Nodes.clear();
    Preprocess(a,b);
    m=a.size();
    n=b.size();
    Middle=m+1;
    LastSnake=-1;
    Delta=n-m+Middle;
    DMin=std::min(Middle,Delta);
    DMax=std::max(Middle,Delta);

    /* The Python version allows negative indexes (which wrap around), so
       we do the same to make sure we give the same results */
    auto FP=[&fp,&Size](int Index) -> std::pair<int,int> &
    {
        if(Index<0)
            Index+=Size;
        return fp[Index];
    };

    if(n>0 && m>0)
    {
        Size=n+m+2;
        fp.assign(Size,std::make_pair(-1,-1));
        p=-1;
        for(;;)
        {
            p++;

            /* Move along vertical edge */
            yv=-1;
            Node=-1;
            for(km=DMin-p;km<Delta;km++)
            {
                std::pair<int,int> &t=FP(km+1);
                if(yv<t.first)
                {
                    yv=t.first;
                    Node=t.second;
                }
                else
                {
                    yv++;
                }
                x=yv-km+Middle;
                if(x<m && yv<n && a[x]==b[yv])
                {
                    Snake=x;
                    x++;
                    yv++;
                    while(x<m && yv<n && a[x]==b[yv])
                    {
                        x++;
                        yv++;
                    }
                    Snake=x-Snake;
                    Node=AddNode(Node,x-Snake,yv-Snake,Snake);
                }
                FP(km)=std::make_pair(yv,Node);
            }

            /* Move along horizontal edge */
            yh=-1;
            Node=-1;
            for(km=DMax+p;km>Delta;km--)
            {
                std::pair<int,int> &t=FP(km-1);
                if(yh<=t.first)
                {
                    yh=t.first;
                    Node=t.second;
                    yh++;
                }
                x=yh-km+Middle;
                if(x<m && yh<n && a[x]==b[yh])
                {
                    Snake=x;
                    x++;
                    yh++;
                    while(x<m && yh<n && a[x]==b[yh])
                    {
                        x++;
                        yh++;
                    }
                    Snake=x-Snake;
                    Node=AddNode(Node,x-Snake,yh-Snake,Snake);
                }
                FP(km)=std::make_pair(yh,Node);
            }

            /* Point on the diagonal that leads to the sink */
            if(yv<yh)
            {
                y=FP(Delta+1).first;
                Node=FP(Delta+1).second;
            }
            else
            {
                y=FP(Delta-1).first;
                Node=FP(Delta-1).second;
                y++;
            }
            x=y-Delta+Middle;
            if(x<m && y<n && a[x]==b[y])
            {
                Snake=x;
                x++;
                y++;
                while(x<m && y<n && a[x]==b[y])
                {
                    x++;
                    y++;
                }
                Snake=x-Snake;
                Node=AddNode(Node,x-Snake,y-Snake,Snake);
            }
            FP(Delta)=std::make_pair(y,Node);
            if(y>=n)
            {
                LastSnake=Node;
                break;
            }
        }
    }
    BuildMatchingBlocks(LastSnake);
    Postprocess();
    Nodes.clear();
}

/*******************************************************************************
 * NAME:
 *    MyersMatcher::BuildMatchingBlocks
 *
 * SYNOPSIS:
 *    void MyersMatcher::BuildMatchingBlocks(int LastSnake);
 *
 * PARAMETERS:
 *    LastSnake [I] -- The index of the last snake node (-1 for none)
 *
 * FUNCTION:
 *    Builds the list of matching blocks from the snakes, taking into
 *    account the common prefix / suffix and any discarded lines.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    MyersMatcher::Preprocess()
 ******************************************************************************/
void MyersMatcher::BuildMatchingBlocks(int LastSnake)
{
    std::vector<MatchBlock> Rev;     // Built in reverse order
    MatchBlock MB;
    int x;
    int y;
    int Snake;
    int XPrev;
    int YPrev;
    int XNext;
    int YNext;
    int NewSnake;
    int i;

    MatchingBlocks.clear();
    while(LastSnake>=0)
    {
        x=Nodes[LastSnake].X;
        y=Nodes[LastSnake].Y;
        Snake=Nodes[LastSnake].Snake;
        LastSnake=Nodes[LastSnake].Prev;
        if(LinesDiscarded)
        {
            /* Split snakes if needed because of discarded lines */
            x+=Snake-1;
            y+=Snake-1;
            XPrev=AIndex[x]+CommonPrefix;
            YPrev=BIndex[y]+CommonPrefix;
            if(Snake>1)
            {
                NewSnake=1;
                for(i=1;i<Snake;i++)
                {
                    x--;
                    y--;
                    XNext=AIndex[x]+CommonPrefix;
                    YNext=BIndex[y]+CommonPrefix;
                    if(XPrev-XNext!=1 || YPrev-YNext!=1)
                    {
                        MB.A=XPrev;
                        MB.B=YPrev;
                        MB.Len=NewSnake;
                        Rev.push_back(MB);
                        NewSnake=0;
                    }
                    XPrev=XNext;
                    YPrev=YNext;
                    NewSnake++;
                }
                MB.A=XPrev;
                MB.B=YPrev;
                MB.Len=NewSnake;
                Rev.push_back(MB);
            }
            else
            {
                MB.A=XPrev;
                MB.B=YPrev;
                MB.Len=Snake;
                Rev.push_back(MB);
            }
        }
        else
        {
            MB.A=x+CommonPrefix;
            MB.B=y+CommonPrefix;
            MB.Len=Snake;
            Rev.push_back(MB);
        }
    }
    if(CommonPrefix)
    {
        MB.A=0;
        MB.B=0;
        MB.Len=CommonPrefix;
        Rev.push_back(MB);
    }
    MatchingBlocks.assign(Rev.rbegin(),Rev.rend());
    if(CommonSuffix)
    {
        MB.A=A.size()-CommonSuffix;
        MB.B=B.size()-CommonSuffix;
        MB.Len=CommonSuffix;
        MatchingBlocks.push_back(MB);
    }
    MB.A=A.size();
    MB.B=B.size();
    MB.Len=0;
    MatchingBlocks.push_back(MB);

    AIndex.clear();
    BIndex.clear();
}

/*******************************************************************************
 * NAME:
 *    MyersMatcher::Postprocess
 *
 * SYNOPSIS:
 *    void MyersMatcher::Postprocess(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Cleans up the matching blocks to reduce 'chaff' and make the result
 *    more human readable.  Since the Myers diff is a greedy algorithm,
 *    scanning backwards can reveal smaller blocks that can be joined.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    MyersMatcher::BuildMatchingBlocks()
 ******************************************************************************/
void MyersMatcher::Postprocess(void)
{
    std::vector<MatchBlock> MB;
    MatchBlock Cur;
    MatchBlock Prev;
    int i;

    MB.push_back(MatchingBlocks.back());
    i=MatchingBlocks.size()-2;
    while(i>=0)
    {
        Cur=MatchingBlocks[i];
        i--;
        while(i>=0)
        {
            Prev=MatchingBlocks[i];
            if(Prev.B+Prev.Len==Cur.B || Prev.A+Prev.Len==Cur.A)
            {
                if(std::equal(A.begin()+(Cur.A-Prev.Len),A.begin()+Cur.A,
                        B.begin()+(Cur.B-Prev.Len)))
                {
                    Cur.B-=Prev.Len;
                    Cur.A-=Prev.Len;
                    Cur.Len+=Prev.Len;
                    i--;
                    continue;
                }
            }
            break;
        }
        MB.push_back(Cur);
    }
    MatchingBlocks.assign(MB.rbegin(),MB.rend());
}

/*******************************************************************************
 * NAME:
 *    OpcodesFromBlocks
 *
 * SYNOPSIS:
 *    std::vector<DiffChunk> OpcodesFromBlocks(
 *          const std::vector<MatchBlock> &Blocks);
 *
 * PARAMETERS:
 *    Blocks [I] -- The list of matching blocks (ending with a sentinel)
 *
 * FUNCTION:
 *    Converts a list of matching blocks into a list of operations (the
 *    same as Python's difflib.SequenceMatcher.get_opcodes()).
 *
 * RETURNS:
 *    The list of chunks, including 'equal' chunks.
 *
 * SEE ALSO:
 *    MyersMatcher::GetOpcodes()
 ******************************************************************************/
std::vector<DiffChunk> OpcodesFromBlocks(const std::vector<MatchBlock> &Blocks)
{
    std::vector<DiffChunk> Ret;
    unsigned int r;
    int i;
    int j;
    int ai;
    int bj;
    int Size;

    i=0;
    j=0;
    for(r=0;r<Blocks.size();r++)
    {
        ai=Blocks[r].A;
        bj=Blocks[r].B;
        Size=Blocks[r].Len;
        if(i<ai && j<bj)
            Ret.push_back(DiffChunk(e_ChunkTag_Replace,i,ai,j,bj));
        else if(i<ai)
            Ret.push_back(DiffChunk(e_ChunkTag_Delete,i,ai,j,bj));
        else if(j<bj)
            Ret.push_back(DiffChunk(e_ChunkTag_Insert,i,ai,j,bj));
        i=ai+Size;
        j=bj+Size;
        /* The list of matching blocks is terminated by a sentinel with
           size 0 */
        if(Size)
            Ret.push_back(DiffChunk(e_ChunkTag_Equal,ai,i,bj,j));
    }
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    FindCommonPrefix
 *
 * SYNOPSIS:
 *    static int FindCommonPrefix(const t_MyersSeq &A,const t_MyersSeq &B);
 *
 * PARAMETERS:
 *    A [I] -- The first sequence
 *    B [I] -- The second sequence
 *
 * FUNCTION:
 *    Finds how many items at the start of both sequences are the same.
 *
 * RETURNS:
 *    The length of the common prefix.
 *
 * SEE ALSO:
 *    FindCommonSuffix()
 ******************************************************************************/
static int FindCommonPrefix(const t_MyersSeq &A,const t_MyersSeq &B)
{
    unsigned int Max;
    unsigned int r;

    Max=std::min(A.size(),B.size());
    for(r=0;r<Max;r++)
        if(A[r]!=B[r])
            break;
    return r;
}

/*******************************************************************************
 * NAME:
 *    FindCommonSuffix
 *
 * SYNOPSIS:
 *    static int FindCommonSuffix(const t_MyersSeq &A,const t_MyersSeq &B);
 *
 * PARAMETERS:
 *    A [I] -- The first sequence
 *    B [I] -- The second sequence
 *
 * FUNCTION:
 *    Finds how many items at the end of both sequences are the same.
 *
 * RETURNS:
 *    The length of the common suffix.
 *
 * SEE ALSO:
 *    FindCommonPrefix()
 ******************************************************************************/
static int FindCommonSuffix(const t_MyersSeq &A,const t_MyersSeq &B)
{
    unsigned int Max;
    unsigned int r;

    Max=std::min(A.size(),B.size());
    for(r=0;r<Max;r++)
        if(A[A.size()-1-r]!=B[B.size()-1-r])
            break;
    return r;
}

/*******************************************************************************
 * NAME:
 *    MakeKmerKey
 *
 * SYNOPSIS:
 *    static uint64_t MakeKmerKey(const t_MyersSeq &Seq,int Index);
 *
 * PARAMETERS:
 *    Seq [I] -- The sequence to take the 3 items from
 *    Index [I] -- The index of the first item
 *
 * FUNCTION:
 *    Packs 3 items (characters, 21 bits each) into one key.
 *
 * RETURNS:
 *    The packed key.
 *
 * SEE ALSO:
 *    MyersMatcher::DiscardNonMatchingKmers()
 ******************************************************************************/
static uint64_t MakeKmerKey(const t_MyersSeq &Seq,int Index)
{
    return ((uint64_t)(Seq[Index]&0x1FFFFF)<<42) |
            ((uint64_t)(Seq[Index+1]&0x1FFFFF)<<21) |
            (uint64_t)(Seq[Index+2]&0x1FFFFF);
}
