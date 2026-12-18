/*******************************************************************************
 * FILENAME:
 *    Win_Str.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the string helpers used inside the Windows OS layer.
 *    Everything outside the OS layer uses UTF-8 std::string's, but the
 *    Windows API wants UTF-16 (wchar_t) strings.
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
#ifndef __WIN_STR_H_
#define __WIN_STR_H_

/***  HEADER FILES TO INCLUDE          ***/
#include <string>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
std::wstring Win_UTF8ToWide(const std::string &Str);
std::string Win_WideToUTF8(const std::wstring &Str);
std::wstring Win_NativePath(const std::string &Path);
std::string Win_ErrorString(unsigned long ErrorCode);

#endif   /* end of "#ifndef __WIN_STR_H_" */
