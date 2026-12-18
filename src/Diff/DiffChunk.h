/*******************************************************************************
 * FILENAME:
 *    DiffChunk.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the basic types used to describe a difference between
 *    two sequences (a "chunk").  A chunk covers a range of lines in the
 *    "A" sequence and a range of lines in the "B" sequence.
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
#ifndef __DIFFCHUNK_H_
#define __DIFFCHUNK_H_

/***  HEADER FILES TO INCLUDE          ***/

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
typedef enum
{
    e_ChunkTag_Equal=0,
    e_ChunkTag_Replace,
    e_ChunkTag_Insert,
    e_ChunkTag_Delete,
    e_ChunkTag_Conflict,
    e_ChunkTagMAX
} e_ChunkTagType;

/* One difference.  'Valid' takes the place of Python's None */
struct DiffChunk
{
    e_ChunkTagType Tag;
    int StartA;
    int EndA;
    int StartB;
    int EndB;
    bool Valid;

    DiffChunk();
    DiffChunk(e_ChunkTagType NewTag,int SA,int EA,int SB,int EB);
    bool operator==(const DiffChunk &Other) const;
    bool operator!=(const DiffChunk &Other) const;
    bool operator<(const DiffChunk &Other) const;
};

/* A pair of chunks.  C[0] is middle->left, C[1] is middle->right */
struct MergedChunk
{
    DiffChunk C[2];

    bool operator==(const MergedChunk &Other) const;
    bool operator<(const MergedChunk &Other) const;
};

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
DiffChunk ReverseChunk(const DiffChunk &Chunk);
const char *ChunkTagName(e_ChunkTagType Tag);

#endif   /* end of "#ifndef __DIFFCHUNK_H_" */
