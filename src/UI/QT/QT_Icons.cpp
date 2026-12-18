/*******************************************************************************
 * FILENAME:
 *    QT_Icons.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the icons the Qt code sets it self (see QT_Icons.h).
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
#include "UI/QT/QT_Icons.h"

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/

/*** VARIABLE DEFINITIONS     ***/
/* The resource for each icon (in the same order as e_QTIconType) */
static const char *m_IconFiles[e_QTIconMAX]=
{
    ":/silk/folder.png",            // e_QTIcon_Folder
    ":/silk/page_white.png",        // e_QTIcon_File
    ":/silk/link.png",              // e_QTIcon_Link
    ":/silk/tag_blue.png",          // e_QTIcon_Marked
    ":/silk/error.png",             // e_QTIcon_Warning
    ":/silk/exclamation.png",       // e_QTIcon_Error
    ":/silk/information.png",       // e_QTIcon_Info
};

/*******************************************************************************
 * NAME:
 *    QTIcon
 *
 * SYNOPSIS:
 *    const QIcon &QTIcon(e_QTIconType Icon);
 *
 * PARAMETERS:
 *    Icon [I] -- The icon to get
 *
 * FUNCTION:
 *    Gets one of our icons.  The icons are loaded the first time they are
 *    asked for and then shared (there can be thousands of tree rows).
 *
 * RETURNS:
 *    The icon (an empty icon if 'Icon' is out of range).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
const QIcon &QTIcon(e_QTIconType Icon)
{
    static QIcon Icons[e_QTIconMAX];
    static QIcon Empty;

    if(Icon<0 || Icon>=e_QTIconMAX)
        return Empty;
    if(Icons[Icon].isNull())
        Icons[Icon]=QIcon(m_IconFiles[Icon]);
    return Icons[Icon];
}
