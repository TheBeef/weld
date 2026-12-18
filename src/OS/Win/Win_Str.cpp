/*******************************************************************************
 * FILENAME:
 *    Win_Str.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the string helpers used inside the Windows OS layer
 *    (UTF-8 <-> UTF-16 and error messages).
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
#include "OS/Win/Win_Str.h"
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    Win_UTF8ToWide
 *
 * SYNOPSIS:
 *    std::wstring Win_UTF8ToWide(const std::string &Str);
 *
 * PARAMETERS:
 *    Str [I] -- The UTF-8 string to convert
 *
 * FUNCTION:
 *    Converts a UTF-8 string to UTF-16.
 *
 * RETURNS:
 *    The UTF-16 string.
 *
 * SEE ALSO:
 *    Win_WideToUTF8()
 ******************************************************************************/
std::wstring Win_UTF8ToWide(const std::string &Str)
{
    std::wstring Ret;
    int Len;

    if(Str.empty())
        return Ret;
    Len=MultiByteToWideChar(CP_UTF8,0,Str.data(),(int)Str.size(),NULL,0);
    if(Len<=0)
        return Ret;
    Ret.resize(Len);
    MultiByteToWideChar(CP_UTF8,0,Str.data(),(int)Str.size(),&Ret[0],Len);
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    Win_WideToUTF8
 *
 * SYNOPSIS:
 *    std::string Win_WideToUTF8(const std::wstring &Str);
 *
 * PARAMETERS:
 *    Str [I] -- The UTF-16 string to convert
 *
 * FUNCTION:
 *    Converts a UTF-16 string to UTF-8.
 *
 * RETURNS:
 *    The UTF-8 string.
 *
 * SEE ALSO:
 *    Win_UTF8ToWide()
 ******************************************************************************/
std::string Win_WideToUTF8(const std::wstring &Str)
{
    std::string Ret;
    int Len;

    if(Str.empty())
        return Ret;
    Len=WideCharToMultiByte(CP_UTF8,0,Str.data(),(int)Str.size(),NULL,0,
            NULL,NULL);
    if(Len<=0)
        return Ret;
    Ret.resize(Len);
    WideCharToMultiByte(CP_UTF8,0,Str.data(),(int)Str.size(),&Ret[0],Len,
            NULL,NULL);
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    Win_NativePath
 *
 * SYNOPSIS:
 *    std::wstring Win_NativePath(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The UTF-8 path (with '/' or '\' separators)
 *
 * FUNCTION:
 *    Converts one of our paths to a UTF-16 path with '\' separators, ready
 *    to pass to the Windows API.
 *
 * RETURNS:
 *    The native path.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
std::wstring Win_NativePath(const std::string &Path)
{
    std::wstring Ret;
    size_t r;

    Ret=Win_UTF8ToWide(Path);
    for(r=0;r<Ret.size();r++)
        if(Ret[r]==L'/')
            Ret[r]=L'\\';
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    Win_ErrorString
 *
 * SYNOPSIS:
 *    std::string Win_ErrorString(unsigned long ErrorCode);
 *
 * PARAMETERS:
 *    ErrorCode [I] -- The error code (from GetLastError())
 *
 * FUNCTION:
 *    Gets the text for a Windows error code.
 *
 * RETURNS:
 *    The error message in UTF-8.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
std::string Win_ErrorString(unsigned long ErrorCode)
{
    wchar_t *Buff;
    DWORD Len;
    std::string Ret;

    Buff=NULL;
    Len=FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER|
            FORMAT_MESSAGE_FROM_SYSTEM|FORMAT_MESSAGE_IGNORE_INSERTS,NULL,
            ErrorCode,0,(LPWSTR)&Buff,0,NULL);
    if(Len==0 || Buff==NULL)
        return "Error "+std::to_string(ErrorCode);
    Ret=Win_WideToUTF8(std::wstring(Buff,Len));
    LocalFree(Buff);

    /* Remove the trailing new line FormatMessage adds */
    while(!Ret.empty() && (Ret.back()=='\n' || Ret.back()=='\r' ||
            Ret.back()==' ' || Ret.back()=='.'))
    {
        Ret.erase(Ret.size()-1);
    }
    return Ret;
}
