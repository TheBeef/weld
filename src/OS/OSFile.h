/*******************************************************************************
 * FILENAME:
 *    OSFile.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the API for operating system file functions that are
 *    not covered by std::filesystem (stat info, temp files, user dirs, and
 *    reading / writing whole files).
 *
 *    The implementation lives in a per-OS directory (for example
 *    OS/POSIX/POSIX_File.cpp or OS/Win/Win_File.cpp).
 *
 *    All paths passed to and returned from these functions are UTF-8 and
 *    use '/' as the separator on every OS (Windows accepts '/').  Use
 *    OS_Path() / OS_PathStr() to go to and from std::filesystem::path so
 *    Windows doesn't convert the path using the ANSI code page.
 *
 *    The user expects to see the OS's own separator ('\' on Windows).  Use
 *    OS_ToNativePath() on a path just before it is shown (or put in an
 *    input), and OS_FromNativePath() when a path is read from an input.
 *    Don't store the native version.
 *
 *    Don't use std::filesystem to take paths apart (parent_path(),
 *    lexically_normal(), etc).  The MinGW version doesn't know about
 *    "//server/share" roots, and turns "//wsl.localhost/Ubuntu/x" into
 *    "/wsl.localhost/Ubuntu/x".  Use OS_NormPath(), OS_DirName(),
 *    OS_BaseName(), and OS_RelPath() instead.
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
#ifndef __OSFILE_H_
#define __OSFILE_H_

/***  HEADER FILES TO INCLUDE          ***/
#include <stdint.h>
#include <filesystem>
#include <string>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
struct OSStatInfo
{
    bool IsDir;
    bool IsReg;
    bool IsLink;
    int64_t Size;
    double MTime;           // Seconds since the epoch (with fractions)
    int64_t MTimeNS;        // Nano seconds since the epoch
    uint32_t Mode;          // Permission bits (rwxrwxrwx)
    uint64_t Dev;
    uint64_t Inode;
};

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
bool OS_Stat(const std::string &Path,OSStatInfo &Info);
bool OS_LStat(const std::string &Path,OSStatInfo &Info);
std::string OS_ReadLink(const std::string &Path);
bool OS_ReadWholeFile(const std::string &Path,std::string &Data);
bool OS_WriteWholeFile(const std::string &Path,const std::string &Data);
std::string OS_MakeTempFile(const std::string &Prefix,
        const std::string &Suffix,const std::string &Data);
std::string OS_GetConfigDir(void);
std::string OS_GetHomeDir(void);
std::string OS_GetLastErrorString(void);
std::string OS_PathSep(void);
bool OS_DeleteFile(const std::string &Path);
bool OS_SetReadOnly(const std::string &Path);

/* OS/OSPath.cpp (common to all OS's) */
std::filesystem::path OS_Path(const std::string &Path);
std::string OS_PathStr(const std::filesystem::path &Path);
std::string OS_ToNativePath(const std::string &Path);
std::string OS_FromNativePath(const std::string &Path);
bool OS_IsAbsPath(const std::string &Path);
size_t OS_PathRootLen(const std::string &Path);
std::string OS_NormPath(const std::string &Path);
std::string OS_DirName(const std::string &Path);
std::string OS_BaseName(const std::string &Path);
std::string OS_RelPath(const std::string &Path,const std::string &Base);

#endif   /* end of "#ifndef __OSFILE_H_" */
