/*******************************************************************************
 * FILENAME:
 *    OSPath.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the path functions.  They are the same code on every OS
 *    (the rules for Windows are picked at run time from
 *    std::filesystem::path::preferred_separator, so there is no #ifdef).
 *
 *    Our paths are UTF-8 strings with '/' as the separator.  The roots
 *    are:
 *        POSIX:   "/"
 *        Windows: "C:/", "//server/share/" (UNC, like
 *                 "//wsl.localhost/Ubuntu/"), "//?/C:/", "//?/UNC/s/s/"
 *
 *    std::filesystem isn't used to take paths apart because the MinGW
 *    version doesn't know about "//server/share" roots (it only does that
 *    on Cygwin) and turns them into "/server/share".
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
#include "OS/OSFile.h"
#include <ctype.h>
#include <system_error>
#include <vector>

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/
static std::string FixSeps(const std::string &Path);
static size_t RootLen(const std::string &Path);
static size_t UNCRootLen(const std::string &Rest);
static std::string RootOf(const std::string &Path,size_t Len);
static std::string AbsPath(const std::string &Path);
static std::string GetCwd(void);

/*** VARIABLE DEFINITIONS     ***/
/* Use the Windows path rules (a variable so the tests can change it) */
static bool m_WinPaths=(std::filesystem::path::preferred_separator=='\\');

/* Gets the current directory (a pointer so the tests can change it) */
static std::string (*m_GetCwd)(void)=GetCwd;

/*******************************************************************************
 * NAME:
 *    OS_Path
 *
 * SYNOPSIS:
 *    std::filesystem::path OS_Path(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The UTF-8 path to convert
 *
 * FUNCTION:
 *    Converts one of our paths to a std::filesystem::path (with the OS's
 *    separators) so it can be passed to the std::filesystem functions.
 *
 * RETURNS:
 *    The path.
 *
 * SEE ALSO:
 *    OS_PathStr()
 ******************************************************************************/
std::filesystem::path OS_Path(const std::string &Path)
{
    std::filesystem::path Ret;

    Ret=std::filesystem::u8path(Path);
    Ret.make_preferred();
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    OS_PathStr
 *
 * SYNOPSIS:
 *    std::string OS_PathStr(const std::filesystem::path &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The path to convert
 *
 * FUNCTION:
 *    Converts a std::filesystem::path to one of our paths (UTF-8 with '/'
 *    as the separator).  The path isn't changed in any other way
 *    (generic_u8string() would join "//" on MinGW).
 *
 * RETURNS:
 *    The path as a string.
 *
 * SEE ALSO:
 *    OS_Path()
 ******************************************************************************/
std::string OS_PathStr(const std::filesystem::path &Path)
{
    /* u8string() is a std::string in C++17 (it is std::u8string in
       C++20) */
    return FixSeps(Path.u8string());
}

/*******************************************************************************
 * NAME:
 *    OS_ToNativePath
 *
 * SYNOPSIS:
 *    std::string OS_ToNativePath(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- One of our paths ('/' as the separator)
 *
 * FUNCTION:
 *    Converts one of our paths to how the user expects to see it on this
 *    OS ("C:/foo" -> "C:\foo" on Windows).  On other OS's the path isn't
 *    changed.
 *
 * RETURNS:
 *    The path to show to the user.
 *
 * NOTES:
 *    This is only for showing to the user (labels, messages, inputs, the
 *    clipboard).  Don't pass text that isn't a path, any '/' in it will be
 *    changed.
 *
 * SEE ALSO:
 *    OS_FromNativePath()
 ******************************************************************************/
std::string OS_ToNativePath(const std::string &Path)
{
    std::string Ret;
    size_t r;

    Ret=Path;
    if(m_WinPaths)
    {
        for(r=0;r<Ret.size();r++)
            if(Ret[r]=='/')
                Ret[r]='\\';
    }
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    OS_FromNativePath
 *
 * SYNOPSIS:
 *    std::string OS_FromNativePath(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The path the user entered
 *
 * FUNCTION:
 *    Converts a path the user entered to one of our paths ("C:\foo" ->
 *    "C:/foo" on Windows).  On other OS's the path isn't changed ('\' is a
 *    normal character in a name).  The path isn't changed in any other way
 *    (see OS_NormPath()).
 *
 * RETURNS:
 *    The path with '/' as the separator.
 *
 * SEE ALSO:
 *    OS_ToNativePath(), OS_NormPath()
 ******************************************************************************/
std::string OS_FromNativePath(const std::string &Path)
{
    return FixSeps(Path);
}

/*******************************************************************************
 * NAME:
 *    OS_IsAbsPath
 *
 * SYNOPSIS:
 *    bool OS_IsAbsPath(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The path to check
 *
 * FUNCTION:
 *    Checks if a path is absolute ("/foo" on POSIX, "C:/foo" or
 *    "//server/share/foo" on Windows).
 *
 * RETURNS:
 *    true -- The path is absolute
 *    false -- The path is relative
 *
 * SEE ALSO:
 *    OS_PathRootLen()
 ******************************************************************************/
bool OS_IsAbsPath(const std::string &Path)
{
    return OS_PathRootLen(Path)>0;
}

/*******************************************************************************
 * NAME:
 *    OS_PathRootLen
 *
 * SYNOPSIS:
 *    size_t OS_PathRootLen(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The path to check
 *
 * FUNCTION:
 *    Gets the length of the root part of a path, including the '/' after
 *    it if there is one ("/" = 1, "C:/" = 3, "//srv/share/" = 12).
 *
 * RETURNS:
 *    The length of the root or 0 if the path is relative.
 *
 * SEE ALSO:
 *    OS_IsAbsPath()
 ******************************************************************************/
size_t OS_PathRootLen(const std::string &Path)
{
    return RootLen(FixSeps(Path));
}

/*******************************************************************************
 * NAME:
 *    OS_NormPath
 *
 * SYNOPSIS:
 *    std::string OS_NormPath(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The path to normalise
 *
 * FUNCTION:
 *    Makes a path absolute, changes '\' to '/' (on Windows), and removes
 *    ".", "..", doubled '/'s, and trailing '/'s.  The root keeps its
 *    trailing '/' ("/", "C:/", "//server/share/").
 *
 *    Symlinks are not followed (".." just removes the last name).
 *
 * RETURNS:
 *    The normalised path ("" if 'Path' is "").
 *
 * SEE ALSO:
 *
 ******************************************************************************/
std::string OS_NormPath(const std::string &Path)
{
    std::vector<std::string> Parts;
    std::string Abs;
    std::string Root;
    std::string Part;
    std::string Ret;
    size_t Len;
    size_t Start;
    size_t End;
    unsigned int r;

    Abs=AbsPath(Path);
    if(Abs.empty())
        return "";
    Len=RootLen(Abs);
    Root=RootOf(Abs,Len);

    Start=Len;
    while(Start<=Abs.size())
    {
        End=Abs.find('/',Start);
        if(End==std::string::npos)
            End=Abs.size();
        Part=Abs.substr(Start,End-Start);
        Start=End+1;

        if(Part.empty() || Part==".")
            continue;
        if(Part=="..")
        {
            if(!Parts.empty() && Parts.back()!="..")
                Parts.pop_back();
            else if(Root.empty())
                Parts.push_back(Part);
            /* else ".." at the root stays at the root */
            continue;
        }
        Parts.push_back(Part);
    }

    Ret=Root;
    for(r=0;r<Parts.size();r++)
    {
        if(r>0)
            Ret+="/";
        Ret+=Parts[r];
    }
    if(Ret.empty())
        Ret=".";
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    OS_DirName
 *
 * SYNOPSIS:
 *    std::string OS_DirName(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The path to get the directory of
 *
 * FUNCTION:
 *    Gets the directory part of a path ("/a/b" -> "/a", "/a" -> "/",
 *    "//srv/share/a" -> "//srv/share/").  The directory of a root is the
 *    root.
 *
 * RETURNS:
 *    The directory ("" for a relative path with no directory).
 *
 * SEE ALSO:
 *    OS_BaseName()
 ******************************************************************************/
std::string OS_DirName(const std::string &Path)
{
    std::string Str;
    size_t Len;
    size_t Pos;

    Str=FixSeps(Path);
    Len=RootLen(Str);
    while(Str.size()>Len && Str.back()=='/')
        Str.erase(Str.size()-1);
    if(Str.size()<=Len)
        return RootOf(Str,Len);

    Pos=Str.find_last_of('/');
    if(Pos==std::string::npos || Pos<Len)
        return RootOf(Str,Len);

    Str.erase(Pos);
    while(Str.size()>Len && Str.back()=='/')
        Str.erase(Str.size()-1);
    if(Str.size()<=Len)
        return RootOf(Str,Len);
    return Str;
}

/*******************************************************************************
 * NAME:
 *    OS_BaseName
 *
 * SYNOPSIS:
 *    std::string OS_BaseName(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The path to get the name from
 *
 * FUNCTION:
 *    Gets the last name in a path ("/a/b.txt" -> "b.txt", "/a/b/" -> "b").
 *
 * RETURNS:
 *    The name ("" for a root).
 *
 * SEE ALSO:
 *    OS_DirName()
 ******************************************************************************/
std::string OS_BaseName(const std::string &Path)
{
    std::string Str;
    size_t Len;
    size_t Pos;

    Str=FixSeps(Path);
    Len=RootLen(Str);
    while(Str.size()>Len && Str.back()=='/')
        Str.erase(Str.size()-1);
    if(Str.size()<=Len)
        return "";

    Pos=Str.find_last_of('/');
    if(Pos==std::string::npos || Pos<Len)
        return Str.substr(Len);
    return Str.substr(Pos+1);
}

/*******************************************************************************
 * NAME:
 *    OS_RelPath
 *
 * SYNOPSIS:
 *    std::string OS_RelPath(const std::string &Path,const std::string &Base);
 *
 * PARAMETERS:
 *    Path [I] -- The path to make relative
 *    Base [I] -- The directory to make it relative to
 *
 * FUNCTION:
 *    Gets a path relative to a directory.  Both paths should already be
 *    normalised (OS_NormPath()).
 *
 * RETURNS:
 *    The relative path, "." if they are the same, or 'Path' (unchanged) if
 *    it isn't inside 'Base'.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
std::string OS_RelPath(const std::string &Path,const std::string &Base)
{
    std::string P;
    std::string B;
    size_t Len;

    P=FixSeps(Path);
    B=FixSeps(Base);
    Len=RootLen(B);
    while(B.size()>Len && B.back()=='/')
        B.erase(B.size()-1);
    while(P.size()>Len && P.back()=='/')
        P.erase(P.size()-1);

    if(P==B)
        return ".";
    if(B.empty() || B.back()!='/')
        B+="/";
    if(P.compare(0,B.size(),B)==0)
        return P.substr(B.size());
    return Path;
}

/*******************************************************************************
 * NAME:
 *    FixSeps
 *
 * SYNOPSIS:
 *    static std::string FixSeps(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The path to fix
 *
 * FUNCTION:
 *    Changes '\' to '/' when using the Windows rules (on POSIX '\' is a
 *    normal character in a name).
 *
 * RETURNS:
 *    The path with only '/' separators.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static std::string FixSeps(const std::string &Path)
{
    std::string Ret;
    size_t r;

    Ret=Path;
    if(m_WinPaths)
    {
        for(r=0;r<Ret.size();r++)
            if(Ret[r]=='\\')
                Ret[r]='/';
    }
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    RootLen
 *
 * SYNOPSIS:
 *    static size_t RootLen(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The path (with '/' separators)
 *
 * FUNCTION:
 *    Gets the length of the root part of a path.  On Windows "/foo" and
 *    "C:foo" are relative (to the current drive / the current directory
 *    on drive C).
 *
 * RETURNS:
 *    The length of the root (including the '/' after it) or 0 if the path
 *    is relative.
 *
 * SEE ALSO:
 *    OS_PathRootLen()
 ******************************************************************************/
static size_t RootLen(const std::string &Path)
{
    std::string Rest;
    size_t Pos;

    if(!m_WinPaths)
        return (!Path.empty() && Path[0]=='/')?1:0;

    /* "//?/..." and "//./..." (long paths and devices) */
    if(Path.compare(0,4,"//?/")==0 || Path.compare(0,4,"//./")==0)
    {
        Rest=Path.substr(4);
        if(Rest.size()>=4 && toupper((unsigned char)Rest[0])=='U' &&
                toupper((unsigned char)Rest[1])=='N' &&
                toupper((unsigned char)Rest[2])=='C' && Rest[3]=='/')
        {
            return 8+UNCRootLen(Rest.substr(4));
        }
        if(Rest.size()>=2 && isalpha((unsigned char)Rest[0]) && Rest[1]==':')
            return (Rest.size()>=3 && Rest[2]=='/')?7:6;
        Pos=Rest.find('/');
        if(Pos==std::string::npos)
            return Path.size();
        return 4+Pos+1;
    }

    /* "//server/share/" */
    if(Path.size()>2 && Path[0]=='/' && Path[1]=='/' && Path[2]!='/')
        return 2+UNCRootLen(Path.substr(2));

    /* "C:/" */
    if(Path.size()>=3 && isalpha((unsigned char)Path[0]) && Path[1]==':' &&
            Path[2]=='/')
    {
        return 3;
    }
    return 0;
}

/*******************************************************************************
 * NAME:
 *    UNCRootLen
 *
 * SYNOPSIS:
 *    static size_t UNCRootLen(const std::string &Rest);
 *
 * PARAMETERS:
 *    Rest [I] -- The part of a UNC path after the "//" ("server/share/x")
 *
 * FUNCTION:
 *    Gets the length of the "server/share/" part of a UNC path.
 *
 * RETURNS:
 *    The length (including the '/' after the share if there is one).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static size_t UNCRootLen(const std::string &Rest)
{
    size_t Server;
    size_t Share;

    Server=Rest.find('/');
    if(Server==std::string::npos)
        return Rest.size();
    Share=Rest.find('/',Server+1);
    if(Share==std::string::npos)
        return Rest.size();
    return Share+1;
}

/*******************************************************************************
 * NAME:
 *    RootOf
 *
 * SYNOPSIS:
 *    static std::string RootOf(const std::string &Path,size_t Len);
 *
 * PARAMETERS:
 *    Path [I] -- The path
 *    Len [I] -- The length of the root (from RootLen())
 *
 * FUNCTION:
 *    Gets the root of a path, always ending in '/' ("//srv/share" ->
 *    "//srv/share/").
 *
 * RETURNS:
 *    The root or "" for a relative path.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static std::string RootOf(const std::string &Path,size_t Len)
{
    std::string Root;

    if(Len==0)
        return "";
    Root=Path.substr(0,Len);
    if(Root.back()!='/')
        Root+="/";
    return Root;
}

/*******************************************************************************
 * NAME:
 *    AbsPath
 *
 * SYNOPSIS:
 *    static std::string AbsPath(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The path to make absolute
 *
 * FUNCTION:
 *    Makes a path absolute by adding the current directory if needed.  On
 *    Windows "/foo" uses the root of the current directory, and "C:foo"
 *    is taken as "C:/foo" (unless C: is the current drive).
 *
 * RETURNS:
 *    The absolute path with '/' separators ("" if 'Path' is "").
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static std::string AbsPath(const std::string &Path)
{
    std::string Str;
    std::string Cwd;
    size_t CwdRoot;

    Str=FixSeps(Path);
    if(Str.empty() || RootLen(Str)>0)
        return Str;

    Cwd=FixSeps(m_GetCwd());
    if(Cwd.empty())
        return Str;
    CwdRoot=RootLen(Cwd);

    if(m_WinPaths)
    {
        /* "/foo" (the root of the current drive or share) */
        if(Str[0]=='/')
            return RootOf(Cwd,CwdRoot)+Str.substr(1);

        /* "C:foo" */
        if(Str.size()>=2 && isalpha((unsigned char)Str[0]) && Str[1]==':')
        {
            if(CwdRoot==3 &&
                    toupper((unsigned char)Cwd[0])==
                    toupper((unsigned char)Str[0]))
            {
                return Cwd+"/"+Str.substr(2);
            }
            return Str.substr(0,2)+"/"+Str.substr(2);
        }
    }
    return Cwd+"/"+Str;
}

/*******************************************************************************
 * NAME:
 *    GetCwd
 *
 * SYNOPSIS:
 *    static std::string GetCwd(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets the current directory.
 *
 * RETURNS:
 *    The current directory with '/' separators ("" on error).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static std::string GetCwd(void)
{
    std::filesystem::path Cwd;
    std::error_code EC;

    Cwd=std::filesystem::current_path(EC);
    if(EC)
        return "";
    return OS_PathStr(Cwd);
}
