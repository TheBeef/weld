/*******************************************************************************
 * FILENAME:
 *    PatchFile.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the API for reading a unified diff (.patch file) and
 *    applying it to the contents of files.  It only works on memory, it
 *    never reads or writes any files.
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
#ifndef __PATCHFILE_H_
#define __PATCHFILE_H_

/***  HEADER FILES TO INCLUDE          ***/
#include <string>
#include <vector>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
struct PatchLine
{
    char Type;                  // ' ' = context, '-' = removed, '+' = added
    std::string Text;           // Includes the line ending
};

struct PatchHunk
{
    int OldStart;               // First line (from 1) in the old file
    int OldCount;
    int NewStart;
    int NewCount;
    std::vector<struct PatchLine> Lines;
};

/* The changes to one file */
struct PatchEntry
{
    std::string OldName;        // As in the patch ("" for /dev/null)
    std::string NewName;        // As in the patch ("" for /dev/null)
    bool IsGit;                 // Has a "diff --git" header
    bool NoPrefix;              // Git patch without the "a/" and "b/"
    bool Create;                // The patch says this is a new file
    bool Delete;                // The patch says the file is removed
    bool Rename;
    bool Copy;
    bool Binary;                // A binary change (we can't apply these)
    bool Damaged;               // Some of the hunks could not be read
    unsigned int OldMode;       // Git file mode (0 = not in the patch)
    unsigned int NewMode;
    int Commit;                 // What commit in the patch this is from
    std::vector<struct PatchHunk> Hunks;
};

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
bool ParsePatch(const std::string &Data,
        std::vector<struct PatchEntry> &Entries,
        std::vector<std::string> &Problems);
bool ApplyHunks(const std::string &Old,const struct PatchEntry &Entry,
        std::string &New,std::vector<std::string> &Problems);

#endif   /* end of "#ifndef __PATCHFILE_H_" */
