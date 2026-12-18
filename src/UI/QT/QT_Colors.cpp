/*******************************************************************************
 * FILENAME:
 *    QT_Colors.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the colours used to draw differences.
 *
 * COPYRIGHT:
 *    Copyright 2026 by Paul Hutchinson
 *    Colours from Meld, Copyright (C) 2002-2026 Kai Willadsen and others.
 *
 *    This program is free software; you can redistribute it and/or modify
 *    it under the terms of the GNU General Public License as published by
 *    the Free Software Foundation; either version 2 of the License, or (at
 *    your option) any later version.
 *
 ******************************************************************************/

/*** HEADER FILES TO INCLUDE  ***/
#include "UI/QT/QT_Colors.h"

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    QTColor_ChunkFill
 *
 * SYNOPSIS:
 *    QColor QTColor_ChunkFill(e_ChunkTagType Tag);
 *    QColor QTColor_ChunkLine(e_ChunkTagType Tag);
 *
 * PARAMETERS:
 *    Tag [I] -- The type of chunk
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
QColor QTColor_ChunkFill(e_ChunkTagType Tag)
{
    switch(Tag)
    {
        case e_ChunkTag_Insert:
        case e_ChunkTag_Delete:
            return QColor(0xd0,0xff,0xa3);
        case e_ChunkTag_Replace:
            return QColor(0xbd,0xdd,0xff);
        case e_ChunkTag_Conflict:
            return QColor(0xff,0xa5,0xa3);
        case e_ChunkTag_Equal:
        case e_ChunkTagMAX:
        default:
        break;
    }
    return QColor(0xfc,0xe9,0x4f);
}

QColor QTColor_ChunkLine(e_ChunkTagType Tag)
{
    switch(Tag)
    {
        case e_ChunkTag_Insert:
        case e_ChunkTag_Delete:
            return QColor(0xa5,0xff,0x4c);
        case e_ChunkTag_Replace:
            return QColor(0x65,0xb2,0xff);
        case e_ChunkTag_Conflict:
            return QColor(0xff,0x4f,0x4c);
        case e_ChunkTag_Equal:
        case e_ChunkTagMAX:
        default:
        break;
    }
    return QColor(0xfa,0xde,0x0a);
}

/*******************************************************************************
 * NAME:
 *    QTColor_CurrentChunk
 *
 * SYNOPSIS:
 *    QColor QTColor_CurrentChunk(void);
 *    QColor QTColor_Inline(void);
 *    QColor QTColor_Dimmed(void);
 *    QColor QTColor_CurrentLine(void);
 *    QColor QTColor_SyncPoint(void);
 *    QColor QTColor_Overscroll(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets the other highlight colours.
 *
 * RETURNS:
 *    The colour.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
QColor QTColor_CurrentChunk(void)
{
    return QColor(255,255,255,128);
}

QColor QTColor_Inline(void)
{
    return QColor(0x8a,0xc2,0xff);
}

QColor QTColor_Dimmed(void)
{
    return QColor(0x99,0x99,0x99);
}

QColor QTColor_CurrentLine(void)
{
    return QColor(255,255,0,64);
}

QColor QTColor_SyncPoint(void)
{
    return QColor(0x55,0x55,0x55);
}

QColor QTColor_Overscroll(void)
{
    return QColor(50,50,50,25);
}

/*******************************************************************************
 * NAME:
 *    QTColor_StateText
 *
 * SYNOPSIS:
 *    QColor QTColor_StateText(e_FileStateType State,bool &HaveColor);
 *    void QTColor_StateFont(e_FileStateType State,QFont &Font);
 *
 * PARAMETERS:
 *    State [I] -- The file state
 *    HaveColor [O] -- false if the normal text colour should be used
 *    Font [I/O] -- The font to change (bold / italic / strike out)
 *
 * FUNCTION:
 *    Gets how to draw a file name in the folder and version control views
 *    (the same as Meld's tree.py text attributes).
 *
 * RETURNS:
 *    The colour (QTColor_StateText()).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
QColor QTColor_StateText(e_FileStateType State,bool &HaveColor)
{
    HaveColor=true;
    switch(State)
    {
        case e_FileState_Ignored:
        case e_FileState_None:
        case e_FileState_Empty:
        case e_FileState_NonExist:
            return QColor(0x88,0x88,0x88);
        case e_FileState_Error:
            return QColor(0xfa,0xad,0x3d);
        case e_FileState_New:
            return QColor(0x00,0x88,0x00);
        case e_FileState_Modified:
        case e_FileState_Renamed:
            return QColor(0x00,0x44,0xdd);
        case e_FileState_Conflict:
            return QColor(0xff,0x00,0x00);
        case e_FileState_Removed:
        case e_FileState_Missing:
            return QColor(0x88,0x00,0x00);
        case e_FileState_Normal:
        case e_FileState_NoChange:
        case e_FileState_Spinner:
        case e_FileStateMAX:
        default:
        break;
    }
    HaveColor=false;
    return QColor();
}

void QTColor_StateFont(e_FileStateType State,QFont &Font)
{
    Font.setBold(false);
    Font.setItalic(false);
    Font.setStrikeOut(false);
    switch(State)
    {
        case e_FileState_NoChange:
        case e_FileState_Empty:
        case e_FileState_Spinner:
            Font.setItalic(true);
        break;
        case e_FileState_Error:
        case e_FileState_New:
        case e_FileState_Modified:
        case e_FileState_Conflict:
            Font.setBold(true);
        break;
        case e_FileState_Removed:
        case e_FileState_Missing:
            Font.setBold(true);
            Font.setStrikeOut(true);
        break;
        case e_FileState_NonExist:
            Font.setStrikeOut(true);
        break;
        case e_FileState_Ignored:
        case e_FileState_None:
        case e_FileState_Normal:
        case e_FileState_Renamed:
        case e_FileStateMAX:
        default:
        break;
    }
}
