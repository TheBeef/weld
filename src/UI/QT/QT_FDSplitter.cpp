/*******************************************************************************
 * FILENAME:
 *    QT_FDSplitter.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the splitter that holds the text panes of a file
 *    comparison (see QT_FDSplitter.h).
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
#include "UI/QT/QT_FDSplitter.h"
#include "UI/QT/QT_FDLinkMap.h"

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    QTFDSplitter::QTFDSplitter
 *
 * SYNOPSIS:
 *    QTFDSplitter::QTFDSplitter(QWidget *Parent);
 *
 * PARAMETERS:
 *    Parent [I] -- The parent widget
 *
 * FUNCTION:
 *    Makes a new splitter.  The dividers are as wide as the link maps.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
QTFDSplitter::QTFDSplitter(QWidget *Parent) : QSplitter(Parent)
{
    setHandleWidth(LINKMAP_WIDTH);
}

/*******************************************************************************
 * NAME:
 *    QTFDSplitter::createHandle
 *
 * SYNOPSIS:
 *    QSplitterHandle *QTFDSplitter::createHandle();
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Called by QSplitter to make the divider in front of each pane.  We use
 *    a link map as the divider.  (The divider in front of the first pane is
 *    never shown.)
 *
 * RETURNS:
 *    The new divider.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
QSplitterHandle *QTFDSplitter::createHandle()
{
    return new QTFDLinkMap(orientation(),this);
}
