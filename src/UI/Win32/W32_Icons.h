/*******************************************************************************
 * FILENAME:
 *    W32_Icons.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file loads the icons (.png files that are stored in the .exe).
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
#ifndef __W32_ICONS_H_
#define __W32_ICONS_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/Win32/W32_Common.h"
#include "UI/Win32/W32_GdiPlus.h"

/***  DEFINES                          ***/
#define W32ICON_SIZE            16      // Before scaling

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
/* The icons.  This is also the index of the icon in the image list.  Each
   one has a RCDATA entry in W32_Weld.rc. */
typedef enum
{
    e_W32Icon_Add=0,
    e_W32Icon_ApplicationTileHorizontal,
    e_W32Icon_ArrowDown,
    e_W32Icon_ArrowJoin,
    e_W32Icon_ArrowLeft,
    e_W32Icon_ArrowOut,
    e_W32Icon_ArrowRedo,
    e_W32Icon_ArrowRefresh,
    e_W32Icon_ArrowRight,
    e_W32Icon_ArrowRotateAnticlockwise,
    e_W32Icon_ArrowSwitch,
    e_W32Icon_ArrowUndo,
    e_W32Icon_ArrowUp,
    e_W32Icon_BulletToggleMinus,
    e_W32Icon_BulletTogglePlus,
    e_W32Icon_Cog,
    e_W32Icon_Cross,
    e_W32Icon_Cut,
    e_W32Icon_DatabaseGo,
    e_W32Icon_DatabaseRefresh,
    e_W32Icon_DatabaseSave,
    e_W32Icon_Delete,
    e_W32Icon_Disk,
    e_W32Icon_DiskMultiple,
    e_W32Icon_DoorOut,
    e_W32Icon_Error,
    e_W32Icon_ErrorGo,
    e_W32Icon_Exclamation,
    e_W32Icon_Find,
    e_W32Icon_Folder,
    e_W32Icon_FolderGo,
    e_W32Icon_FolderPage,
    e_W32Icon_Information,
    e_W32Icon_Link,
    e_W32Icon_LinkAdd,
    e_W32Icon_LinkBreak,
    e_W32Icon_PageAdd,
    e_W32Icon_PageCopy,
    e_W32Icon_PageEdit,
    e_W32Icon_PageLink,
    e_W32Icon_PagePaste,
    e_W32Icon_PageSave,
    e_W32Icon_PageWhite,
    e_W32Icon_PageWhiteCode,
    e_W32Icon_PageWhiteCopy,
    e_W32Icon_PageWhiteDelete,
    e_W32Icon_ResultsetNext,
    e_W32Icon_ResultsetPrevious,
    e_W32Icon_Stop,
    e_W32Icon_TagBlue,
    e_W32Icon_TagBlueAdd,
    e_W32Icon_TextListNumbers,
    e_W32Icon_TextReplace,
    e_W32Icon_Tick,
    e_W32Icon_Zoom,
    e_W32Icon_ZoomIn,
    e_W32Icon_ZoomOut,
    e_W32IconMAX
} e_W32IconType;

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
bool W32Icon_Init(void);
void W32Icon_Shutdown(void);
HICON W32Icon_Get(e_W32IconType Icon);
HBITMAP W32Icon_GetMenuBitmap(e_W32IconType Icon);
HIMAGELIST W32Icon_GetImageList(void);
Gdiplus::Bitmap *W32Icon_LoadImage(const wchar_t *Name,int Width,int Height);

#endif   /* end of "#ifndef __W32_ICONS_H_" */
