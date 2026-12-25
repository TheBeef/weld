/*******************************************************************************
 * FILENAME:
 *    W32_Colors.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the colours used to show the differences.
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
#include "UI/Win32/W32_Colors.h"

/*** DEFINES                  ***/
#define CURRENT_CHUNK_ALPHA     128     // White
#define CURRENT_LINE_ALPHA      64      // Yellow

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    W32Color_ChunkFill
 *
 * SYNOPSIS:
 *    COLORREF W32Color_ChunkFill(e_ChunkTagType Tag,bool Current);
 *    COLORREF W32Color_ChunkLine(e_ChunkTagType Tag);
 *
 * PARAMETERS:
 *    Tag [I] -- The type of chunk
 *    Current [I] -- This is the chunk the cursor is in (it's lighter)
 *
 * FUNCTION:
 *    Gets the fill / outline colour for a chunk.  Deletes use the same
 *    colours as inserts (the same as Meld).
 *
 * RETURNS:
 *    The colour.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
COLORREF W32Color_ChunkFill(e_ChunkTagType Tag,bool Current)
{
    COLORREF Color;

    switch(Tag)
    {
        case e_ChunkTag_Insert:
        case e_ChunkTag_Delete:
            Color=RGB(0xd0,0xff,0xa3);
        break;
        case e_ChunkTag_Replace:
            Color=RGB(0xbd,0xdd,0xff);
        break;
        case e_ChunkTag_Conflict:
            Color=RGB(0xff,0xa5,0xa3);
        break;
        case e_ChunkTag_Equal:
        case e_ChunkTagMAX:
        default:
            Color=RGB(0xfc,0xe9,0x4f);
        break;
    }
    if(Current)
        Color=W32_Blend(Color,RGB(255,255,255),CURRENT_CHUNK_ALPHA);
    return Color;
}

COLORREF W32Color_ChunkLine(e_ChunkTagType Tag)
{
    switch(Tag)
    {
        case e_ChunkTag_Insert:
        case e_ChunkTag_Delete:
            return RGB(0xa5,0xff,0x4c);
        case e_ChunkTag_Replace:
            return RGB(0x65,0xb2,0xff);
        case e_ChunkTag_Conflict:
            return RGB(0xff,0x4f,0x4c);
        case e_ChunkTag_Equal:
        case e_ChunkTagMAX:
        default:
        break;
    }
    return RGB(0xfa,0xde,0x0a);
}

/*******************************************************************************
 * NAME:
 *    W32Color_CurrentLine
 *
 * SYNOPSIS:
 *    COLORREF W32Color_CurrentLine(COLORREF Base);
 *
 * PARAMETERS:
 *    Base [I] -- The colour of the line without the highlight
 *
 * FUNCTION:
 *    Gets the background colour for the line the cursor is on.
 *
 * RETURNS:
 *    The colour.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
COLORREF W32Color_CurrentLine(COLORREF Base)
{
    return W32_Blend(Base,RGB(255,255,0),CURRENT_LINE_ALPHA);
}

/*******************************************************************************
 * NAME:
 *    W32Color_StateText
 *
 * SYNOPSIS:
 *    COLORREF W32Color_StateText(e_FileStateType State);
 *    HFONT W32Color_StateFont(e_FileStateType State);
 *
 * PARAMETERS:
 *    State [I] -- The file state
 *
 * FUNCTION:
 *    Gets how to draw a file name in the folder and version control views
 *    (the same as Meld's tree.py text attributes).
 *
 * RETURNS:
 *    The colour (CLR_DEFAULT if the normal text colour should be used) / the
 *    font (shared, do not delete it).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
COLORREF W32Color_StateText(e_FileStateType State)
{
    switch(State)
    {
        case e_FileState_Ignored:
        case e_FileState_None:
        case e_FileState_Empty:
        case e_FileState_NonExist:
            return RGB(0x88,0x88,0x88);
        case e_FileState_Error:
            return RGB(0xfa,0xad,0x3d);
        case e_FileState_New:
            return RGB(0x00,0x88,0x00);
        case e_FileState_Modified:
        case e_FileState_Renamed:
            return RGB(0x00,0x44,0xdd);
        case e_FileState_Conflict:
            return RGB(0xff,0x00,0x00);
        case e_FileState_Removed:
        case e_FileState_Missing:
            return RGB(0x88,0x00,0x00);
        case e_FileState_Normal:
        case e_FileState_NoChange:
        case e_FileState_Spinner:
        case e_FileStateMAX:
        default:
        break;
    }
    return CLR_DEFAULT;
}

HFONT W32Color_StateFont(e_FileStateType State)
{
    switch(State)
    {
        case e_FileState_NoChange:
        case e_FileState_Empty:
        case e_FileState_Spinner:
            return W32_GetUIFont(false,true,false);
        case e_FileState_Error:
        case e_FileState_New:
        case e_FileState_Modified:
        case e_FileState_Conflict:
            return W32_GetUIFont(true,false,false);
        case e_FileState_Removed:
        case e_FileState_Missing:
            return W32_GetUIFont(true,false,true);
        case e_FileState_NonExist:
            return W32_GetUIFont(false,false,true);
        case e_FileState_Ignored:
        case e_FileState_None:
        case e_FileState_Normal:
        case e_FileState_Renamed:
        case e_FileStateMAX:
        default:
        break;
    }
    return W32_GetUIFont();
}
