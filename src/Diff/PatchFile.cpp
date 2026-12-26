/*******************************************************************************
 * FILENAME:
 *    PatchFile.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file reads unified diffs (from git, svn, hg, diff -u, etc) and
 *    applies them.  Hunks are placed using the same rules as GNU patch (they
 *    can move, and up to 2 lines of context can be ignored).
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
#include "Diff/PatchFile.h"
#include <algorithm>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

/*** DEFINES                  ***/
/* How many lines of context can be ignored to make a hunk fit */
#define MAX_FUZZ                    2

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/
static std::vector<std::string> SplitLines(const std::string &Text);
static std::string HeaderText(const std::string &Line);
static bool StartsWith(const std::string &Str,const char *Prefix);
static void InitEntry(struct PatchEntry &Entry,int Commit);
static std::string UnquoteName(const std::string &Str,size_t &Pos);
static std::string ReadFileName(const std::string &Header,bool &Epoch);
static void ParseGitNames(const std::string &Rest,struct PatchEntry &Entry);
static bool ParseGitHeader(const std::string &Header,
        const std::string &GitNames,struct PatchEntry &Entry);
static bool IsCommitLine(const std::string &Header);
static bool ParseNumber(const char *&Pos,int &Value);
static bool ParseHunkHeader(const std::string &Header,
        struct PatchHunk &Hunk);
static bool ParseHunk(const std::vector<std::string> &Lines,size_t &Pos,
        bool StripCR,struct PatchHunk &Hunk);
static bool SameLine(const std::string &A,const std::string &B,
        bool IgnoreCR);
static std::string SetLineEnding(const std::string &Line,bool CRLF);
static int FindHunk(const std::vector<std::string> &File,
        const std::vector<std::string> &Pattern,int Guess,int First,
        int Prefix,int Suffix,int Fuzz,bool IgnoreCR);

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    SplitLines
 *
 * SYNOPSIS:
 *    static std::vector<std::string> SplitLines(const std::string &Text);
 *
 * PARAMETERS:
 *    Text [I] -- The text to split
 *
 * FUNCTION:
 *    Splits text into lines.  Each line keeps its line ending.
 *
 * RETURNS:
 *    The lines.
 *
 * SEE ALSO:
 *    HeaderText()
 ******************************************************************************/
static std::vector<std::string> SplitLines(const std::string &Text)
{
    std::vector<std::string> Ret;
    size_t Start;
    size_t End;

    Start=0;
    while(Start<Text.size())
    {
        End=Text.find('\n',Start);
        if(End==std::string::npos)
            End=Text.size()-1;
        Ret.push_back(Text.substr(Start,End-Start+1));
        Start=End+1;
    }
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    HeaderText
 *
 * SYNOPSIS:
 *    static std::string HeaderText(const std::string &Line);
 *
 * PARAMETERS:
 *    Line [I] -- A line from the patch
 *
 * FUNCTION:
 *    Removes the line ending from a line.
 *
 * RETURNS:
 *    The line without the "\n" or "\r\n".
 *
 * SEE ALSO:
 *    SplitLines()
 ******************************************************************************/
static std::string HeaderText(const std::string &Line)
{
    std::string Ret;

    Ret=Line;
    if(!Ret.empty() && Ret.back()=='\n')
        Ret.pop_back();
    if(!Ret.empty() && Ret.back()=='\r')
        Ret.pop_back();
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    StartsWith
 *
 * SYNOPSIS:
 *    static bool StartsWith(const std::string &Str,const char *Prefix);
 *
 * PARAMETERS:
 *    Str [I] -- The string to check
 *    Prefix [I] -- What to look for
 *
 * FUNCTION:
 *    Checks if a string starts with another string.
 *
 * RETURNS:
 *    true -- It does
 *    false -- It does not
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static bool StartsWith(const std::string &Str,const char *Prefix)
{
    return Str.compare(0,strlen(Prefix),Prefix)==0;
}

/*******************************************************************************
 * NAME:
 *    InitEntry
 *
 * SYNOPSIS:
 *    static void InitEntry(struct PatchEntry &Entry,int Commit);
 *
 * PARAMETERS:
 *    Entry [O] -- The entry to set up
 *    Commit [I] -- The commit this entry is in
 *
 * FUNCTION:
 *    Sets an entry to have no changes.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    ParsePatch()
 ******************************************************************************/
static void InitEntry(struct PatchEntry &Entry,int Commit)
{
    Entry.OldName="";
    Entry.NewName="";
    Entry.IsGit=false;
    Entry.NoPrefix=false;
    Entry.Create=false;
    Entry.Delete=false;
    Entry.Rename=false;
    Entry.Copy=false;
    Entry.Binary=false;
    Entry.Damaged=false;
    Entry.OldMode=0;
    Entry.NewMode=0;
    Entry.Commit=Commit;
    Entry.Hunks.clear();
}

/*******************************************************************************
 * NAME:
 *    UnquoteName
 *
 * SYNOPSIS:
 *    static std::string UnquoteName(const std::string &Str,size_t &Pos);
 *
 * PARAMETERS:
 *    Str [I] -- The string with the name in it
 *    Pos [I/O] -- Where the opening quote is.  Moved to after the closing
 *                 quote.
 *
 * FUNCTION:
 *    Reads a file name that git put in quotes (names with special chars in
 *    them are written like a C string).
 *
 * RETURNS:
 *    The name.
 *
 * SEE ALSO:
 *    ReadFileName()
 ******************************************************************************/
static std::string UnquoteName(const std::string &Str,size_t &Pos)
{
    static const char Codes[]="abtnvfr";
    static const char Values[]="\a\b\t\n\v\f\r";
    const char *Found;
    std::string Ret;
    int Value;
    int d;

    for(Pos++;Pos<Str.size() && Str[Pos]!='"';Pos++)
    {
        if(Str[Pos]!='\\' || Pos+1>=Str.size())
        {
            Ret+=Str[Pos];
            continue;
        }
        Pos++;
        if(Str[Pos]>='0' && Str[Pos]<='7')
        {
            Value=0;
            for(d=0;d<3 && Pos<Str.size() && Str[Pos]>='0' &&
                    Str[Pos]<='7';d++)
            {
                Value=Value*8+(Str[Pos]-'0');
                Pos++;
            }
            Pos--;
            Ret+=(char)Value;
            continue;
        }
        Found=strchr(Codes,Str[Pos]);
        Ret+=(Found!=NULL)?Values[Found-Codes]:Str[Pos];
    }
    Pos++;
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    ReadFileName
 *
 * SYNOPSIS:
 *    static std::string ReadFileName(const std::string &Header,bool &Epoch);
 *
 * PARAMETERS:
 *    Header [I] -- The "--- " or "+++ " line
 *    Epoch [O] -- Set to true if the time on the line is the start of 1970.
 *                 diff uses this to say that the file doesn't exist.
 *
 * FUNCTION:
 *    Gets the file name from a "--- " or "+++ " line.
 *
 * RETURNS:
 *    The name or "" if it's /dev/null.
 *
 * SEE ALSO:
 *    UnquoteName()
 ******************************************************************************/
static std::string ReadFileName(const std::string &Header,bool &Epoch)
{
    std::string Name;
    std::string Time;
    size_t Pos;

    Pos=4;
    if(Header.size()>4 && Header[4]=='"')
    {
        Name=UnquoteName(Header,Pos);
    }
    else
    {
        Pos=Header.find('\t',4);
        if(Pos==std::string::npos)
            Pos=Header.size();
        Name=Header.substr(4,Pos-4);
    }
    if(Pos<Header.size())
        Time=Header.substr(Pos+1);

    /* The time is in the local time zone so it can be the day before */
    Epoch=StartsWith(Time,"1970-01-01 ") || StartsWith(Time,"1969-12-31 ");
    if(Name=="/dev/null")
        return "";
    return Name;
}

/*******************************************************************************
 * NAME:
 *    ParseGitNames
 *
 * SYNOPSIS:
 *    static void ParseGitNames(const std::string &Rest,
 *          struct PatchEntry &Entry);
 *
 * PARAMETERS:
 *    Rest [I] -- What is after "diff --git "
 *    Entry [I/O] -- The entry to fill in the names of
 *
 * FUNCTION:
 *    Gets the old and new names from a "diff --git" line.  Git doesn't mark
 *    where the first name ends, but unless this is a rename (that has the
 *    names on their own lines) both names are the same after the prefix.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    ParseGitHeader()
 ******************************************************************************/
static void ParseGitNames(const std::string &Rest,struct PatchEntry &Entry)
{
    std::string Left;
    std::string Right;
    size_t Pos;
    size_t SlashL;
    size_t SlashR;

    Pos=0;
    if(!Rest.empty() && Rest[0]=='"')
    {
        Left=UnquoteName(Rest,Pos);
        Pos++;
        if(Pos<Rest.size() && Rest[Pos]=='"')
            Right=UnquoteName(Rest,Pos);
        else if(Pos<Rest.size())
            Right=Rest.substr(Pos);
        Entry.OldName=Left;
        Entry.NewName=Right;
        Entry.NoPrefix=(Left==Right);
        return;
    }

    /* Only the second name has quotes */
    Pos=Rest.find(" \"");
    if(Pos!=std::string::npos && Rest.back()=='"')
    {
        Entry.OldName=Rest.substr(0,Pos);
        Pos++;
        Entry.NewName=UnquoteName(Rest,Pos);
        Entry.NoPrefix=(Entry.OldName==Entry.NewName);
        return;
    }

    for(Pos=Rest.find(' ');Pos!=std::string::npos;Pos=Rest.find(' ',Pos+1))
    {
        Left=Rest.substr(0,Pos);
        Right=Rest.substr(Pos+1);
        SlashL=Left.find('/');
        SlashR=Right.find('/');
        if(Left!=Right && (SlashL==std::string::npos ||
                SlashR==std::string::npos ||
                Left.substr(SlashL)!=Right.substr(SlashR)))
        {
            continue;
        }
        Entry.OldName=Left;
        Entry.NewName=Right;
        Entry.NoPrefix=(Left==Right);
        return;
    }
}

/*******************************************************************************
 * NAME:
 *    ParseGitHeader
 *
 * SYNOPSIS:
 *    static bool ParseGitHeader(const std::string &Header,
 *          const std::string &GitNames,struct PatchEntry &Entry);
 *
 * PARAMETERS:
 *    Header [I] -- The line to look at
 *    GitNames [I] -- What was after "diff --git " for this entry
 *    Entry [I/O] -- The entry the line is for
 *
 * FUNCTION:
 *    Handles the lines git adds between "diff --git" and the changes.
 *
 * RETURNS:
 *    true -- This was one of git's lines
 *    false -- This is something else
 *
 * SEE ALSO:
 *    ParseGitNames()
 ******************************************************************************/
static bool ParseGitHeader(const std::string &Header,
        const std::string &GitNames,struct PatchEntry &Entry)
{
    struct PatchEntry Quoted;
    std::string Name;
    size_t Pos;

    if(StartsWith(Header,"old mode "))
    {
        Entry.OldMode=strtoul(Header.c_str()+9,NULL,8);
    }
    else if(StartsWith(Header,"new mode "))
    {
        Entry.NewMode=strtoul(Header.c_str()+9,NULL,8);
    }
    else if(StartsWith(Header,"new file mode "))
    {
        Entry.NewMode=strtoul(Header.c_str()+14,NULL,8);
        Entry.Create=true;
    }
    else if(StartsWith(Header,"deleted file mode "))
    {
        Entry.OldMode=strtoul(Header.c_str()+18,NULL,8);
        Entry.Delete=true;
    }
    else if(StartsWith(Header,"index "))
    {
        Pos=Header.rfind(' ');
        if(Pos>5)
            Entry.OldMode=strtoul(Header.c_str()+Pos,NULL,8);
    }
    else if(StartsWith(Header,"rename from ") ||
            StartsWith(Header,"rename to ") ||
            StartsWith(Header,"copy from ") ||
            StartsWith(Header,"copy to "))
    {
        if(Header[0]=='r')
            Entry.Rename=true;
        else
            Entry.Copy=true;
        Pos=Header.find(' ',Header.find(' ')+1)+1;
        if(Pos<Header.size() && Header[Pos]=='"')
            Name=UnquoteName(Header,Pos);
        else
            Name=Header.substr(Pos);

        /* These names never have the prefix, add it so all the names in the
           patch are the same */
        if(Header.find(" from ")<Header.find(" to "))
        {
            Entry.OldName=Name;
        }
        else
        {
            Entry.NewName=Name;
            InitEntry(Quoted,0);
            ParseGitNames(GitNames,Quoted);
            Entry.NoPrefix=(GitNames==Entry.OldName+" "+Entry.NewName) ||
                    (Quoted.OldName==Entry.OldName &&
                    Quoted.NewName==Entry.NewName);
            if(!Entry.NoPrefix)
            {
                Entry.OldName="a/"+Entry.OldName;
                Entry.NewName="b/"+Entry.NewName;
            }
        }
    }
    else if(StartsWith(Header,"GIT binary patch") ||
            StartsWith(Header,"Binary files "))
    {
        Entry.Binary=true;
    }
    else if(!StartsWith(Header,"similarity index ") &&
            !StartsWith(Header,"dissimilarity index "))
    {
        return false;
    }
    return true;
}

/*******************************************************************************
 * NAME:
 *    IsCommitLine
 *
 * SYNOPSIS:
 *    static bool IsCommitLine(const std::string &Header);
 *
 * PARAMETERS:
 *    Header [I] -- The line to check
 *
 * FUNCTION:
 *    Checks if a line is the start of a new commit ("From 1234..." from git
 *    format-patch or "commit 1234..." from git log / show).
 *
 * RETURNS:
 *    true -- This starts a commit
 *    false -- It does not
 *
 * SEE ALSO:
 *    ParsePatch()
 ******************************************************************************/
static bool IsCommitLine(const std::string &Header)
{
    static const char Hex[]="0123456789abcdef";
    size_t Start;
    size_t End;

    if(StartsWith(Header,"From "))
        Start=5;
    else if(StartsWith(Header,"commit "))
        Start=7;
    else
        return false;
    End=Header.find_first_not_of(Hex,Start);
    if(End==std::string::npos)
        End=Header.size();
    return End-Start>=40;
}

/*******************************************************************************
 * NAME:
 *    ParseNumber
 *
 * SYNOPSIS:
 *    static bool ParseNumber(const char *&Pos,int &Value);
 *
 * PARAMETERS:
 *    Pos [I/O] -- Where to read from.  Moved to after the number.
 *    Value [O] -- The number
 *
 * FUNCTION:
 *    Reads a positive number.
 *
 * RETURNS:
 *    true -- There was a number
 *    false -- There wasn't a number or it was too big
 *
 * SEE ALSO:
 *    ParseHunkHeader()
 ******************************************************************************/
static bool ParseNumber(const char *&Pos,int &Value)
{
    char *End;
    long Num;

    if(*Pos<'0' || *Pos>'9')
        return false;
    Num=strtol(Pos,&End,10);
    /* Leave room to add numbers together */
    if(Num<0 || Num>INT_MAX/4)
        return false;
    Pos=End;
    Value=(int)Num;
    return true;
}

/*******************************************************************************
 * NAME:
 *    ParseHunkHeader
 *
 * SYNOPSIS:
 *    static bool ParseHunkHeader(const std::string &Header,
 *          struct PatchHunk &Hunk);
 *
 * PARAMETERS:
 *    Header [I] -- The line ("@@ -1,2 +3,4 @@ ...")
 *    Hunk [O] -- The line numbers are filled in
 *
 * FUNCTION:
 *    Reads the first line of a hunk.
 *
 * RETURNS:
 *    true -- The line was ok
 *    false -- This isn't the start of a hunk
 *
 * SEE ALSO:
 *    ParseHunk()
 ******************************************************************************/
static bool ParseHunkHeader(const std::string &Header,
        struct PatchHunk &Hunk)
{
    const char *Pos;

    if(!StartsWith(Header,"@@ -"))
        return false;
    Hunk.OldCount=1;
    Hunk.NewCount=1;

    Pos=Header.c_str()+4;
    if(!ParseNumber(Pos,Hunk.OldStart))
        return false;
    if(*Pos==',' && !ParseNumber(++Pos,Hunk.OldCount))
        return false;
    if(Pos[0]!=' ' || Pos[1]!='+')
        return false;
    Pos+=2;
    if(!ParseNumber(Pos,Hunk.NewStart))
        return false;
    if(*Pos==',' && !ParseNumber(++Pos,Hunk.NewCount))
        return false;
    return strncmp(Pos," @@",3)==0;
}

/*******************************************************************************
 * NAME:
 *    ParseHunk
 *
 * SYNOPSIS:
 *    static bool ParseHunk(const std::vector<std::string> &Lines,
 *          size_t &Pos,bool StripCR,struct PatchHunk &Hunk);
 *
 * PARAMETERS:
 *    Lines [I] -- The lines of the patch
 *    Pos [I/O] -- The line that starts the hunk.  Moved to after the hunk.
 *    StripCR [I] -- The whole patch was changed to "\r\n" line endings, so
 *                   the "\r"s are not part of the files
 *    Hunk [O] -- The hunk
 *
 * FUNCTION:
 *    Reads one hunk.
 *
 * RETURNS:
 *    true -- The hunk was read
 *    false -- The hunk is damaged
 *
 * SEE ALSO:
 *    ParseHunkHeader()
 ******************************************************************************/
static bool ParseHunk(const std::vector<std::string> &Lines,size_t &Pos,
        bool StripCR,struct PatchHunk &Hunk)
{
    struct PatchLine Line;
    std::string Text;
    int OldLeft;
    int NewLeft;

    Hunk.Lines.clear();
    if(!ParseHunkHeader(HeaderText(Lines[Pos]),Hunk))
    {
        Pos++;
        return false;
    }
    Pos++;

    OldLeft=Hunk.OldCount;
    NewLeft=Hunk.NewCount;
    for(;Pos<Lines.size();Pos++)
    {
        Text=Lines[Pos];
        if(Text[0]=='\\')
        {
            /* "\ No newline at end of file" */
            if(!Hunk.Lines.empty() && !Hunk.Lines.back().Text.empty() &&
                    Hunk.Lines.back().Text.back()=='\n')
            {
                Hunk.Lines.back().Text.pop_back();
            }
            continue;
        }
        if(OldLeft<=0 && NewLeft<=0)
            break;

        /* Some programs remove the space from blank context lines */
        if(Text[0]=='\n' || Text[0]=='\r')
            Text=" "+Text;

        Line.Type=Text[0];
        if(Line.Type!=' ' && Line.Type!='-' && Line.Type!='+')
            return false;
        if(Line.Type!='+')
            OldLeft--;
        if(Line.Type!='-')
            NewLeft--;
        if(OldLeft<0 || NewLeft<0)
            return false;

        Line.Text=Text.substr(1);
        if(StripCR)
            Line.Text=HeaderText(Line.Text)+"\n";
        else if(Line.Text.empty() || Line.Text.back()!='\n')
            Line.Text+="\n";    // The end of the patch file is missing
        Hunk.Lines.push_back(Line);
    }
    return OldLeft==0 && NewLeft==0;
}

/*******************************************************************************
 * NAME:
 *    ParsePatch
 *
 * SYNOPSIS:
 *    bool ParsePatch(const std::string &Data,
 *          std::vector<struct PatchEntry> &Entries,
 *          std::vector<std::string> &Problems);
 *
 * PARAMETERS:
 *    Data [I] -- The contents of the patch file
 *    Entries [O] -- The changes to each file, in the order they are in the
 *                   patch
 *    Problems [I/O] -- Messages for the user about things in the patch that
 *                      can't be used are added to this
 *
 * FUNCTION:
 *    Reads a patch.  Anything that isn't part of a change (like an email
 *    header or commit message) is ignored.
 *
 * RETURNS:
 *    true -- There is at least one entry
 *    false -- There are no changes in this file
 *
 * LIMITATIONS:
 *    Only the unified format is supported (not context or ed).  Binary
 *    changes are listed but the data is not read.
 *
 * SEE ALSO:
 *    ApplyHunks()
 ******************************************************************************/
bool ParsePatch(const std::string &Data,
        std::vector<struct PatchEntry> &Entries,
        std::vector<std::string> &Problems)
{
    std::vector<std::string> Lines;
    struct PatchEntry Entry;
    struct PatchHunk Hunk;
    std::string Header;
    std::string Next;
    std::string GitNames;
    bool InGitHeader;
    bool OldEpoch;
    bool NewEpoch;
    bool StripCR;
    int Commit;
    size_t Pos;

    Entries.clear();
    Lines=SplitLines(Data);
    InGitHeader=false;
    Commit=0;
    Pos=0;
    while(Pos<Lines.size())
    {
        Header=HeaderText(Lines[Pos]);
        Next=(Pos+1<Lines.size())?HeaderText(Lines[Pos+1]):"";

        if(StartsWith(Header,"diff --git "))
        {
            InitEntry(Entry,Commit);
            Entry.IsGit=true;
            GitNames=Header.substr(11);
            ParseGitNames(GitNames,Entry);
            Entries.push_back(Entry);
            InGitHeader=true;
            Pos++;
            continue;
        }

        if(StartsWith(Header,"--- ") && StartsWith(Next,"+++ "))
        {
            if(!InGitHeader)
            {
                InitEntry(Entry,Commit);
                Entries.push_back(Entry);
            }
            InGitHeader=false;

            struct PatchEntry &Cur=Entries.back();
            Cur.OldName=ReadFileName(Header,OldEpoch);
            Cur.NewName=ReadFileName(Next,NewEpoch);
            StripCR=Lines[Pos+1].size()>=2 &&
                    Lines[Pos+1][Lines[Pos+1].size()-2]=='\r';
            Pos+=2;
            while(Pos<Lines.size() && StartsWith(Lines[Pos],"@@ -"))
            {
                if(ParseHunk(Lines,Pos,StripCR,Hunk))
                    Cur.Hunks.push_back(Hunk);
                else
                    Cur.Damaged=true;
            }
            if(Cur.OldName.empty())
                Cur.Create=true;
            if(Cur.NewName.empty())
                Cur.Delete=true;
            if(!Cur.IsGit && Cur.Hunks.size()==1)
            {
                if(OldEpoch && Cur.Hunks[0].OldCount==0)
                    Cur.Create=true;
                if(NewEpoch && Cur.Hunks[0].NewCount==0)
                    Cur.Delete=true;
            }
            continue;
        }

        if(InGitHeader)
        {
            if(!ParseGitHeader(Header,GitNames,Entries.back()))
                InGitHeader=false;
            else
                Pos++;
            continue;
        }

        if(IsCommitLine(Header))
        {
            Commit++;
        }
        else if(StartsWith(Header,"Binary files ") &&
                Header.size()>20 &&
                Header.compare(Header.size()-7,7," differ")==0)
        {
            Problems.push_back(Header+" (binary changes can't be shown)");
        }
        else if(StartsWith(Header,"Only in ") &&
                Header.find(": ")!=std::string::npos)
        {
            Problems.push_back(Header+" (the patch doesn't have the file)");
        }
        else if(StartsWith(Header,"*** ") && StartsWith(Next,"--- "))
        {
            Problems.push_back(Header.substr(4)+": This uses the old "
                    "context format.  Only unified patches are supported.");
        }
        Pos++;
    }
    return !Entries.empty();
}

/*******************************************************************************
 * NAME:
 *    SameLine
 *
 * SYNOPSIS:
 *    static bool SameLine(const std::string &A,const std::string &B,
 *          bool IgnoreCR);
 *
 * PARAMETERS:
 *    A [I] -- The first line
 *    B [I] -- The second line
 *    IgnoreCR [I] -- "\n" and "\r\n" are the same
 *
 * FUNCTION:
 *    Compares 2 lines.
 *
 * RETURNS:
 *    true -- The lines are the same
 *    false -- They are different
 *
 * SEE ALSO:
 *    SetLineEnding()
 ******************************************************************************/
static bool SameLine(const std::string &A,const std::string &B,
        bool IgnoreCR)
{
    if(!IgnoreCR)
        return A==B;
    return SetLineEnding(A,false)==SetLineEnding(B,false);
}

/*******************************************************************************
 * NAME:
 *    SetLineEnding
 *
 * SYNOPSIS:
 *    static std::string SetLineEnding(const std::string &Line,bool CRLF);
 *
 * PARAMETERS:
 *    Line [I] -- The line to change
 *    CRLF [I] -- true = end the line with "\r\n", false = use "\n"
 *
 * FUNCTION:
 *    Changes the line ending on a line.  If the line doesn't have a line
 *    ending then one is not added.
 *
 * RETURNS:
 *    The new line.
 *
 * SEE ALSO:
 *    SameLine()
 ******************************************************************************/
static std::string SetLineEnding(const std::string &Line,bool CRLF)
{
    if(Line.empty() || Line.back()!='\n')
        return Line;
    return HeaderText(Line)+(CRLF?"\r\n":"\n");
}

/*******************************************************************************
 * NAME:
 *    FindHunk
 *
 * SYNOPSIS:
 *    static int FindHunk(const std::vector<std::string> &File,
 *          const std::vector<std::string> &Pattern,int Guess,int First,
 *          int Prefix,int Suffix,int Fuzz,bool IgnoreCR);
 *
 * PARAMETERS:
 *    File [I] -- The lines of the file
 *    Pattern [I] -- The lines to find
 *    Guess [I] -- The line (from 0) the pattern should be at
 *    First [I] -- The pattern can't start before this line
 *    Prefix [I] -- How many lines at the start of the pattern are context
 *    Suffix [I] -- How many lines at the end of the pattern are context
 *    Fuzz [I] -- How many lines of context can be ignored
 *    IgnoreCR [I] -- "\n" and "\r\n" are the same
 *
 * FUNCTION:
 *    Finds where a hunk goes.  The place closest to 'Guess' is used.
 *
 *    If there is less context at the start than at the end then the hunk is
 *    for the start of the file, so (unless it's covered by the fuzz) it must
 *    be there.  It's the same for the end of the file.
 *
 * RETURNS:
 *    The line (from 0) the pattern starts on (including any lines that were
 *    ignored) or INT_MIN if it doesn't fit.
 *
 * SEE ALSO:
 *    ApplyHunks()
 ******************************************************************************/
static int FindHunk(const std::vector<std::string> &File,
        const std::vector<std::string> &Pattern,int Guess,int First,
        int Prefix,int Suffix,int Fuzz,bool IgnoreCR)
{
    int Context;
    int SkipStart;
    int SkipEnd;
    int Min;
    int Max;
    int Best;
    int Dist;
    int At;
    int Side;
    int i;

    Context=std::max(Prefix,Suffix);
    SkipStart=Fuzz+Prefix-Context;
    SkipEnd=Fuzz+Suffix-Context;

    /* The lines the pattern can start on */
    Min=First;
    Max=(int)File.size()-(int)Pattern.size();
    if(SkipStart<0)
        Max=std::min(Max,0);
    if(SkipEnd<0)
        Min=std::max(Min,(int)File.size()-(int)Pattern.size());
    SkipStart=std::max(SkipStart,0);
    SkipEnd=std::max(SkipEnd,0);

    /* The ignored lines can be past the end of the file, or be part of the
       change before this one */
    Min=std::max(Min-SkipStart,0);
    Max+=SkipEnd;
    if(Min>Max)
        return INT_MIN;

    if(Pattern.empty())
        return std::min(std::max(Guess,Min),Max);

    /* Something has to match */
    if(SkipStart+SkipEnd>=(int)Pattern.size())
        return INT_MIN;

    Best=std::max(abs(Guess-Min),abs(Guess-Max));
    for(Dist=0;Dist<=Best;Dist++)
    {
        for(Side=0;Side<2;Side++)
        {
            At=(Side==0)?Guess+Dist:Guess-Dist;
            if(At<Min || At>Max)
                continue;
            for(i=SkipStart;i<(int)Pattern.size()-SkipEnd;i++)
                if(!SameLine(File[At+i],Pattern[i],IgnoreCR))
                    break;
            if(i==(int)Pattern.size()-SkipEnd)
                return At;
        }
    }
    return INT_MIN;
}

/*******************************************************************************
 * NAME:
 *    ApplyHunks
 *
 * SYNOPSIS:
 *    bool ApplyHunks(const std::string &Old,
 *          const struct PatchEntry &Entry,std::string &New,
 *          std::vector<std::string> &Problems);
 *
 * PARAMETERS:
 *    Old [I] -- The contents of the file before the patch
 *    Entry [I] -- The changes to make
 *    New [O] -- The contents of the file after the patch
 *    Problems [I/O] -- Messages for the user about any hunks that did not fit
 *                      are added to this.  They don't have the file name.
 *
 * FUNCTION:
 *    Applies the changes to one file.  Hunks that don't fit are skipped (the
 *    others are still applied).
 *
 *    If the file and the patch have different line endings the ones in the
 *    file are kept.
 *
 * RETURNS:
 *    true -- All the hunks were applied
 *    false -- At least one hunk was not applied
 *
 * SEE ALSO:
 *    ParsePatch()
 ******************************************************************************/
bool ApplyHunks(const std::string &Old,const struct PatchEntry &Entry,
        std::string &New,std::vector<std::string> &Problems)
{
    std::vector<std::string> File;
    std::vector<std::string> OldSide;
    std::vector<std::string> NewSide;
    std::string Name;
    bool FileCRLF;
    bool IgnoreCR;
    bool HaveCR;
    bool AlreadyThere;
    bool AllOk;
    int CRLFs;
    int Offset;
    int Done;
    int Guess;
    int Prefix;
    int Suffix;
    int Fuzz;
    int At;
    int f;
    unsigned int h;
    unsigned int r;

    File=SplitLines(Old);
    CRLFs=0;
    for(r=0;r<File.size();r++)
        if(File[r].size()>=2 && File[r][File[r].size()-2]=='\r')
            CRLFs++;
    FileCRLF=CRLFs*2>(int)File.size();

    New="";
    AllOk=!Entry.Damaged;
    if(Entry.Damaged)
        Problems.push_back("Part of the patch for this file is damaged");
    Offset=0;
    Done=0;         // How many lines of the old file have been used
    for(h=0;h<Entry.Hunks.size();h++)
    {
        const struct PatchHunk &Hunk=Entry.Hunks[h];

        Name="Change "+std::to_string(h+1)+" of "+
                std::to_string(Entry.Hunks.size())+" (line "+
                std::to_string(Hunk.OldStart)+")";
        OldSide.clear();
        NewSide.clear();
        HaveCR=CRLFs>0;
        for(r=0;r<Hunk.Lines.size();r++)
        {
            const struct PatchLine &Line=Hunk.Lines[r];

            if(Line.Type!='+')
                OldSide.push_back(Line.Text);
            if(Line.Type!='-')
                NewSide.push_back(Line.Text);
            if(Line.Text.find('\r')!=std::string::npos)
                HaveCR=true;
        }
        Prefix=0;
        while(Prefix<(int)Hunk.Lines.size() && Hunk.Lines[Prefix].Type==' ')
            Prefix++;
        Suffix=0;
        while(Suffix<(int)Hunk.Lines.size()-Prefix &&
                Hunk.Lines[Hunk.Lines.size()-Suffix-1].Type==' ')
        {
            Suffix++;
        }

        /* With no old lines the number is of the line before the change */
        Guess=Offset+Hunk.OldStart-(Hunk.OldCount>0?1:0);

        At=INT_MIN;
        Fuzz=0;
        IgnoreCR=false;
        AlreadyThere=false;
        for(f=0;f<=MAX_FUZZ && f<=std::max(Prefix,Suffix) &&
                At==INT_MIN;f++)
        {
            Fuzz=f;
            IgnoreCR=false;
            At=FindHunk(File,OldSide,Guess,Done,Prefix,Suffix,Fuzz,false);
            if(At==INT_MIN && HaveCR)
            {
                IgnoreCR=true;
                At=FindHunk(File,OldSide,Guess,Done,Prefix,Suffix,Fuzz,true);
            }

            /* Don't start ignoring lines if the change is already there */
            if(At==INT_MIN && f==0 && !NewSide.empty())
            {
                At=FindHunk(File,NewSide,Guess,Done,Prefix,Suffix,0,HaveCR);
                if(At!=INT_MIN)
                {
                    Problems.push_back(Name+" looks like it has already "
                            "been applied");
                    AllOk=false;
                    AlreadyThere=true;
                }
            }
        }
        if(At==INT_MIN)
        {
            Problems.push_back(Name+" does not fit and was skipped");
            AllOk=false;
            continue;
        }
        if(AlreadyThere)
        {
            /* Leave these lines alone */
            for(;Done<At+(int)NewSide.size();Done++)
                New+=File[Done];
            Offset=At+(int)NewSide.size()-(int)OldSide.size()-(Guess-Offset);
            continue;
        }
        if(Fuzz>0)
        {
            Problems.push_back(Name+" is not an exact fit, check that it is "
                    "in the right place");
        }

        /* Use the file's copy of the context (it may not be the same) */
        for(;Done<At;Done++)
            New+=File[Done];
        f=At;       // The line in the file for this line of the hunk
        for(r=0;r<Hunk.Lines.size();r++)
        {
            const struct PatchLine &Line=Hunk.Lines[r];

            if(Line.Type=='+')
            {
                New+=IgnoreCR?SetLineEnding(Line.Text,FileCRLF):Line.Text;
                continue;
            }
            if(f>=Done && f<(int)File.size())
            {
                if(Line.Type==' ')
                    New+=File[f];
                Done=f+1;
            }
            f++;
        }
        Offset=At-(Guess-Offset);
    }
    for(;Done<(int)File.size();Done++)
        New+=File[Done];
    return AllOk;
}
