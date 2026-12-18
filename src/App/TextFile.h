/*******************************************************************************
 * FILENAME:
 *    TextFile.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the API for loading and saving text files.  Files are
 *    converted to UTF-8 with "\n" line endings when loaded and converted
 *    back to their original encoding and line endings when saved.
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
#ifndef __TEXTFILE_H_
#define __TEXTFILE_H_

/***  HEADER FILES TO INCLUDE          ***/
#include <string>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
typedef enum
{
    e_Newline_LF=0,
    e_Newline_CRLF,
    e_Newline_CR,
    e_NewlineMAX
} e_NewlineType;

typedef enum
{
    e_TextEnc_UTF8=0,
    e_TextEnc_UTF8BOM,
    e_TextEnc_UTF16LE,
    e_TextEnc_UTF16BE,
    e_TextEnc_Latin1,
    e_TextEncMAX
} e_TextEncType;

struct TextFileInfo
{
    e_NewlineType Newline;      // The main line ending used
    bool MixedNewlines;         // More than one line ending type was seen
    e_TextEncType Encoding;
    bool Binary;                // The file has NUL chars in it
};

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
bool LoadTextFile(const std::string &Path,std::string &Text,
        struct TextFileInfo &Info,std::string &Error);
bool SaveTextFile(const std::string &Path,const std::string &Text,
        const struct TextFileInfo &Info,std::string &Error);
void DefaultTextFileInfo(struct TextFileInfo &Info);
const char *NewlineName(e_NewlineType Newline);
const char *EncodingName(e_TextEncType Encoding);
std::u32string UTF8ToUTF32(const std::string &Str);
int UTF8CharCount(const std::string &Str,size_t Bytes);

#endif   /* end of "#ifndef __TEXTFILE_H_" */
