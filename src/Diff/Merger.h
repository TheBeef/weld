/*******************************************************************************
 * FILENAME:
 *    Merger.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the API for building merged text out of the results of
 *    a Differ.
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
#ifndef __MERGER_H_
#define __MERGER_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "Diff/Differ.h"
#include <string>
#include <vector>

/***  DEFINES                          ***/
/* The marker put at the start of lines that could not be merged */
#define MERGER_CONFLICT_MARKER      "(?\?)"

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/

/***  CLASS DEFINITIONS                ***/
class Merger
{
    public:
        /* Lines in the merged text that could not be resolved */
        std::vector<int> Unresolved;

        Merger(Differ *UseDiffer,DiffLineSource **UseTexts);
        std::string Merge3Files(bool MarkConflicts);
        std::string Merge2Files(int FromIndex,int ToIndex);

    private:
        Differ *TheDiffer;
        DiffLineSource *Texts[DIFFER_MAX_SEQ];

        int ApplyChange(DiffLineSource *Text,const DiffChunk &Change,
                std::vector<std::string> &MergedText);
};

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
std::string AutoMerge3Files(DiffLineSource **FilteredTexts,
        DiffLineSource **Texts,std::vector<int> &Unresolved);
std::string JoinLines(const std::vector<std::string> &Lines,
        const char *Sep);

#endif   /* end of "#ifndef __MERGER_H_" */
