/*******************************************************************************
 * FILENAME:
 *    Filters.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the API for file name filters (shell patterns) and text
 *    filters (regular expressions that remove text before comparing).
 *
 * COPYRIGHT:
 *    Copyright 2026 by Paul Hutchinson
 *    Derived from Meld, Copyright (C) 2002-2006 Stephen Kennedy,
 *    2009-2026 Kai Willadsen.
 *
 *    This program is free software; you can redistribute it and/or modify
 *    it under the terms of the GNU General Public License as published by
 *    the Free Software Foundation; either version 2 of the License, or (at
 *    your option) any later version.
 *
 ******************************************************************************/
#ifndef __FILTERS_H_
#define __FILTERS_H_

/***  HEADER FILES TO INCLUDE          ***/
#include <regex>
#include <string>
#include <utility>
#include <vector>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
typedef enum
{
    e_FilterKind_Regex=0,       // A text filter (regular expression)
    e_FilterKind_Shell,         // A file name filter (shell patterns)
    e_FilterKindMAX
} e_FilterKindType;

/* One filter as stored in the settings */
struct FilterDef
{
    std::string Label;
    bool Active;
    std::string Pattern;
};

/* A compiled filter */
struct FilterEntry
{
    std::string Label;
    bool Active;            // Turned on (and compiled OK)
    std::string Pattern;
    bool Compiled;          // The pattern compiled
    std::regex Regex;
};

typedef std::vector<std::pair<int,int> > t_FilterRanges;

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
FilterEntry CompileFilter(const FilterDef &Def,e_FilterKindType Kind);
std::vector<FilterEntry> CompileFilters(const std::vector<FilterDef> &Defs,
        e_FilterKindType Kind);
bool CheckFilterPattern(const std::string &Pattern,e_FilterKindType Kind);
std::string ShellToRegex(const std::string &Pattern);
bool NameMatchesFilters(const std::string &Name,
        const std::vector<FilterEntry> &Filters);
std::string ApplyTextFilters(const std::string &Txt,
        const std::vector<FilterEntry> &Filters,t_FilterRanges *Removed);
bool HaveActiveFilters(const std::vector<FilterEntry> &Filters);
t_FilterRanges MergeIntervals(t_FilterRanges List);

#endif   /* end of "#ifndef __FILTERS_H_" */
