/*******************************************************************************
 * FILENAME:
 *    QT_FDSplitter.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the splitter that holds the text panes of a file
 *    comparison.  Its dividers are the link maps (QTFDLinkMap), so the
 *    divider sits in the middle between the panes and dragging the link map
 *    resizes them.
 *
 *    In Qt Designer this is a QSplitter promoted to QTFDSplitter (header
 *    "UI/QT/QT_FDSplitter.h").  Only the panes are put in it; the link maps
 *    are made by createHandle().  Don't set handleWidth in Designer (it is
 *    the link map width).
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
#ifndef __QT_FDSPLITTER_H_
#define __QT_FDSPLITTER_H_

/***  HEADER FILES TO INCLUDE          ***/
#include <QSplitter>
#include <QSplitterHandle>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/

/***  CLASS DEFINITIONS                ***/
class QTFDSplitter : public QSplitter
{
    Q_OBJECT

    public:
        QTFDSplitter(QWidget *Parent=nullptr);

    protected:
        QSplitterHandle *createHandle() override;
};

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/

#endif   /* end of "#ifndef __QT_FDSPLITTER_H_" */
