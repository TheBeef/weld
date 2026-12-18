/*******************************************************************************
 * FILENAME:
 *    Filters.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the file name and text filters.  File name filters are
 *    space separated shell patterns (with {a,b} support).  Text filters are
 *    regular expressions; anything they match is removed from the text
 *    before it is compared.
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

/*** HEADER FILES TO INCLUDE  ***/
#include "Filters/Filters.h"
#include <algorithm>
#include <sstream>

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/
static std::string RegexEscapeChar(char c);
static bool TryCompile(const std::string &Pattern,std::regex &Out);

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    CompileFilter
 *
 * SYNOPSIS:
 *    FilterEntry CompileFilter(const FilterDef &Def,e_FilterKindType Kind);
 *
 * PARAMETERS:
 *    Def [I] -- The filter definition from the settings
 *    Kind [I] -- What type of filter this is
 *
 * FUNCTION:
 *    Compiles a filter.  If the pattern doesn't compile then the filter is
 *    turned off.
 *
 * RETURNS:
 *    The compiled filter.
 *
 * SEE ALSO:
 *    CompileFilters()
 ******************************************************************************/
FilterEntry CompileFilter(const FilterDef &Def,e_FilterKindType Kind)
{
    FilterEntry Ret;
    std::istringstream In(Def.Pattern);
    std::vector<std::string> Bits;
    std::string Bit;
    std::string Regex;
    std::string Sub;
    unsigned int r;

    Ret.Label=Def.Label;
    Ret.Pattern=Def.Pattern;
    Ret.Compiled=false;

    if(Kind==e_FilterKind_Regex)
    {
        Ret.Compiled=TryCompile(Def.Pattern,Ret.Regex);
    }
    else
    {
        while(In>>Bit)
            Bits.push_back(Bit);
        if(Bits.size()==1)
        {
            Ret.Compiled=TryCompile(ShellToRegex(Bits[0]),Ret.Regex);
        }
        else if(Bits.size()>1)
        {
            Regex="(";
            for(r=0;r<Bits.size();r++)
            {
                Sub=ShellToRegex(Bits[r]);
                Sub.erase(Sub.size()-1);     // Remove the trailing $
                if(r>0)
                    Regex+="|";
                Regex+=Sub;
            }
            Regex+=")$";
            Ret.Compiled=TryCompile(Regex,Ret.Regex);
        }
        /* An empty pattern would match everything, so skip it */
    }

    Ret.Active=Def.Active && Ret.Compiled;
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    CompileFilters
 *
 * SYNOPSIS:
 *    std::vector<FilterEntry> CompileFilters(
 *          const std::vector<FilterDef> &Defs,e_FilterKindType Kind);
 *
 * PARAMETERS:
 *    Defs [I] -- The list of filters to compile
 *    Kind [I] -- What type of filters these are
 *
 * FUNCTION:
 *    Compiles a list of filters.
 *
 * RETURNS:
 *    The list of compiled filters.
 *
 * SEE ALSO:
 *    CompileFilter()
 ******************************************************************************/
std::vector<FilterEntry> CompileFilters(const std::vector<FilterDef> &Defs,
        e_FilterKindType Kind)
{
    std::vector<FilterEntry> Ret;
    unsigned int r;

    for(r=0;r<Defs.size();r++)
        Ret.push_back(CompileFilter(Defs[r],Kind));
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    CheckFilterPattern
 *
 * SYNOPSIS:
 *    bool CheckFilterPattern(const std::string &Pattern,
 *          e_FilterKindType Kind);
 *
 * PARAMETERS:
 *    Pattern [I] -- The pattern to check
 *    Kind [I] -- What type of filter this is
 *
 * FUNCTION:
 *    Checks if a pattern is valid.
 *
 * RETURNS:
 *    true -- The pattern compiles
 *    false -- The pattern is not valid
 *
 * SEE ALSO:
 *    CompileFilter()
 ******************************************************************************/
bool CheckFilterPattern(const std::string &Pattern,e_FilterKindType Kind)
{
    FilterDef Def;

    Def.Active=true;
    Def.Pattern=Pattern;
    return CompileFilter(Def,Kind).Compiled;
}

/*******************************************************************************
 * NAME:
 *    ShellToRegex
 *
 * SYNOPSIS:
 *    std::string ShellToRegex(const std::string &Pattern);
 *
 * PARAMETERS:
 *    Pattern [I] -- The shell pattern to convert
 *
 * FUNCTION:
 *    Converts a shell pattern into a regular expression.  This is based on
 *    Python's fnmatch.translate() but also handles {a,b,c}.
 *
 * RETURNS:
 *    The regular expression (ending in '$').
 *
 * SEE ALSO:
 *    CompileFilter()
 ******************************************************************************/
std::string ShellToRegex(const std::string &Pattern)
{
    std::string Res;
    std::string Stuff;
    std::string Part;
    std::string Alt;
    size_t i;
    size_t n;
    size_t j;
    size_t s;
    char c;

    i=0;
    n=Pattern.size();
    while(i<n)
    {
        c=Pattern[i];
        i++;
        if(c=='\\')
        {
            if(i<n)
            {
                Res+=RegexEscapeChar(Pattern[i]);
                i++;
            }
        }
        else if(c=='*')
        {
            Res+=".*";
        }
        else if(c=='?')
        {
            Res+=".";
        }
        else if(c=='[')
        {
            j=Pattern.find(']',i);
            if(j==std::string::npos)
            {
                Res+="\\[";
            }
            else
            {
                Stuff=Pattern.substr(i,j-i);
                i=j+1;
                if(!Stuff.empty() && Stuff[0]=='!')
                    Stuff="^"+Stuff.substr(1);
                else if(!Stuff.empty() && Stuff[0]=='^')
                    Stuff="\\^"+Stuff.substr(1);
                Res+="["+Stuff+"]";
            }
        }
        else if(c=='{')
        {
            j=Pattern.find('}',i);
            if(j==std::string::npos)
            {
                Res+="\\{";
            }
            else
            {
                Stuff=Pattern.substr(i,j-i);
                i=j+1;
                Alt="(";
                s=0;
                for(;;)
                {
                    size_t Comma=Stuff.find(',',s);
                    Part=Stuff.substr(s,Comma==std::string::npos?
                            std::string::npos:Comma-s);
                    Part=ShellToRegex(Part);
                    Part.erase(Part.size()-1);
                    if(s>0)
                        Alt+="|";
                    Alt+=Part;
                    if(Comma==std::string::npos)
                        break;
                    s=Comma+1;
                }
                Alt+=")";
                Res+=Alt;
            }
        }
        else
        {
            Res+=RegexEscapeChar(c);
        }
    }
    return Res+"$";
}

/*******************************************************************************
 * NAME:
 *    NameMatchesFilters
 *
 * SYNOPSIS:
 *    bool NameMatchesFilters(const std::string &Name,
 *          const std::vector<FilterEntry> &Filters);
 *
 * PARAMETERS:
 *    Name [I] -- The file name (no path) to check
 *    Filters [I] -- The file name filters
 *
 * FUNCTION:
 *    Checks if a file name matches any of the active filters (meaning it
 *    should be hidden).  The match is anchored at the start of the name
 *    (like Python's re.match()).
 *
 * RETURNS:
 *    true -- The name matches a filter (hide it)
 *    false -- The name doesn't match any filter
 *
 * SEE ALSO:
 *    CompileFilter()
 ******************************************************************************/
bool NameMatchesFilters(const std::string &Name,
        const std::vector<FilterEntry> &Filters)
{
    unsigned int r;

    for(r=0;r<Filters.size();r++)
    {
        if(!Filters[r].Active)
            continue;
        if(std::regex_search(Name,Filters[r].Regex,
                std::regex_constants::match_continuous))
        {
            return true;
        }
    }
    return false;
}

/*******************************************************************************
 * NAME:
 *    HaveActiveFilters
 *
 * SYNOPSIS:
 *    bool HaveActiveFilters(const std::vector<FilterEntry> &Filters);
 *
 * PARAMETERS:
 *    Filters [I] -- The filters to check
 *
 * FUNCTION:
 *    Checks if any filter in a list is turned on.
 *
 * RETURNS:
 *    true -- At least one filter is active
 *    false -- No filters are active
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool HaveActiveFilters(const std::vector<FilterEntry> &Filters)
{
    unsigned int r;

    for(r=0;r<Filters.size();r++)
        if(Filters[r].Active)
            return true;
    return false;
}

/*******************************************************************************
 * NAME:
 *    ApplyTextFilters
 *
 * SYNOPSIS:
 *    std::string ApplyTextFilters(const std::string &Txt,
 *          const std::vector<FilterEntry> &Filters,t_FilterRanges *Removed);
 *
 * PARAMETERS:
 *    Txt [I] -- The text to filter (normally one line)
 *    Filters [I] -- The text filters to apply
 *    Removed [O] -- If not NULL this is filled with the byte ranges that
 *                   were removed.
 *
 * FUNCTION:
 *    Removes the parts of the text matched by the active filters.  If a
 *    regex has groups then only the groups are removed, otherwise the
 *    whole match is.
 *
 * RETURNS:
 *    The filtered text.
 *
 * SEE ALSO:
 *    MergeIntervals()
 ******************************************************************************/
std::string ApplyTextFilters(const std::string &Txt,
        const std::vector<FilterEntry> &Filters,t_FilterRanges *Removed)
{
    t_FilterRanges Ranges;
    std::string Ret;
    unsigned int r;
    unsigned int g;
    int Offset;
    int Start;
    int End;

    for(r=0;r<Filters.size();r++)
    {
        if(!Filters[r].Active)
            continue;
        auto Begin=std::sregex_iterator(Txt.begin(),Txt.end(),
                Filters[r].Regex);
        auto EndIt=std::sregex_iterator();
        for(auto it=Begin;it!=EndIt;++it)
        {
            const std::smatch &M=*it;
            if(Filters[r].Regex.mark_count()==0)
            {
                Start=M.position(0);
                End=Start+M.length(0);
                if(Start!=End)
                    Ranges.push_back(std::make_pair(Start,End));
                continue;
            }
            for(g=1;g<=Filters[r].Regex.mark_count();g++)
            {
                if(!M[g].matched)
                    continue;
                Start=M.position(g);
                End=Start+M.length(g);
                if(Start!=End)
                    Ranges.push_back(std::make_pair(Start,End));
            }
        }
    }

    Ranges=MergeIntervals(Ranges);
    if(Removed!=NULL)
        *Removed=Ranges;
    if(Ranges.empty())
        return Txt;

    Offset=0;
    for(r=0;r<Ranges.size();r++)
    {
        Ret+=Txt.substr(Offset,Ranges[r].first-Offset);
        Offset=Ranges[r].second;
    }
    Ret+=Txt.substr(Offset);
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    MergeIntervals
 *
 * SYNOPSIS:
 *    t_FilterRanges MergeIntervals(t_FilterRanges List);
 *
 * PARAMETERS:
 *    List [I] -- A list of (start,end) intervals
 *
 * FUNCTION:
 *    Merges overlapping and touching intervals.
 *
 * RETURNS:
 *    The sorted, merged list.
 *
 * SEE ALSO:
 *    ApplyTextFilters()
 ******************************************************************************/
t_FilterRanges MergeIntervals(t_FilterRanges List)
{
    t_FilterRanges Ret;
    unsigned int r;

    if(List.size()<2)
        return List;

    std::sort(List.begin(),List.end());
    Ret.push_back(List[0]);
    for(r=1;r<List.size();r++)
    {
        if(Ret.back().second>=List[r].second)
            continue;
        if(Ret.back().second<List[r].first)
            Ret.push_back(List[r]);
        else
            Ret.back().second=List[r].second;
    }
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    RegexEscapeChar
 *
 * SYNOPSIS:
 *    static std::string RegexEscapeChar(char c);
 *
 * PARAMETERS:
 *    c [I] -- The char to escape
 *
 * FUNCTION:
 *    Escapes a char so it matches itself in a regular expression.
 *
 * RETURNS:
 *    The escaped char.
 *
 * SEE ALSO:
 *    ShellToRegex()
 ******************************************************************************/
static std::string RegexEscapeChar(char c)
{
    static const std::string Special="\\^$.|?*+()[]{}/-";

    if(Special.find(c)!=std::string::npos)
        return std::string("\\")+c;
    return std::string(1,c);
}

/*******************************************************************************
 * NAME:
 *    TryCompile
 *
 * SYNOPSIS:
 *    static bool TryCompile(const std::string &Pattern,std::regex &Out);
 *
 * PARAMETERS:
 *    Pattern [I] -- The regular expression to compile
 *    Out [O] -- The compiled regex
 *
 * FUNCTION:
 *    Compiles a regular expression, catching any errors.
 *
 * RETURNS:
 *    true -- It compiled
 *    false -- The pattern was not valid
 *
 * SEE ALSO:
 *    CompileFilter()
 ******************************************************************************/
static bool TryCompile(const std::string &Pattern,std::regex &Out)
{
    try
    {
        Out=std::regex(Pattern,std::regex::ECMAScript);
    }
    catch(const std::regex_error &)
    {
        return false;
    }
    return true;
}
