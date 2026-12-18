/*******************************************************************************
 * FILENAME:
 *    UnifiedDiff.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file makes unified diffs.  The output matches Python's
 *    difflib.unified_diff() (which is what Meld uses for "Format as Patch").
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
#include "Diff/UnifiedDiff.h"
#include "Diff/Differ.h"
#include <algorithm>

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/
static std::vector<std::vector<DiffChunk> > GroupOpcodes(
        std::vector<DiffChunk> Codes,int N);
static std::string FormatRange(int Start,int Stop);

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    MakeUnifiedDiff
 *
 * SYNOPSIS:
 *    std::string MakeUnifiedDiff(const std::vector<std::string> &A,
 *          const std::vector<std::string> &B,const std::string &NameA,
 *          const std::string &NameB,int Context);
 *
 * PARAMETERS:
 *    A [I] -- The old lines (each should include its line ending)
 *    B [I] -- The new lines (each should include its line ending)
 *    NameA [I] -- The name of the old file
 *    NameB [I] -- The name of the new file
 *    Context [I] -- The number of lines of context around each change
 *
 * FUNCTION:
 *    Makes a unified diff.
 *
 * RETURNS:
 *    The patch text ("" if the files are the same).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
std::string MakeUnifiedDiff(const std::vector<std::string> &A,
        const std::vector<std::string> &B,const std::string &NameA,
        const std::string &NameB,int Context)
{
    DiffStringLines LA(A);
    DiffStringLines LB(B);
    std::vector<DiffChunk> Codes;
    std::vector<std::vector<DiffChunk> > Groups;
    std::string Ret;
    unsigned int g;
    unsigned int c;
    int i;
    bool Started;

    Codes=DiffLineRanges(&LA,0,A.size(),&LB,0,B.size(),NULL,true);
    Groups=GroupOpcodes(Codes,Context);
    Started=false;
    for(g=0;g<Groups.size();g++)
    {
        if(!Started)
        {
            Started=true;
            Ret+="--- "+NameA+"\n";
            Ret+="+++ "+NameB+"\n";
        }
        const DiffChunk &First=Groups[g].front();
        const DiffChunk &Last=Groups[g].back();
        Ret+="@@ -"+FormatRange(First.StartA,Last.EndA)+" +"+
                FormatRange(First.StartB,Last.EndB)+" @@\n";
        for(c=0;c<Groups[g].size();c++)
        {
            const DiffChunk &C=Groups[g][c];
            if(C.Tag==e_ChunkTag_Equal)
            {
                for(i=C.StartA;i<C.EndA;i++)
                    Ret+=" "+A[i];
                continue;
            }
            if(C.Tag==e_ChunkTag_Replace || C.Tag==e_ChunkTag_Delete)
                for(i=C.StartA;i<C.EndA;i++)
                    Ret+="-"+A[i];
            if(C.Tag==e_ChunkTag_Replace || C.Tag==e_ChunkTag_Insert)
                for(i=C.StartB;i<C.EndB;i++)
                    Ret+="+"+B[i];
        }
    }
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    GroupOpcodes
 *
 * SYNOPSIS:
 *    static std::vector<std::vector<DiffChunk> > GroupOpcodes(
 *          std::vector<DiffChunk> Codes,int N);
 *
 * PARAMETERS:
 *    Codes [I] -- All the opcodes (including 'equal')
 *    N [I] -- The number of context lines
 *
 * FUNCTION:
 *    Groups changes with up to N lines of context (the same as difflib's
 *    get_grouped_opcodes()).
 *
 * RETURNS:
 *    The list of groups.
 *
 * SEE ALSO:
 *    MakeUnifiedDiff()
 ******************************************************************************/
static std::vector<std::vector<DiffChunk> > GroupOpcodes(
        std::vector<DiffChunk> Codes,int N)
{
    std::vector<std::vector<DiffChunk> > Ret;
    std::vector<DiffChunk> Group;
    unsigned int r;
    int nn;
    DiffChunk C;

    if(Codes.empty())
        Codes.push_back(DiffChunk(e_ChunkTag_Equal,0,1,0,1));

    /* Fix up leading and trailing groups if they show no changes */
    if(Codes.front().Tag==e_ChunkTag_Equal)
    {
        C=Codes.front();
        C.StartA=std::max(C.StartA,C.EndA-N);
        C.StartB=std::max(C.StartB,C.EndB-N);
        Codes.front()=C;
    }
    if(Codes.back().Tag==e_ChunkTag_Equal)
    {
        C=Codes.back();
        C.EndA=std::min(C.EndA,C.StartA+N);
        C.EndB=std::min(C.EndB,C.StartB+N);
        Codes.back()=C;
    }

    nn=N+N;
    for(r=0;r<Codes.size();r++)
    {
        C=Codes[r];
        /* End the current group and start a new one whenever there is a
           large range with no changes */
        if(C.Tag==e_ChunkTag_Equal && C.EndA-C.StartA>nn)
        {
            Group.push_back(DiffChunk(e_ChunkTag_Equal,C.StartA,
                    std::min(C.EndA,C.StartA+N),C.StartB,
                    std::min(C.EndB,C.StartB+N)));
            Ret.push_back(Group);
            Group.clear();
            C.StartA=std::max(C.StartA,C.EndA-N);
            C.StartB=std::max(C.StartB,C.EndB-N);
        }
        Group.push_back(C);
    }
    if(!Group.empty() && !(Group.size()==1 &&
            Group[0].Tag==e_ChunkTag_Equal))
    {
        Ret.push_back(Group);
    }
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    FormatRange
 *
 * SYNOPSIS:
 *    static std::string FormatRange(int Start,int Stop);
 *
 * PARAMETERS:
 *    Start [I] -- The first line (0 based)
 *    Stop [I] -- One past the last line
 *
 * FUNCTION:
 *    Formats a line range for a unified diff hunk header.
 *
 * RETURNS:
 *    The range text.
 *
 * SEE ALSO:
 *    MakeUnifiedDiff()
 ******************************************************************************/
static std::string FormatRange(int Start,int Stop)
{
    int Beginning;
    int Length;

    Beginning=Start+1;
    Length=Stop-Start;
    if(Length==1)
        return std::to_string(Beginning);
    if(Length==0)
        Beginning--;
    return std::to_string(Beginning)+","+std::to_string(Length);
}
