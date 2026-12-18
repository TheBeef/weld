/*******************************************************************************
 * FILENAME:
 *    QT_Icons.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the icons the Qt code sets it self (the tree rows and
 *    the message bar).  The icons for the menus, tool bar, and buttons are
 *    set in the .ui files.
 *
 *    The icons are from the famfamfam Silk icon set (see
 *    UI/QT/Icons/silk/LICENSE.md) and are built in from UI/QT/Icons/Icons.qrc.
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
#ifndef __QT_ICONS_H_
#define __QT_ICONS_H_

/***  HEADER FILES TO INCLUDE          ***/
#include <QIcon>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
typedef enum
{
    e_QTIcon_Folder=0,
    e_QTIcon_File,
    e_QTIcon_Link,
    e_QTIcon_Marked,
    e_QTIcon_Warning,
    e_QTIcon_Error,
    e_QTIcon_Info,
    e_QTIconMAX
} e_QTIconType;

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
const QIcon &QTIcon(e_QTIconType Icon);

#endif   /* end of "#ifndef __QT_ICONS_H_" */
