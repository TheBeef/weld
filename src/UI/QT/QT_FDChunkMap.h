/*******************************************************************************
 * FILENAME:
 *    QT_FDChunkMap.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the overview map widget.  It sits beside a text pane
 *    and shows where all the chunks are in the whole file, along with the
 *    part of the file that is on screen.  Clicking it scrolls the pane.
 *
 *    In Qt Designer this is a QWidget promoted to QTFDChunkMap (header
 *    "UI/QT/QT_FDChunkMap.h").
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
#ifndef __QT_FDCHUNKMAP_H_
#define __QT_FDCHUNKMAP_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/QT/QT_FDTextEdit.h"
#include <QWidget>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/

/***  CLASS DEFINITIONS                ***/
class QTFDChunkMap : public QWidget
{
    Q_OBJECT

    public:
        QTFDChunkMap(QWidget *Parent=nullptr);
        void SetEditor(QTFDTextEdit *Editor);
        QSize sizeHint() const override;

    protected:
        void paintEvent(QPaintEvent *Event) override;
        void mousePressEvent(QMouseEvent *Event) override;
        void mouseMoveEvent(QMouseEvent *Event) override;

    private:
        QTFDTextEdit *Edit;

        void ScrollTo(double Y);
};

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/

#endif   /* end of "#ifndef __QT_FDCHUNKMAP_H_" */
