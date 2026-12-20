/*******************************************************************************
 * FILENAME:
 *    Win_File.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Windows version of the OS file functions.  All the
 *    paths we get are UTF-8 and are converted to UTF-16 so the wide (W)
 *    versions of the API can be used (the ANSI versions can't handle
 *    names outside the current code page).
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
#include "OS/Win/Win_Str.h"
#include <algorithm>
#include <stdlib.h>
#include <system_error>
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

/*** DEFINES                  ***/
/* 100ns ticks between 1601-01-01 (FILETIME) and 1970-01-01 (unix epoch) */
#define FILETIME_TO_UNIX_EPOCH          116444736000000000LL

/* How many random names we try before giving up making a temp file */
#define TEMP_FILE_TRIES                 100

/* If this file is next to weld.exe then we are the portable version */
#define PORTABLE_FILENAME               "Portable.cfg"

/* The longest path Windows supports (in wchar_t's) */
#define MAX_LONG_PATH                   32768

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/
static bool DoStat(const std::string &Path,OSStatInfo &Info,bool FollowLinks);
static int64_t FileTimeToUnixNS(const FILETIME &FT);
static std::string GetEnvUTF8(const wchar_t *Name);
static std::string GetPortableDir(void);

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    OS_Stat
 *
 * SYNOPSIS:
 *    bool OS_Stat(const std::string &Path,OSStatInfo &Info);
 *    bool OS_LStat(const std::string &Path,OSStatInfo &Info);
 *
 * PARAMETERS:
 *    Path [I] -- The path to get info about
 *    Info [O] -- The info about the file
 *
 * FUNCTION:
 *    Gets info about a file.  OS_Stat() follows symlinks, OS_LStat() does
 *    not.
 *
 *    Windows doesn't have unix permissions, so Mode is made from the read
 *    only attribute (0444 or 0666, plus 0111 for directories).  Dev is the
 *    volume serial number and Inode is the NTFS file index, which together
 *    work like the unix versions for finding the same file.
 *
 * RETURNS:
 *    true -- Info was filled in
 *    false -- The file doesn't exist or couldn't be read
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool OS_Stat(const std::string &Path,OSStatInfo &Info)
{
    return DoStat(Path,Info,true);
}

bool OS_LStat(const std::string &Path,OSStatInfo &Info)
{
    return DoStat(Path,Info,false);
}

/*******************************************************************************
 * NAME:
 *    DoStat
 *
 * SYNOPSIS:
 *    static bool DoStat(const std::string &Path,OSStatInfo &Info,
 *            bool FollowLinks);
 *
 * PARAMETERS:
 *    Path [I] -- The path to get info about
 *    Info [O] -- The info about the file
 *    FollowLinks [I] -- Get info about the target of a symlink (true) or
 *                       the link it self (false)
 *
 * FUNCTION:
 *    Does the work for OS_Stat() and OS_LStat().
 *
 * RETURNS:
 *    true -- Info was filled in
 *    false -- There was an error
 *
 * SEE ALSO:
 *    OS_Stat()
 ******************************************************************************/
static bool DoStat(const std::string &Path,OSStatInfo &Info,bool FollowLinks)
{
    std::wstring WPath;
    HANDLE Handle;
    BY_HANDLE_FILE_INFORMATION HInfo;
    WIN32_FILE_ATTRIBUTE_DATA AData;
    DWORD Flags;
    DWORD Attribs;

    WPath=Win_NativePath(Path);
    if(WPath.empty())
    {
        SetLastError(ERROR_PATH_NOT_FOUND);
        return false;
    }

    Info.Dev=0;
    Info.Inode=0;

    /* FILE_FLAG_BACKUP_SEMANTICS is needed to open directories */
    Flags=FILE_FLAG_BACKUP_SEMANTICS;
    if(!FollowLinks)
        Flags|=FILE_FLAG_OPEN_REPARSE_POINT;

    /* We only ask for the attributes, so this works on files that are
       open in other programs */
    Handle=CreateFileW(WPath.c_str(),0,
            FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,
            OPEN_EXISTING,Flags,NULL);
    if(Handle!=INVALID_HANDLE_VALUE)
    {
        if(!GetFileInformationByHandle(Handle,&HInfo))
        {
            CloseHandle(Handle);
            return false;
        }
        CloseHandle(Handle);
        Attribs=HInfo.dwFileAttributes;
        Info.Size=((int64_t)HInfo.nFileSizeHigh<<32)|HInfo.nFileSizeLow;
        Info.MTimeNS=FileTimeToUnixNS(HInfo.ftLastWriteTime);
        Info.Dev=HInfo.dwVolumeSerialNumber;
        Info.Inode=((uint64_t)HInfo.nFileIndexHigh<<32)|
                HInfo.nFileIndexLow;
    }
    else
    {
        /* Some files (like the page file) can't be opened at all, so fall
           back to just the attributes */
        if(!GetFileAttributesExW(WPath.c_str(),GetFileExInfoStandard,&AData))
            return false;
        Attribs=AData.dwFileAttributes;

        /* A link Windows can't follow (like a Linux symlink seen through
           \\wsl.localhost) is a broken link, which stat() fails on */
        if(FollowLinks && (Attribs&FILE_ATTRIBUTE_REPARSE_POINT))
        {
            SetLastError(ERROR_CANT_ACCESS_FILE);
            return false;
        }
        Info.Size=((int64_t)AData.nFileSizeHigh<<32)|AData.nFileSizeLow;
        Info.MTimeNS=FileTimeToUnixNS(AData.ftLastWriteTime);
    }

    Info.IsLink=!FollowLinks && (Attribs&FILE_ATTRIBUTE_REPARSE_POINT)!=0;
    Info.IsDir=(Attribs&FILE_ATTRIBUTE_DIRECTORY)!=0;
    Info.IsReg=!Info.IsDir && !Info.IsLink &&
            (Attribs&FILE_ATTRIBUTE_DEVICE)==0;
    if(Info.IsDir)
        Info.Size=0;
    Info.MTime=(double)(Info.MTimeNS/1000000000LL)+
            (double)(Info.MTimeNS%1000000000LL)/1e9;
    Info.Mode=(Attribs&FILE_ATTRIBUTE_READONLY)?0444:0666;
    if(Info.IsDir)
        Info.Mode|=0111;
    return true;
}

/*******************************************************************************
 * NAME:
 *    FileTimeToUnixNS
 *
 * SYNOPSIS:
 *    static int64_t FileTimeToUnixNS(const FILETIME &FT);
 *
 * PARAMETERS:
 *    FT [I] -- The Windows file time
 *
 * FUNCTION:
 *    Converts a Windows FILETIME (100ns ticks since 1601) to nano seconds
 *    since the unix epoch.
 *
 * RETURNS:
 *    The time in nano seconds since 1970-01-01 UTC.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static int64_t FileTimeToUnixNS(const FILETIME &FT)
{
    int64_t Ticks;

    Ticks=((int64_t)FT.dwHighDateTime<<32)|FT.dwLowDateTime;
    return (Ticks-FILETIME_TO_UNIX_EPOCH)*100;
}

/*******************************************************************************
 * NAME:
 *    OS_ReadLink
 *
 * SYNOPSIS:
 *    std::string OS_ReadLink(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The symlink to read
 *
 * FUNCTION:
 *    Gets where a symlink points.
 *
 * RETURNS:
 *    The target of the link or "" if this isn't a link.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
std::string OS_ReadLink(const std::string &Path)
{
    std::error_code EC;
    std::filesystem::path Target;

    Target=std::filesystem::read_symlink(OS_Path(Path),EC);
    if(EC)
        return "";
    return OS_PathStr(Target);
}

/*******************************************************************************
 * NAME:
 *    OS_ReadWholeFile
 *
 * SYNOPSIS:
 *    bool OS_ReadWholeFile(const std::string &Path,std::string &Data);
 *
 * PARAMETERS:
 *    Path [I] -- The file to read
 *    Data [O] -- The contents of the file
 *
 * FUNCTION:
 *    Reads a whole file into memory.
 *
 * RETURNS:
 *    true -- The file was read
 *    false -- There was an error.  See OS_GetLastErrorString().
 *
 * SEE ALSO:
 *    OS_WriteWholeFile()
 ******************************************************************************/
bool OS_ReadWholeFile(const std::string &Path,std::string &Data)
{
    HANDLE Handle;
    char Buff[65536];
    DWORD Bytes;
    bool Ret;

    Data.clear();
    Handle=CreateFileW(Win_NativePath(Path).c_str(),GENERIC_READ,
            FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,
            OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(Handle==INVALID_HANDLE_VALUE)
        return false;

    Ret=true;
    for(;;)
    {
        if(!ReadFile(Handle,Buff,sizeof(Buff),&Bytes,NULL))
        {
            Ret=false;
            break;
        }
        if(Bytes==0)
            break;
        Data.append(Buff,Bytes);
    }
    CloseHandle(Handle);
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    OS_WriteWholeFile
 *
 * SYNOPSIS:
 *    bool OS_WriteWholeFile(const std::string &Path,const std::string &Data);
 *
 * PARAMETERS:
 *    Path [I] -- The file to write
 *    Data [I] -- The new contents of the file
 *
 * FUNCTION:
 *    Replaces the contents of a file (creating it if needed).
 *
 * RETURNS:
 *    true -- The file was written
 *    false -- There was an error.  See OS_GetLastErrorString().
 *
 * SEE ALSO:
 *    OS_ReadWholeFile()
 ******************************************************************************/
bool OS_WriteWholeFile(const std::string &Path,const std::string &Data)
{
    HANDLE Handle;
    DWORD Wrote;
    size_t Done;
    DWORD Chunk;
    bool Ret;
    DWORD Err;

    Handle=CreateFileW(Win_NativePath(Path).c_str(),GENERIC_WRITE,
            FILE_SHARE_READ,NULL,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
    if(Handle==INVALID_HANDLE_VALUE)
        return false;

    Ret=true;
    Done=0;
    while(Done<Data.size())
    {
        Chunk=(DWORD)std::min<size_t>(Data.size()-Done,1024*1024);
        if(!WriteFile(Handle,Data.data()+Done,Chunk,&Wrote,NULL) ||
                Wrote==0)
        {
            Ret=false;
            break;
        }
        Done+=Wrote;
    }

    /* Keep the write error (CloseHandle() may change it) */
    Err=GetLastError();
    if(!CloseHandle(Handle))
        Ret=false;
    else if(!Ret)
        SetLastError(Err);
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    OS_MakeTempFile
 *
 * SYNOPSIS:
 *    std::string OS_MakeTempFile(const std::string &Prefix,
 *            const std::string &Suffix,const std::string &Data);
 *
 * PARAMETERS:
 *    Prefix [I] -- The start of the file name
 *    Suffix [I] -- The end of the file name (normally the extension)
 *    Data [I] -- What to write in the file
 *
 * FUNCTION:
 *    Makes a new file with a unique name in the temp directory and writes
 *    'Data' into it.
 *
 * RETURNS:
 *    The path to the new file or "" if there was an error.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
std::string OS_MakeTempFile(const std::string &Prefix,
        const std::string &Suffix,const std::string &Data)
{
    static const char Chars[]="abcdefghijklmnopqrstuvwxyz0123456789";
    wchar_t TmpDir[MAX_PATH+2];
    DWORD Len;
    std::string Dir;
    std::string Name;
    HANDLE Handle;
    DWORD Wrote;
    uint64_t Seed;
    int Try;
    int c;

    Len=GetTempPathW(MAX_PATH+1,TmpDir);
    if(Len==0 || Len>MAX_PATH+1)
        return "";
    Dir=OS_PathStr(OS_Path(Win_WideToUTF8(std::wstring(TmpDir,Len))));
    if(!Dir.empty() && Dir.back()!='/')
        Dir+="/";

    Seed=GetTickCount64()^((uint64_t)GetCurrentProcessId()<<32)^
            (uint64_t)(uintptr_t)&Seed;
    for(Try=0;Try<TEMP_FILE_TRIES;Try++)
    {
        Name=Dir+Prefix+"-";
        for(c=0;c<6;c++)
        {
            Seed=Seed*6364136223846793005ULL+1442695040888963407ULL;
            Name+=Chars[(Seed>>33)%(sizeof(Chars)-1)];
        }
        Name+=Suffix;

        Handle=CreateFileW(Win_NativePath(Name).c_str(),GENERIC_WRITE,
                FILE_SHARE_READ,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
        if(Handle!=INVALID_HANDLE_VALUE)
            break;
        if(GetLastError()!=ERROR_FILE_EXISTS)
            return "";
    }
    if(Try==TEMP_FILE_TRIES)
        return "";

    if(!Data.empty() &&
            !WriteFile(Handle,Data.data(),(DWORD)Data.size(),&Wrote,NULL))
    {
        CloseHandle(Handle);
        OS_DeleteFile(Name);
        return "";
    }
    CloseHandle(Handle);
    return Name;
}

/*******************************************************************************
 * NAME:
 *    OS_GetConfigDir
 *
 * SYNOPSIS:
 *    std::string OS_GetConfigDir(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets the directory where we keep our settings (%APPDATA%/weld).  The
 *    directory is made if needed.
 *
 *    The portable version keeps its settings in the directory weld.exe is
 *    in instead.
 *
 * RETURNS:
 *    The config directory.
 *
 * SEE ALSO:
 *    GetPortableDir()
 ******************************************************************************/
std::string OS_GetConfigDir(void)
{
    std::string Dir;

    Dir=GetPortableDir();
    if(!Dir.empty())
        return Dir;

    Dir=GetEnvUTF8(L"APPDATA");
    if(Dir.empty())
        Dir=OS_GetHomeDir()+"/AppData/Roaming";
    Dir+="/weld";
    CreateDirectoryW(Win_NativePath(Dir).c_str(),NULL);
    return Dir;
}

/*******************************************************************************
 * NAME:
 *    OS_GetHomeDir
 *
 * SYNOPSIS:
 *    std::string OS_GetHomeDir(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets the user's home directory (%USERPROFILE%).
 *
 * RETURNS:
 *    The home directory.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
std::string OS_GetHomeDir(void)
{
    std::string Home;

    Home=GetEnvUTF8(L"USERPROFILE");
    if(Home.empty())
        Home=GetEnvUTF8(L"HOMEDRIVE")+GetEnvUTF8(L"HOMEPATH");
    if(Home.empty())
        return "C:/";
    return Home;
}

/*******************************************************************************
 * NAME:
 *    GetEnvUTF8
 *
 * SYNOPSIS:
 *    static std::string GetEnvUTF8(const wchar_t *Name);
 *
 * PARAMETERS:
 *    Name [I] -- The name of the environment variable
 *
 * FUNCTION:
 *    Gets an environment variable as a UTF-8 path with '/' separators.
 *
 * RETURNS:
 *    The value or "" if it isn't set.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static std::string GetEnvUTF8(const wchar_t *Name)
{
    std::wstring Value;
    DWORD Len;

    Len=GetEnvironmentVariableW(Name,NULL,0);
    if(Len==0)
        return "";
    Value.resize(Len);
    Len=GetEnvironmentVariableW(Name,&Value[0],Len);
    Value.resize(Len);
    return OS_PathStr(OS_Path(Win_WideToUTF8(Value)));
}

/*******************************************************************************
 * NAME:
 *    GetPortableDir
 *
 * SYNOPSIS:
 *    static std::string GetPortableDir(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Checks if this is the portable version (there is a "Portable.cfg" file
 *    in the same directory as weld.exe) and gets the directory weld.exe is
 *    in.
 *
 * RETURNS:
 *    The directory weld.exe is in, or "" if this isn't the portable version.
 *
 * SEE ALSO:
 *    OS_GetConfigDir()
 ******************************************************************************/
static std::string GetPortableDir(void)
{
    OSStatInfo Info;
    std::wstring ExeName;
    std::string Dir;
    DWORD Len;

    ExeName.resize(MAX_LONG_PATH);
    Len=GetModuleFileNameW(NULL,&ExeName[0],(DWORD)ExeName.size());
    if(Len==0 || Len>=ExeName.size())
        return "";
    ExeName.resize(Len);

    Dir=OS_DirName(Win_WideToUTF8(ExeName));
    if(!OS_Stat(Dir+"/" PORTABLE_FILENAME,Info) || !Info.IsReg)
        return "";
    return Dir;
}

/*******************************************************************************
 * NAME:
 *    OS_GetLastErrorString
 *
 * SYNOPSIS:
 *    std::string OS_GetLastErrorString(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets the message for the last error from one of the OS functions.
 *
 * RETURNS:
 *    The error message.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
std::string OS_GetLastErrorString(void)
{
    return Win_ErrorString(GetLastError());
}

/*******************************************************************************
 * NAME:
 *    OS_PathSep
 *
 * SYNOPSIS:
 *    std::string OS_PathSep(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets the path separator we use.  This is '/' on Windows too (the
 *    Windows API accepts it, and the version control programs output it).
 *
 * RETURNS:
 *    The separator.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
std::string OS_PathSep(void)
{
    return "/";
}

/*******************************************************************************
 * NAME:
 *    OS_DeleteFile
 *
 * SYNOPSIS:
 *    bool OS_DeleteFile(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The file to delete
 *
 * FUNCTION:
 *    Deletes a file (not a directory).  Windows won't delete read only
 *    files, so the read only attribute is cleared first if needed (this
 *    matches unix where only the directory permissions matter).
 *
 * RETURNS:
 *    true -- The file was deleted
 *    false -- There was an error.  See OS_GetLastErrorString().
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool OS_DeleteFile(const std::string &Path)
{
    std::wstring WPath;
    DWORD Attribs;

    WPath=Win_NativePath(Path);
    if(DeleteFileW(WPath.c_str()))
        return true;
    if(GetLastError()!=ERROR_ACCESS_DENIED)
        return false;

    Attribs=GetFileAttributesW(WPath.c_str());
    if(Attribs==INVALID_FILE_ATTRIBUTES ||
            (Attribs&FILE_ATTRIBUTE_READONLY)==0)
    {
        SetLastError(ERROR_ACCESS_DENIED);
        return false;
    }
    SetFileAttributesW(WPath.c_str(),Attribs&~FILE_ATTRIBUTE_READONLY);
    return DeleteFileW(WPath.c_str())!=0;
}

/*******************************************************************************
 * NAME:
 *    OS_SetReadOnly
 *
 * SYNOPSIS:
 *    bool OS_SetReadOnly(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The file to change
 *
 * FUNCTION:
 *    Makes a file read only.
 *
 * RETURNS:
 *    true -- The file is now read only
 *    false -- There was an error.  See OS_GetLastErrorString().
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool OS_SetReadOnly(const std::string &Path)
{
    std::wstring WPath;
    DWORD Attribs;

    WPath=Win_NativePath(Path);
    Attribs=GetFileAttributesW(WPath.c_str());
    if(Attribs==INVALID_FILE_ATTRIBUTES)
        return false;
    return SetFileAttributesW(WPath.c_str(),
            Attribs|FILE_ATTRIBUTE_READONLY)!=0;
}
