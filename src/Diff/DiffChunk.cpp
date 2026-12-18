/*******************************************************************************
 * FILENAME:
 *    DiffChunk.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the helper functions for the DiffChunk and MergedChunk
 *    types.
 *
 * COPYRIGHT:
 *    Copyright 2026 by Paul Hutchinson
 *    Derived from Meld, Copyright (C) 2002-2026 Stephen Kennedy,
 *    Kai Willadsen, Piotr Piastucki and others.
 *
 *    This program is free software; you can redistribute it and/or modify
 *    it under the terms of the GNU General Public License as published by
 *    the Free Software Foundation; either version 2 of the License, or (at
 *    your option) any later version.
 *
 ******************************************************************************/

/*** HEADER FILES TO INCLUDE  ***/
#include "Diff/DiffChunk.h"

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    DiffChunk::DiffChunk
 *
 * SYNOPSIS:
 *    DiffChunk::DiffChunk();
 *    DiffChunk::DiffChunk(e_ChunkTagType NewTag,int SA,int EA,int SB,
 *          int EB);
 *
 * PARAMETERS:
 *    NewTag [I] -- The type of difference this chunk is
 *    SA [I] -- The first line in sequence A
 *    EA [I] -- One past the last line in sequence A
 *    SB [I] -- The first line in sequence B
 *    EB [I] -- One past the last line in sequence B
 *
 * FUNCTION:
 *    Constructors.  The default constructor makes an invalid chunk (the
 *    same as None in the original Python code).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    ReverseChunk()
 ******************************************************************************/
DiffChunk::DiffChunk()
{
    Tag=e_ChunkTag_Equal;
    StartA=0;
    EndA=0;
    StartB=0;
    EndB=0;
    Valid=false;
}

DiffChunk::DiffChunk(e_ChunkTagType NewTag,int SA,int EA,int SB,int EB)
{
    Tag=NewTag;
    StartA=SA;
    EndA=EA;
    StartB=SB;
    EndB=EB;
    Valid=true;
}

/*******************************************************************************
 * NAME:
 *    DiffChunk::operator==
 *
 * SYNOPSIS:
 *    bool DiffChunk::operator==(const DiffChunk &Other) const;
 *    bool DiffChunk::operator!=(const DiffChunk &Other) const;
 *    bool DiffChunk::operator<(const DiffChunk &Other) const;
 *
 * PARAMETERS:
 *    Other [I] -- The chunk to compare against
 *
 * FUNCTION:
 *    Compares two chunks.  Two invalid chunks are equal.  The less than
 *    operator gives a total order so chunks can be stored in a std::set.
 *
 * RETURNS:
 *    The result of the compare.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool DiffChunk::operator==(const DiffChunk &Other) const
{
    if(!Valid || !Other.Valid)
        return Valid==Other.Valid;
    return Tag==Other.Tag && StartA==Other.StartA && EndA==Other.EndA &&
            StartB==Other.StartB && EndB==Other.EndB;
}

bool DiffChunk::operator!=(const DiffChunk &Other) const
{
    return !(*this==Other);
}

bool DiffChunk::operator<(const DiffChunk &Other) const
{
    if(Valid!=Other.Valid)
        return !Valid;
    if(!Valid)
        return false;
    if(Tag!=Other.Tag)
        return Tag<Other.Tag;
    if(StartA!=Other.StartA)
        return StartA<Other.StartA;
    if(EndA!=Other.EndA)
        return EndA<Other.EndA;
    if(StartB!=Other.StartB)
        return StartB<Other.StartB;
    return EndB<Other.EndB;
}

/*******************************************************************************
 * NAME:
 *    MergedChunk::operator==
 *
 * SYNOPSIS:
 *    bool MergedChunk::operator==(const MergedChunk &Other) const;
 *    bool MergedChunk::operator<(const MergedChunk &Other) const;
 *
 * PARAMETERS:
 *    Other [I] -- The merged chunk to compare against
 *
 * FUNCTION:
 *    Compares two merged chunk pairs.
 *
 * RETURNS:
 *    The result of the compare.
 *
 * SEE ALSO:
 *    DiffChunk::operator==()
 ******************************************************************************/
bool MergedChunk::operator==(const MergedChunk &Other) const
{
    return C[0]==Other.C[0] && C[1]==Other.C[1];
}

bool MergedChunk::operator<(const MergedChunk &Other) const
{
    if(C[0]!=Other.C[0])
        return C[0]<Other.C[0];
    return C[1]<Other.C[1];
}

/*******************************************************************************
 * NAME:
 *    ReverseChunk
 *
 * SYNOPSIS:
 *    DiffChunk ReverseChunk(const DiffChunk &Chunk);
 *
 * PARAMETERS:
 *    Chunk [I] -- The chunk to reverse
 *
 * FUNCTION:
 *    Swaps the A and B sides of a chunk.  Inserts become deletes and
 *    deletes become inserts.
 *
 * RETURNS:
 *    The reversed chunk.  If 'Chunk' is invalid then an invalid chunk is
 *    returned.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
DiffChunk ReverseChunk(const DiffChunk &Chunk)
{
    e_ChunkTagType Tag;

    if(!Chunk.Valid)
        return DiffChunk();

    Tag=Chunk.Tag;
    if(Tag==e_ChunkTag_Insert)
        Tag=e_ChunkTag_Delete;
    else if(Tag==e_ChunkTag_Delete)
        Tag=e_ChunkTag_Insert;

    return DiffChunk(Tag,Chunk.StartB,Chunk.EndB,Chunk.StartA,Chunk.EndA);
}

/*******************************************************************************
 * NAME:
 *    ChunkTagName
 *
 * SYNOPSIS:
 *    const char *ChunkTagName(e_ChunkTagType Tag);
 *
 * PARAMETERS:
 *    Tag [I] -- The tag to get the name of
 *
 * FUNCTION:
 *    Gets a printable name for a chunk tag (used for debugging and tests).
 *
 * RETURNS:
 *    A static string with the name in it.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
const char *ChunkTagName(e_ChunkTagType Tag)
{
    switch(Tag)
    {
        case e_ChunkTag_Equal:
            return "equal";
        case e_ChunkTag_Replace:
            return "replace";
        case e_ChunkTag_Insert:
            return "insert";
        case e_ChunkTag_Delete:
            return "delete";
        case e_ChunkTag_Conflict:
            return "conflict";
        case e_ChunkTagMAX:
        default:
        break;
    }
    return "?";
}
