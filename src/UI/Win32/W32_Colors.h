/*******************************************************************************
 * FILENAME:
 *    W32_Colors.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the colours used to show the differences (the same colours
 *    as the Qt version).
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
#ifndef __W32_COLORS_H_
#define __W32_COLORS_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "Diff/DiffChunk.h"
#include "DirCompare/FileState.h"
#include "UI/Win32/W32_Common.h"

/***  DEFINES                          ***/
#define W32COLOR_INLINE         RGB(0x8a,0xc2,0xff)
#define W32COLOR_DIMMED         RGB(0x99,0x99,0x99)
#define W32COLOR_SYNCPOINT      RGB(0x55,0x55,0x55)
#define W32COLOR_CONSOLE_ERROR  RGB(0xcc,0x00,0x00)

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
COLORREF W32Color_ChunkFill(e_ChunkTagType Tag,bool Current);
COLORREF W32Color_ChunkLine(e_ChunkTagType Tag);
COLORREF W32Color_CurrentLine(COLORREF Base);
COLORREF W32Color_StateText(e_FileStateType State);
HFONT W32Color_StateFont(e_FileStateType State);

#endif   /* end of "#ifndef __W32_COLORS_H_" */
