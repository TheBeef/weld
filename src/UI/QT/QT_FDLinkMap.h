/*******************************************************************************
 * FILENAME:
 *    QT_FDLinkMap.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the link map widget that sits between two text panes.
 *    It draws curved bands joining matching chunks and arrow buttons that
 *    push a chunk from one side to the other.  When a chunk only exists on
 *    one side, the side that is missing it gets a delete button that
 *    removes the chunk from the other side.
 *
 *    The link map is also the divider between the panes: it is the
 *    QSplitterHandle of a QTFDSplitter.  Dragging it (anywhere but on an
 *    arrow) resizes the panes, and double clicking it makes them equal.
 *    A column of dots is drawn at the top (between the file names) to show
 *    that it can be dragged.
 *
 * COPYRIGHT:
 *    Copyright 2026 by Paul Hutchinson
 *    Derived from Meld, Copyright (C) 2002-2026 Stephen Kennedy,
 *    Kai Willadsen and others.
 *
 *    This program is free software; you can redistribute it and/or modify
 *    it under the terms of the GNU General Public License as published by
 *    the Free Software Foundation; either version 2 of the License, or (at
 *    your option) any later version.
 *
 ******************************************************************************/
#ifndef __QT_FDLINKMAP_H_
#define __QT_FDLINKMAP_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/QT/QT_FDTextEdit.h"
#include "UI/UIFileDiffView.h"
#include <QPainter>
#include <QRectF>
#include <QSplitter>
#include <QSplitterHandle>
#include <vector>

/***  DEFINES                          ***/
#define LINKMAP_WIDTH           50      // Also the splitter's handle width

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/

/***  CLASS DEFINITIONS                ***/
class QTFDLinkMap : public QSplitterHandle
{
    Q_OBJECT

    public:
        QTFDLinkMap(Qt::Orientation Orient,QSplitter *Parent);
        void Associate(QTFDTextEdit *LeftEdit,QTFDTextEdit *RightEdit,
                int LeftPaneNum);
        void SetLinks(const std::vector<struct UIFDVLink> &NewLinks);
        QSize sizeHint() const override;

    signals:
        void ChunkClicked(const struct UIFDVEventChunkClick &Click);
        void ChunkAction(const struct UIFDVEventChunk &Chunk);
        void Wheel(int Direction);
        void DoubleClicked(void);

    protected:
        void paintEvent(QPaintEvent *Event) override;
        void mousePressEvent(QMouseEvent *Event) override;
        void mouseMoveEvent(QMouseEvent *Event) override;
        void mouseReleaseEvent(QMouseEvent *Event) override;
        void mouseDoubleClickEvent(QMouseEvent *Event) override;
        void wheelEvent(QWheelEvent *Event) override;

    private:
        struct ArrowHit
        {
            QRectF Rect;
            int Link;
            bool FromLeft;      // The chunk acted on is in the left pane
            bool IsDelete;      // A delete button (it can only delete)
        };

        QTFDTextEdit *Left;
        QTFDTextEdit *Right;
        int LeftPane;
        std::vector<struct UIFDVLink> Links;
        std::vector<struct ArrowHit> Arrows;
        bool PressedOnArrow;    // The current press is on an arrow (no drag)

        double EditorOffset(QTFDTextEdit *Edit);
        void DrawGrip(QPainter &Painter,int HeaderHeight);
        struct UIFDVEventChunk HitChunk(const struct ArrowHit &Hit);
        void SendAction(const struct ArrowHit &Hit,
                e_UIChunkActionType Action);
        int ArrowAt(const QPointF &Pos);
};

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/

#endif   /* end of "#ifndef __QT_FDLINKMAP_H_" */
