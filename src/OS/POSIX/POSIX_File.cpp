/*******************************************************************************
 * FILENAME:
 *    POSIX_File.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the POSIX (Linux / macOS / BSD) version of the OS file
 *    functions.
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
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/
static void FillStat(const struct stat &St,OSStatInfo &Info);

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
 * RETURNS:
 *    true -- Info was filled in
 *    false -- The file could not be found / read
 *
 * SEE ALSO:
 *    OS_ReadLink()
 ******************************************************************************/
bool OS_Stat(const std::string &Path,OSStatInfo &Info)
{
    struct stat St;

    if(stat(Path.c_str(),&St)!=0)
        return false;
    FillStat(St,Info);
    return true;
}

bool OS_LStat(const std::string &Path,OSStatInfo &Info)
{
    struct stat St;

    if(lstat(Path.c_str(),&St)!=0)
        return false;
    FillStat(St,Info);
    return true;
}

/*******************************************************************************
 * NAME:
 *    FillStat
 *
 * SYNOPSIS:
 *    static void FillStat(const struct stat &St,OSStatInfo &Info);
 *
 * PARAMETERS:
 *    St [I] -- The POSIX stat info
 *    Info [O] -- The info to fill in
 *
 * FUNCTION:
 *    Converts POSIX stat info into our info struct.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    OS_Stat()
 ******************************************************************************/
static void FillStat(const struct stat &St,OSStatInfo &Info)
{
    Info.IsDir=S_ISDIR(St.st_mode);
    Info.IsReg=S_ISREG(St.st_mode);
    Info.IsLink=S_ISLNK(St.st_mode);
    Info.Size=St.st_size;
    Info.Mode=St.st_mode&07777;
    Info.Dev=St.st_dev;
    Info.Inode=St.st_ino;
    Info.MTimeNS=(int64_t)St.st_mtim.tv_sec*1000000000LL+St.st_mtim.tv_nsec;
    Info.MTime=(double)St.st_mtim.tv_sec+St.st_mtim.tv_nsec/1e9;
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
 *    The target of the link or an empty string if it is not a link.
 *
 * SEE ALSO:
 *    OS_LStat()
 ******************************************************************************/
std::string OS_ReadLink(const std::string &Path)
{
    char Buff[4096];
    ssize_t Len;

    Len=readlink(Path.c_str(),Buff,sizeof(Buff)-1);
    if(Len<0)
        return "";
    Buff[Len]=0;
    return Buff;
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
 *    false -- There was an error (see OS_GetLastErrorString())
 *
 * SEE ALSO:
 *    OS_WriteWholeFile()
 ******************************************************************************/
bool OS_ReadWholeFile(const std::string &Path,std::string &Data)
{
    FILE *fh;
    char Buff[65536];
    size_t Bytes;
    bool Ret;

    Data.clear();
    fh=fopen(Path.c_str(),"rb");
    if(fh==NULL)
        return false;
    Ret=true;
    while((Bytes=fread(Buff,1,sizeof(Buff),fh))>0)
        Data.append(Buff,Bytes);
    if(ferror(fh))
        Ret=false;
    fclose(fh);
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
 *    Data [I] -- What to write
 *
 * FUNCTION:
 *    Writes a whole file, replacing anything that was there.
 *
 * RETURNS:
 *    true -- The file was written
 *    false -- There was an error (see OS_GetLastErrorString())
 *
 * SEE ALSO:
 *    OS_ReadWholeFile()
 ******************************************************************************/
bool OS_WriteWholeFile(const std::string &Path,const std::string &Data)
{
    FILE *fh;
    bool Ret;

    fh=fopen(Path.c_str(),"wb");
    if(fh==NULL)
        return false;
    Ret=(fwrite(Data.data(),1,Data.size(),fh)==Data.size());
    if(fclose(fh)!=0)
        Ret=false;
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    OS_MakeTempFile
 *
 * SYNOPSIS:
 *    std::string OS_MakeTempFile(const std::string &Prefix,
 *          const std::string &Suffix,const std::string &Data);
 *
 * PARAMETERS:
 *    Prefix [I] -- The start of the temp file's name
 *    Suffix [I] -- The end of the file name (for example ".c")
 *    Data [I] -- What to write into the file
 *
 * FUNCTION:
 *    Makes a new temp file with some data in it.  The caller is
 *    responsible for deleting it.
 *
 * RETURNS:
 *    The path to the temp file or an empty string on error.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
std::string OS_MakeTempFile(const std::string &Prefix,
        const std::string &Suffix,const std::string &Data)
{
    std::string Dir;
    std::string Template;
    std::vector<char> Buff;
    const char *Tmp;
    int fd;
    size_t Done;
    ssize_t Wrote;

    Tmp=getenv("TMPDIR");
    Dir=(Tmp!=NULL && *Tmp!=0)?Tmp:"/tmp";
    Template=Dir+"/"+Prefix+"-XXXXXX"+Suffix;
    Buff.assign(Template.begin(),Template.end());
    Buff.push_back(0);
    fd=mkstemps(Buff.data(),Suffix.size());
    if(fd<0)
        return "";

    Done=0;
    while(Done<Data.size())
    {
        Wrote=write(fd,Data.data()+Done,Data.size()-Done);
        if(Wrote<=0)
            break;
        Done+=Wrote;
    }
    close(fd);
    return std::string(Buff.data());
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
 *    Gets the directory to store our settings in (the XDG config dir).
 *    The directory is made if it doesn't exist.
 *
 * RETURNS:
 *    The path to the config directory (with no trailing /).
 *
 * SEE ALSO:
 *    OS_GetHomeDir()
 ******************************************************************************/
std::string OS_GetConfigDir(void)
{
    const char *XDG;
    std::string Dir;

    XDG=getenv("XDG_CONFIG_HOME");
    if(XDG!=NULL && *XDG!=0)
        Dir=XDG;
    else
        Dir=OS_GetHomeDir()+"/.config";
    mkdir(Dir.c_str(),0700);
    Dir+="/weld";
    mkdir(Dir.c_str(),0700);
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
 *    Gets the user's home directory.
 *
 * RETURNS:
 *    The home directory.
 *
 * SEE ALSO:
 *    OS_GetConfigDir()
 ******************************************************************************/
std::string OS_GetHomeDir(void)
{
    const char *Home;

    Home=getenv("HOME");
    if(Home==NULL)
        return "/";
    return Home;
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
 *    Gets a readable version of the last OS error.
 *
 * RETURNS:
 *    The error message.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
std::string OS_GetLastErrorString(void)
{
    return strerror(errno);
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
 *    Gets the path separator for this OS.
 *
 * RETURNS:
 *    The path separator.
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
 *    Deletes a file (not a directory).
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
    return unlink(Path.c_str())==0;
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
 *    Makes a file read only (for everyone).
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
    return chmod(Path.c_str(),0444)==0;
}
