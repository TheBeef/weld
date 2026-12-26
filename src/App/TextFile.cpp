/*******************************************************************************
 * FILENAME:
 *    TextFile.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file loads and saves text files, handling the encoding (UTF-8,
 *    UTF-8 with BOM, UTF-16 with BOM, or Latin-1 as a fall back) and line
 *    endings (LF, CRLF, CR).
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
#include "App/TextFile.h"
#include "VFS/VFS.h"
#include <stdint.h>

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/
static bool IsValidUTF8(const std::string &Data,size_t Start);
static void AppendUTF8(std::string &Out,uint32_t CodePoint);
static std::string UTF16ToUTF8(const std::string &Data,size_t Start,
        bool BigEndian);
static std::string UTF8ToUTF16(const std::string &Text,bool BigEndian);
static std::string Latin1ToUTF8(const std::string &Data);
static bool UTF8ToLatin1(const std::string &Text,std::string &Out);
static uint32_t DecodeUTF8(const std::string &Str,size_t &Pos);

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    DefaultTextFileInfo
 *
 * SYNOPSIS:
 *    void DefaultTextFileInfo(struct TextFileInfo &Info);
 *
 * PARAMETERS:
 *    Info [O] -- The info to fill in
 *
 * FUNCTION:
 *    Sets file info to the defaults for a new file (UTF-8, LF).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    LoadTextFile()
 ******************************************************************************/
void DefaultTextFileInfo(struct TextFileInfo &Info)
{
    Info.Newline=e_Newline_LF;
    Info.MixedNewlines=false;
    Info.Encoding=e_TextEnc_UTF8;
    Info.Binary=false;
}

/*******************************************************************************
 * NAME:
 *    LoadTextFile
 *
 * SYNOPSIS:
 *    bool LoadTextFile(const std::string &Path,std::string &Text,
 *          struct TextFileInfo &Info,std::string &Error);
 *
 * PARAMETERS:
 *    Path [I] -- The file to load
 *    Text [O] -- The text of the file (UTF-8, "\n" line endings)
 *    Info [O] -- Info about the encoding and line endings of the file
 *    Error [O] -- The error message if this fails
 *
 * FUNCTION:
 *    Loads a text file.
 *
 * RETURNS:
 *    true -- The file was loaded
 *    false -- There was an error
 *
 * SEE ALSO:
 *    SaveTextFile()
 ******************************************************************************/
bool LoadTextFile(const std::string &Path,std::string &Text,
        struct TextFileInfo &Info,std::string &Error)
{
    std::string Data;
    std::string Decoded;
    size_t r;
    int LF;
    int CRLF;
    int CR;
    int Kinds;

    DefaultTextFileInfo(Info);
    Text.clear();
    if(!VFS_ReadWholeFile(Path,Data))
    {
        Error=VFS_GetLastErrorString();
        return false;
    }

    if(Data.size()>=3 && (uint8_t)Data[0]==0xEF && (uint8_t)Data[1]==0xBB &&
            (uint8_t)Data[2]==0xBF)
    {
        Info.Encoding=e_TextEnc_UTF8BOM;
        Decoded=Data.substr(3);
    }
    else if(Data.size()>=2 && (uint8_t)Data[0]==0xFF &&
            (uint8_t)Data[1]==0xFE)
    {
        Info.Encoding=e_TextEnc_UTF16LE;
        Decoded=UTF16ToUTF8(Data,2,false);
    }
    else if(Data.size()>=2 && (uint8_t)Data[0]==0xFE &&
            (uint8_t)Data[1]==0xFF)
    {
        Info.Encoding=e_TextEnc_UTF16BE;
        Decoded=UTF16ToUTF8(Data,2,true);
    }
    else if(IsValidUTF8(Data,0))
    {
        Info.Encoding=e_TextEnc_UTF8;
        Decoded=Data;
    }
    else
    {
        Info.Encoding=e_TextEnc_Latin1;
        Decoded=Latin1ToUTF8(Data);
    }

    if(Decoded.find('\0')!=std::string::npos)
        Info.Binary=true;

    /* Convert line endings */
    LF=0;
    CRLF=0;
    CR=0;
    Text.reserve(Decoded.size());
    for(r=0;r<Decoded.size();r++)
    {
        if(Decoded[r]=='\r')
        {
            if(r+1<Decoded.size() && Decoded[r+1]=='\n')
            {
                CRLF++;
                r++;
            }
            else
            {
                CR++;
            }
            Text+='\n';
        }
        else
        {
            if(Decoded[r]=='\n')
                LF++;
            Text+=Decoded[r];
        }
    }
    Kinds=(LF>0)+(CRLF>0)+(CR>0);
    Info.MixedNewlines=Kinds>1;
    if(CRLF>=LF && CRLF>=CR && CRLF>0)
        Info.Newline=e_Newline_CRLF;
    else if(CR>LF && CR>CRLF)
        Info.Newline=e_Newline_CR;
    else
        Info.Newline=e_Newline_LF;
    return true;
}

/*******************************************************************************
 * NAME:
 *    SaveTextFile
 *
 * SYNOPSIS:
 *    bool SaveTextFile(const std::string &Path,const std::string &Text,
 *          const struct TextFileInfo &Info,std::string &Error);
 *
 * PARAMETERS:
 *    Path [I] -- The file to save to
 *    Text [I] -- The text to save (UTF-8, "\n" line endings)
 *    Info [I] -- The encoding / line endings to use
 *    Error [O] -- The error message if this fails
 *
 * FUNCTION:
 *    Saves a text file.  If the text can't be saved in the file's
 *    original encoding (Latin-1) it is saved as UTF-8.
 *
 * RETURNS:
 *    true -- The file was saved
 *    false -- There was an error
 *
 * SEE ALSO:
 *    LoadTextFile()
 ******************************************************************************/
bool SaveTextFile(const std::string &Path,const std::string &Text,
        const struct TextFileInfo &Info,std::string &Error)
{
    std::string Converted;
    std::string Data;
    const char *NL;
    size_t r;

    switch(Info.Newline)
    {
        case e_Newline_CRLF:
            NL="\r\n";
        break;
        case e_Newline_CR:
            NL="\r";
        break;
        case e_Newline_LF:
        case e_NewlineMAX:
        default:
            NL="\n";
        break;
    }
    Converted.reserve(Text.size());
    for(r=0;r<Text.size();r++)
    {
        if(Text[r]=='\n')
            Converted+=NL;
        else
            Converted+=Text[r];
    }

    switch(Info.Encoding)
    {
        case e_TextEnc_UTF8BOM:
            Data="\xEF\xBB\xBF"+Converted;
        break;
        case e_TextEnc_UTF16LE:
            Data="\xFF\xFE"+UTF8ToUTF16(Converted,false);
        break;
        case e_TextEnc_UTF16BE:
            Data="\xFE\xFF"+UTF8ToUTF16(Converted,true);
        break;
        case e_TextEnc_Latin1:
            if(!UTF8ToLatin1(Converted,Data))
                Data=Converted;
        break;
        case e_TextEnc_UTF8:
        case e_TextEncMAX:
        default:
            Data=Converted;
        break;
    }

    if(!VFS_WriteWholeFile(Path,Data))
    {
        Error=VFS_GetLastErrorString();
        return false;
    }
    return true;
}

/*******************************************************************************
 * NAME:
 *    NewlineName
 *
 * SYNOPSIS:
 *    const char *NewlineName(e_NewlineType Newline);
 *
 * PARAMETERS:
 *    Newline [I] -- The line ending type
 *
 * FUNCTION:
 *    Gets a name for a line ending type.
 *
 * RETURNS:
 *    The name.
 *
 * SEE ALSO:
 *    EncodingName()
 ******************************************************************************/
const char *NewlineName(e_NewlineType Newline)
{
    switch(Newline)
    {
        case e_Newline_LF:
            return "UNIX (LF)";
        case e_Newline_CRLF:
            return "DOS/Windows (CR-LF)";
        case e_Newline_CR:
            return "Mac OS (CR)";
        case e_NewlineMAX:
        default:
        break;
    }
    return "";
}

/*******************************************************************************
 * NAME:
 *    EncodingName
 *
 * SYNOPSIS:
 *    const char *EncodingName(e_TextEncType Encoding);
 *
 * PARAMETERS:
 *    Encoding [I] -- The encoding
 *
 * FUNCTION:
 *    Gets a name for an encoding.
 *
 * RETURNS:
 *    The name.
 *
 * SEE ALSO:
 *    NewlineName()
 ******************************************************************************/
const char *EncodingName(e_TextEncType Encoding)
{
    switch(Encoding)
    {
        case e_TextEnc_UTF8:
            return "UTF-8";
        case e_TextEnc_UTF8BOM:
            return "UTF-8 (BOM)";
        case e_TextEnc_UTF16LE:
            return "UTF-16LE";
        case e_TextEnc_UTF16BE:
            return "UTF-16BE";
        case e_TextEnc_Latin1:
            return "ISO-8859-1";
        case e_TextEncMAX:
        default:
        break;
    }
    return "";
}

/*******************************************************************************
 * NAME:
 *    UTF8ToUTF32
 *
 * SYNOPSIS:
 *    std::u32string UTF8ToUTF32(const std::string &Str);
 *
 * PARAMETERS:
 *    Str [I] -- The UTF-8 text
 *
 * FUNCTION:
 *    Converts UTF-8 to a string of code points.  Bad bytes are converted
 *    one byte per code point.
 *
 * RETURNS:
 *    The code points.
 *
 * SEE ALSO:
 *    UTF8CharCount()
 ******************************************************************************/
std::u32string UTF8ToUTF32(const std::string &Str)
{
    std::u32string Ret;
    size_t Pos;

    Ret.reserve(Str.size());
    Pos=0;
    while(Pos<Str.size())
        Ret+=(char32_t)DecodeUTF8(Str,Pos);
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    UTF8CharCount
 *
 * SYNOPSIS:
 *    int UTF8CharCount(const std::string &Str,size_t Bytes);
 *
 * PARAMETERS:
 *    Str [I] -- The UTF-8 text
 *    Bytes [I] -- How many bytes to count (from the start)
 *
 * FUNCTION:
 *    Counts the code points in the first 'Bytes' bytes of a string.
 *
 * RETURNS:
 *    The number of code points.
 *
 * SEE ALSO:
 *    UTF8ToUTF32()
 ******************************************************************************/
int UTF8CharCount(const std::string &Str,size_t Bytes)
{
    size_t Pos;
    int Count;

    Pos=0;
    Count=0;
    if(Bytes>Str.size())
        Bytes=Str.size();
    while(Pos<Bytes)
    {
        DecodeUTF8(Str,Pos);
        Count++;
    }
    return Count;
}

/*******************************************************************************
 * NAME:
 *    DecodeUTF8
 *
 * SYNOPSIS:
 *    static uint32_t DecodeUTF8(const std::string &Str,size_t &Pos);
 *
 * PARAMETERS:
 *    Str [I] -- The UTF-8 text
 *    Pos [I/O] -- The byte position.  Moved past the char.
 *
 * FUNCTION:
 *    Decodes one UTF-8 char.
 *
 * RETURNS:
 *    The code point (a bad byte is returned as itself).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static uint32_t DecodeUTF8(const std::string &Str,size_t &Pos)
{
    uint8_t c;
    uint32_t CP;
    int Extra;
    int i;

    c=Str[Pos];
    if(c<0x80)
    {
        Pos++;
        return c;
    }
    if((c&0xE0)==0xC0)
    {
        CP=c&0x1F;
        Extra=1;
    }
    else if((c&0xF0)==0xE0)
    {
        CP=c&0x0F;
        Extra=2;
    }
    else if((c&0xF8)==0xF0)
    {
        CP=c&0x07;
        Extra=3;
    }
    else
    {
        Pos++;
        return c;
    }
    for(i=1;i<=Extra;i++)
    {
        if(Pos+i>=Str.size() || ((uint8_t)Str[Pos+i]&0xC0)!=0x80)
        {
            Pos++;
            return c;
        }
        CP=(CP<<6)|((uint8_t)Str[Pos+i]&0x3F);
    }
    Pos+=Extra+1;
    return CP;
}

/*******************************************************************************
 * NAME:
 *    IsValidUTF8
 *
 * SYNOPSIS:
 *    static bool IsValidUTF8(const std::string &Data,size_t Start);
 *
 * PARAMETERS:
 *    Data [I] -- The bytes to check
 *    Start [I] -- Where to start checking
 *
 * FUNCTION:
 *    Checks if some bytes are valid UTF-8.
 *
 * RETURNS:
 *    true -- The bytes are valid UTF-8
 *    false -- The bytes are not UTF-8
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static bool IsValidUTF8(const std::string &Data,size_t Start)
{
    size_t r;
    uint8_t c;
    int Extra;
    int i;

    for(r=Start;r<Data.size();r++)
    {
        c=Data[r];
        if(c<0x80)
            continue;
        if((c&0xE0)==0xC0 && c>=0xC2)
            Extra=1;
        else if((c&0xF0)==0xE0)
            Extra=2;
        else if((c&0xF8)==0xF0 && c<=0xF4)
            Extra=3;
        else
            return false;
        for(i=1;i<=Extra;i++)
        {
            if(r+i>=Data.size() || ((uint8_t)Data[r+i]&0xC0)!=0x80)
                return false;
        }
        r+=Extra;
    }
    return true;
}

/*******************************************************************************
 * NAME:
 *    AppendUTF8
 *
 * SYNOPSIS:
 *    static void AppendUTF8(std::string &Out,uint32_t CodePoint);
 *
 * PARAMETERS:
 *    Out [I/O] -- The string to add to
 *    CodePoint [I] -- The char to add
 *
 * FUNCTION:
 *    Encodes a code point as UTF-8 and adds it to a string.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static void AppendUTF8(std::string &Out,uint32_t CodePoint)
{
    if(CodePoint<0x80)
    {
        Out+=(char)CodePoint;
    }
    else if(CodePoint<0x800)
    {
        Out+=(char)(0xC0|(CodePoint>>6));
        Out+=(char)(0x80|(CodePoint&0x3F));
    }
    else if(CodePoint<0x10000)
    {
        Out+=(char)(0xE0|(CodePoint>>12));
        Out+=(char)(0x80|((CodePoint>>6)&0x3F));
        Out+=(char)(0x80|(CodePoint&0x3F));
    }
    else
    {
        Out+=(char)(0xF0|(CodePoint>>18));
        Out+=(char)(0x80|((CodePoint>>12)&0x3F));
        Out+=(char)(0x80|((CodePoint>>6)&0x3F));
        Out+=(char)(0x80|(CodePoint&0x3F));
    }
}

/*******************************************************************************
 * NAME:
 *    UTF16ToUTF8
 *
 * SYNOPSIS:
 *    static std::string UTF16ToUTF8(const std::string &Data,size_t Start,
 *          bool BigEndian);
 *
 * PARAMETERS:
 *    Data [I] -- The UTF-16 bytes
 *    Start [I] -- Where to start (after the BOM)
 *    BigEndian [I] -- The byte order
 *
 * FUNCTION:
 *    Converts UTF-16 to UTF-8.
 *
 * RETURNS:
 *    The UTF-8 text.
 *
 * SEE ALSO:
 *    UTF8ToUTF16()
 ******************************************************************************/
static std::string UTF16ToUTF8(const std::string &Data,size_t Start,
        bool BigEndian)
{
    std::string Ret;
    size_t r;
    uint32_t W1;
    uint32_t W2;

    for(r=Start;r+1<Data.size();r+=2)
    {
        if(BigEndian)
            W1=((uint8_t)Data[r]<<8)|(uint8_t)Data[r+1];
        else
            W1=((uint8_t)Data[r+1]<<8)|(uint8_t)Data[r];
        if(W1>=0xD800 && W1<0xDC00 && r+3<Data.size())
        {
            if(BigEndian)
                W2=((uint8_t)Data[r+2]<<8)|(uint8_t)Data[r+3];
            else
                W2=((uint8_t)Data[r+3]<<8)|(uint8_t)Data[r+2];
            if(W2>=0xDC00 && W2<0xE000)
            {
                AppendUTF8(Ret,0x10000+((W1-0xD800)<<10)+(W2-0xDC00));
                r+=2;
                continue;
            }
        }
        AppendUTF8(Ret,W1);
    }
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    UTF8ToUTF16
 *
 * SYNOPSIS:
 *    static std::string UTF8ToUTF16(const std::string &Text,bool BigEndian);
 *
 * PARAMETERS:
 *    Text [I] -- The UTF-8 text
 *    BigEndian [I] -- The byte order
 *
 * FUNCTION:
 *    Converts UTF-8 to UTF-16.
 *
 * RETURNS:
 *    The UTF-16 bytes.
 *
 * SEE ALSO:
 *    UTF16ToUTF8()
 ******************************************************************************/
static std::string UTF8ToUTF16(const std::string &Text,bool BigEndian)
{
    std::string Ret;
    std::u32string CPs;
    size_t r;
    uint32_t CP;
    uint16_t Words[2];
    int Count;
    int w;

    CPs=UTF8ToUTF32(Text);
    for(r=0;r<CPs.size();r++)
    {
        CP=CPs[r];
        if(CP>=0x10000)
        {
            CP-=0x10000;
            Words[0]=0xD800+(CP>>10);
            Words[1]=0xDC00+(CP&0x3FF);
            Count=2;
        }
        else
        {
            Words[0]=CP;
            Count=1;
        }
        for(w=0;w<Count;w++)
        {
            if(BigEndian)
            {
                Ret+=(char)(Words[w]>>8);
                Ret+=(char)(Words[w]&0xFF);
            }
            else
            {
                Ret+=(char)(Words[w]&0xFF);
                Ret+=(char)(Words[w]>>8);
            }
        }
    }
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    Latin1ToUTF8
 *
 * SYNOPSIS:
 *    static std::string Latin1ToUTF8(const std::string &Data);
 *
 * PARAMETERS:
 *    Data [I] -- The Latin-1 bytes
 *
 * FUNCTION:
 *    Converts Latin-1 (ISO-8859-1) to UTF-8.
 *
 * RETURNS:
 *    The UTF-8 text.
 *
 * SEE ALSO:
 *    UTF8ToLatin1()
 ******************************************************************************/
static std::string Latin1ToUTF8(const std::string &Data)
{
    std::string Ret;
    size_t r;

    for(r=0;r<Data.size();r++)
        AppendUTF8(Ret,(uint8_t)Data[r]);
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    UTF8ToLatin1
 *
 * SYNOPSIS:
 *    static bool UTF8ToLatin1(const std::string &Text,std::string &Out);
 *
 * PARAMETERS:
 *    Text [I] -- The UTF-8 text
 *    Out [O] -- The Latin-1 bytes
 *
 * FUNCTION:
 *    Converts UTF-8 to Latin-1.
 *
 * RETURNS:
 *    true -- It was converted
 *    false -- The text has chars that are not in Latin-1
 *
 * SEE ALSO:
 *    Latin1ToUTF8()
 ******************************************************************************/
static bool UTF8ToLatin1(const std::string &Text,std::string &Out)
{
    std::u32string CPs;
    size_t r;

    Out.clear();
    CPs=UTF8ToUTF32(Text);
    for(r=0;r<CPs.size();r++)
    {
        if(CPs[r]>0xFF)
            return false;
        Out+=(char)CPs[r];
    }
    return true;
}
