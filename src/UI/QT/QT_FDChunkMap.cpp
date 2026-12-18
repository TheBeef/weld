/*******************************************************************************
 * FILENAME:
 *    QT_FDChunkMap.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the overview map widget.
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
#include "UI/QT/QT_FDChunkMap.h"
#include "UI/QT/QT_Colors.h"
#include <QMouseEvent>
#include <QPainter>
#include <QScrollBar>

/*** DEFINES                  ***/
#define CHUNKMAP_WIDTH          14

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    QTFDChunkMap::QTFDChunkMap
 *
 * SYNOPSIS:
 *    QTFDChunkMap::QTFDChunkMap(QWidget *Parent);
 *
 * PARAMETERS:
 *    Parent [I] -- The parent widget
 *
 * FUNCTION:
 *    Makes a new overview map.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    QTFDChunkMap::SetEditor()
 ******************************************************************************/
QTFDChunkMap::QTFDChunkMap(QWidget *Parent) : QWidget(Parent)
{
    Edit=nullptr;
    setMinimumWidth(CHUNKMAP_WIDTH);
    setMaximumWidth(CHUNKMAP_WIDTH);
    setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Expanding);
    setCursor(Qt::PointingHandCursor);
}

/*******************************************************************************
 * NAME:
 *    QTFDChunkMap::sizeHint
 *
 * SYNOPSIS:
 *    QSize QTFDChunkMap::sizeHint() const;
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets the preferred size.
 *
 * RETURNS:
 *    The size.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
QSize QTFDChunkMap::sizeHint() const
{
    return QSize(CHUNKMAP_WIDTH,100);
}

/*******************************************************************************
 * NAME:
 *    QTFDChunkMap::SetEditor
 *
 * SYNOPSIS:
 *    void QTFDChunkMap::SetEditor(QTFDTextEdit *Editor);
 *
 * PARAMETERS:
 *    Editor [I] -- The text pane this map is for
 *
 * FUNCTION:
 *    Connects the map to its text pane.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void QTFDChunkMap::SetEditor(QTFDTextEdit *Editor)
{
    Edit=Editor;
    connect(Edit->verticalScrollBar(),&QScrollBar::valueChanged,this,
            [this](int){update();});
    connect(Edit->verticalScrollBar(),&QScrollBar::rangeChanged,this,
            [this](int,int){update();});
}

/*******************************************************************************
 * NAME:
 *    QTFDChunkMap::paintEvent
 *
 * SYNOPSIS:
 *    void QTFDChunkMap::paintEvent(QPaintEvent *Event);
 *
 * PARAMETERS:
 *    Event [I] -- The paint event
 *
 * FUNCTION:
 *    Draws the chunks and the visible area.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void QTFDChunkMap::paintEvent(QPaintEvent *Event)
{
    QPainter Painter(this);
    QScrollBar *Bar;
    double Lines;
    double Scale;
    double Y0;
    double Y1;
    double Top;
    double Page;
    unsigned int r;

    (void)Event;
    Painter.fillRect(rect(),palette().color(QPalette::Base));
    if(Edit==nullptr)
        return;

    Lines=qMax(1,Edit->blockCount());
    Scale=height()/Lines;
    const std::vector<struct UIFDVLineHighlight> &HL=
            Edit->GetLineHighlights();
    for(r=0;r<HL.size();r++)
    {
        Y0=HL[r].StartLine*Scale;
        Y1=HL[r].EndLine*Scale;
        if(Y1-Y0<2)
            Y1=Y0+2;
        Painter.fillRect(QRectF(1,Y0,width()-2,Y1-Y0),
                QTColor_ChunkLine(HL[r].Tag));
    }

    Bar=Edit->verticalScrollBar();
    Top=Bar->value();
    Page=Bar->pageStep();
    Painter.setPen(palette().color(QPalette::Text));
    Painter.setBrush(QColor(0,0,0,30));
    Painter.drawRect(QRectF(0.5,Top*Scale,width()-1.0,qMax(4.0,Page*Scale)));
}

/*******************************************************************************
 * NAME:
 *    QTFDChunkMap::ScrollTo
 *
 * SYNOPSIS:
 *    void QTFDChunkMap::ScrollTo(double Y);
 *
 * PARAMETERS:
 *    Y [I] -- The y position in this widget
 *
 * FUNCTION:
 *    Scrolls the pane so the matching part of the file is in the middle.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void QTFDChunkMap::ScrollTo(double Y)
{
    QScrollBar *Bar;
    double Line;

    if(Edit==nullptr || height()<=0)
        return;
    Bar=Edit->verticalScrollBar();
    Line=Y/height()*qMax(1,Edit->blockCount());
    Bar->setValue(qRound(Line-Bar->pageStep()/2.0));
}

/*******************************************************************************
 * NAME:
 *    QTFDChunkMap::mousePressEvent
 *
 * SYNOPSIS:
 *    void QTFDChunkMap::mousePressEvent(QMouseEvent *Event);
 *    void QTFDChunkMap::mouseMoveEvent(QMouseEvent *Event);
 *
 * PARAMETERS:
 *    Event [I] -- The mouse event
 *
 * FUNCTION:
 *    Clicking or dragging scrolls the pane.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void QTFDChunkMap::mousePressEvent(QMouseEvent *Event)
{
    ScrollTo(Event->position().y());
}

void QTFDChunkMap::mouseMoveEvent(QMouseEvent *Event)
{
    if(Event->buttons()&Qt::LeftButton)
        ScrollTo(Event->position().y());
}
