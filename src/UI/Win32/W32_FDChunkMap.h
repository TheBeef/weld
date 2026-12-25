/*******************************************************************************
 * FILENAME:
 *    W32_FDChunkMap.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the overview map.  This is the narrow bar beside a pane
 *    that shows where all the changes are in the file.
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
#ifndef __W32_FDCHUNKMAP_H_
#define __W32_FDCHUNKMAP_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/Win32/W32_Common.h"
#include "UI/Win32/W32_FDTextEdit.h"

/***  DEFINES                          ***/
#define W32CHUNKMAP_WIDTH       14      // Before scaling

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/

/***  CLASS DEFINITIONS                ***/
class W32FDChunkMap
{
    public:
        HWND Win;

        W32FDChunkMap();
        bool Create(HWND Parent,W32FDTextEdit *Editor);
        void Redraw(void);

    private:
        W32FDTextEdit *Edit;    // The pane this map is for

        static LRESULT CALLBACK WindowProc(HWND Win,UINT Msg,WPARAM wParam,
                LPARAM lParam);
        LRESULT HandleMessage(UINT Msg,WPARAM wParam,LPARAM lParam);
        void Paint(void);
        void ScrollTo(int y);
};

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/

#endif   /* end of "#ifndef __W32_FDCHUNKMAP_H_" */
