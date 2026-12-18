/*******************************************************************************
 * FILENAME:
 *    QT_Colors.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the colours used to draw differences (taken from Meld's
 *    "meld-base" style scheme).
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
#ifndef __QT_COLORS_H_
#define __QT_COLORS_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "DirCompare/FileState.h"
#include "Diff/DiffChunk.h"
#include <QColor>
#include <QFont>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
QColor QTColor_ChunkFill(e_ChunkTagType Tag);
QColor QTColor_ChunkLine(e_ChunkTagType Tag);
QColor QTColor_CurrentChunk(void);
QColor QTColor_Inline(void);
QColor QTColor_Dimmed(void);
QColor QTColor_CurrentLine(void);
QColor QTColor_SyncPoint(void);
QColor QTColor_Overscroll(void);
QColor QTColor_StateText(e_FileStateType State,bool &HaveColor);
void QTColor_StateFont(e_FileStateType State,QFont &Font);

#endif   /* end of "#ifndef __QT_COLORS_H_" */
