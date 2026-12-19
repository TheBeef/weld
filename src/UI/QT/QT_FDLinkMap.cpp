/*******************************************************************************
 * FILENAME:
 *    QT_FDLinkMap.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the link map widget that sits between two text panes.
 *
 *    Clicking an arrow replaces the chunk on the other side.  Shift+click
 *    deletes the chunk on this side, Ctrl+click copies it above the other
 *    side's chunk and Ctrl+Shift+click copies it below.  A right click
 *    shows a menu with all the choices.
 *
 *    When a chunk only exists on one side, the side that is missing it has
 *    a delete button.  Clicking it deletes the chunk from the other side.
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

/*** HEADER FILES TO INCLUDE  ***/
#include "UI/QT/QT_FDLinkMap.h"
#include "UI/QT/QT_Colors.h"
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QTransform>
#include <QWheelEvent>

/*** DEFINES                  ***/
#define ARROW_W                 13      // The size of the arrow images
#define ARROW_H                 12
#define ARROW_IMAGE             ":/copy_arrow.png"
#define ARROW_DEL_IMAGE         ":/copy_arrow.png"

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    QTFDLinkMap::QTFDLinkMap
 *
 * SYNOPSIS:
 *    QTFDLinkMap::QTFDLinkMap(Qt::Orientation Orient,QSplitter *Parent);
 *
 * PARAMETERS:
 *    Orient [I] -- The splitter's orientation
 *    Parent [I] -- The splitter this is a handle of
 *
 * FUNCTION:
 *    Makes a new link map (made by QTFDSplitter::createHandle()).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    QTFDLinkMap::Associate()
 ******************************************************************************/
QTFDLinkMap::QTFDLinkMap(Qt::Orientation Orient,QSplitter *Parent) :
        QSplitterHandle(Orient,Parent)
{
    Left=nullptr;
    Right=nullptr;
    LeftPane=0;
    PressedOnArrow=false;

    /* So the cursor can change between the arrows and the drag area */
    setMouseTracking(true);
}

/*******************************************************************************
 * NAME:
 *    QTFDLinkMap::sizeHint
 *
 * SYNOPSIS:
 *    QSize QTFDLinkMap::sizeHint() const;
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
QSize QTFDLinkMap::sizeHint() const
{
    return QSize(LINKMAP_WIDTH,100);
}

/*******************************************************************************
 * NAME:
 *    QTFDLinkMap::Associate
 *
 * SYNOPSIS:
 *    void QTFDLinkMap::Associate(QTFDTextEdit *LeftEdit,
 *          QTFDTextEdit *RightEdit,int LeftPaneNum);
 *
 * PARAMETERS:
 *    LeftEdit [I] -- The text pane on the left
 *    RightEdit [I] -- The text pane on the right
 *    LeftPaneNum [I] -- The pane number of the left pane
 *
 * FUNCTION:
 *    Tells the link map which panes it joins.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void QTFDLinkMap::Associate(QTFDTextEdit *LeftEdit,QTFDTextEdit *RightEdit,
        int LeftPaneNum)
{
    Left=LeftEdit;
    Right=RightEdit;
    LeftPane=LeftPaneNum;
    update();
}

/*******************************************************************************
 * NAME:
 *    QTFDLinkMap::SetLinks
 *
 * SYNOPSIS:
 *    void QTFDLinkMap::SetLinks(const std::vector<struct UIFDVLink> &NewLinks);
 *
 * PARAMETERS:
 *    NewLinks [I] -- The chunks to draw
 *
 * FUNCTION:
 *    Sets the chunks that join the two panes.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void QTFDLinkMap::SetLinks(const std::vector<struct UIFDVLink> &NewLinks)
{
    Links=NewLinks;
    update();
}

/*******************************************************************************
 * NAME:
 *    QTFDLinkMap::EditorOffset
 *
 * SYNOPSIS:
 *    double QTFDLinkMap::EditorOffset(QTFDTextEdit *Edit);
 *
 * PARAMETERS:
 *    Edit [I] -- The editor
 *
 * FUNCTION:
 *    Gets how far down the editor's viewport is from the top of this
 *    widget.
 *
 * RETURNS:
 *    The offset in pixels.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
double QTFDLinkMap::EditorOffset(QTFDTextEdit *Edit)
{
    QWidget *Top;

    Top=window();
    return Edit->viewport()->mapTo(Top,QPoint(0,0)).y()-
            mapTo(Top,QPoint(0,0)).y();
}

/*******************************************************************************
 * NAME:
 *    QTFDLinkMap::paintEvent
 *
 * SYNOPSIS:
 *    void QTFDLinkMap::paintEvent(QPaintEvent *Event);
 *
 * PARAMETERS:
 *    Event [I] -- The paint event
 *
 * FUNCTION:
 *    Draws the bands that join matching chunks, the push arrows and the
 *    delete buttons.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void QTFDLinkMap::paintEvent(QPaintEvent *Event)
{
    QPainter Painter(this);
    static QPixmap ArrowRight;
    static QPixmap ArrowLeft;
    static QPixmap DeleteRight;
    static QPixmap DeleteLeft;
    QPainterPath Path;
    struct ArrowHit Hit;
    double OffL;
    double OffR;
    double W;
    double H;
    double F0;
    double F1;
    double T0;
    double T1;
    double Mid;
    double AY;
    unsigned int r;
    bool LeftEditable;
    bool RightEditable;

    (void)Event;
    Painter.fillRect(rect(),palette().color(QPalette::Window));
    Arrows.clear();
    if(Left==nullptr || Right==nullptr)
        return;

    /* The images point right; they are mirrored for right to left */
    if(ArrowRight.isNull())
    {
        ArrowRight=QPixmap(ARROW_IMAGE);
        ArrowLeft=ArrowRight.transformed(QTransform().scale(-1,1));
        DeleteRight=QPixmap(ARROW_DEL_IMAGE);
        DeleteLeft=DeleteRight.transformed(QTransform().scale(-1,1));
    }

    Painter.setRenderHint(QPainter::Antialiasing);
    OffL=EditorOffset(Left);
    OffR=EditorOffset(Right);
    W=width();
    H=height();
    Mid=W/2;
    LeftEditable=!Left->isReadOnly();
    RightEditable=!Right->isReadOnly();

    for(r=0;r<Links.size();r++)
    {
        const struct UIFDVLink &L=Links[r];
        F0=Left->LineTopY(L.StartA)+OffL;
        F1=Left->LineTopY(L.EndA)+OffL;
        T0=Right->LineTopY(L.StartB)+OffR;
        T1=Right->LineTopY(L.EndB)+OffR;
        F1=(F1==F0)?F1:F1-1;
        T1=(T1==T0)?T1:T1-1;

        /* Cull chunks that are completely off screen */
        if(((F0<0 && F1<0) || (F0>H && F1>H)) &&
                ((T0<0 && T1<0) || (T0>H && T1>H)))
        {
            continue;
        }

        Path=QPainterPath();
        Path.moveTo(-0.5,F0-0.5);
        Path.cubicTo(Mid,F0-0.5,Mid,T0-0.5,W+0.5,T0-0.5);
        Path.lineTo(W+0.5,T1+0.5);
        Path.cubicTo(Mid,T1+0.5,Mid,F1+0.5,-0.5,F1+0.5);
        Path.closeSubpath();
        Painter.fillPath(Path,QTColor_ChunkFill(L.Tag));
        if(L.Current)
            Painter.fillPath(Path,QTColor_CurrentChunk());
        Painter.setPen(QPen(QTColor_ChunkLine(L.Tag),1.0));
        Painter.drawPath(Path);

        /* Arrow on the left side pushes left -> right */
        if(RightEditable && L.StartA!=L.EndA)
        {
            AY=F0+1;
            Painter.drawPixmap(QPointF(1,AY),ArrowRight);
            Hit.Rect=QRectF(0,AY-2,ARROW_W+4,ARROW_H+4);
            Hit.Link=r;
            Hit.FromLeft=true;
            Hit.IsDelete=false;
            Arrows.push_back(Hit);
        }
        /* Arrow on the right side pushes right -> left */
        if(LeftEditable && L.StartB!=L.EndB)
        {
            AY=T0+1;
            Painter.drawPixmap(QPointF(W-1-ARROW_W,AY),ArrowLeft);
            Hit.Rect=QRectF(W-ARROW_W-4,AY-2,ARROW_W+4,ARROW_H+4);
            Hit.Link=r;
            Hit.FromLeft=false;
            Hit.IsDelete=false;
            Arrows.push_back(Hit);
        }
        /* The left side is missing the lines: delete them from the right */
        if(RightEditable && L.StartA==L.EndA && L.StartB!=L.EndB)
        {
            AY=F0+1;
            Painter.drawPixmap(QPointF(1,AY),DeleteRight);
            Hit.Rect=QRectF(0,AY-2,ARROW_W+4,ARROW_H+4);
            Hit.Link=r;
            Hit.FromLeft=false;
            Hit.IsDelete=true;
            Arrows.push_back(Hit);
        }
        /* The right side is missing the lines: delete them from the left */
        if(LeftEditable && L.StartB==L.EndB && L.StartA!=L.EndA)
        {
            AY=T0+1;
            Painter.drawPixmap(QPointF(W-1-ARROW_W,AY),DeleteLeft);
            Hit.Rect=QRectF(W-ARROW_W-4,AY-2,ARROW_W+4,ARROW_H+4);
            Hit.Link=r;
            Hit.FromLeft=true;
            Hit.IsDelete=true;
            Arrows.push_back(Hit);
        }
    }
}

/*******************************************************************************
 * NAME:
 *    QTFDLinkMap::SendAction
 *
 * SYNOPSIS:
 *    void QTFDLinkMap::SendAction(const struct ArrowHit &Hit,int Action);
 *
 * PARAMETERS:
 *    Hit [I] -- The arrow that was clicked
 *    Action [I] -- The e_UIChunkActionType to do
 *
 * FUNCTION:
 *    Emits the ChunkAction signal for an arrow.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void QTFDLinkMap::SendAction(const struct ArrowHit &Hit,int Action)
{
    const struct UIFDVLink &L=Links[Hit.Link];

    if(Hit.FromLeft)
    {
        emit ChunkAction(LeftPane,LeftPane+1,L.StartA,L.EndA,L.StartB,
                L.EndB,Action);
    }
    else
    {
        emit ChunkAction(LeftPane+1,LeftPane,L.StartB,L.EndB,L.StartA,
                L.EndA,Action);
    }
}

/*******************************************************************************
 * NAME:
 *    QTFDLinkMap::mousePressEvent
 *
 * SYNOPSIS:
 *    void QTFDLinkMap::mousePressEvent(QMouseEvent *Event);
 *
 * PARAMETERS:
 *    Event [I] -- The mouse event
 *
 * FUNCTION:
 *    Handles clicks on the arrows and the delete buttons.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void QTFDLinkMap::mousePressEvent(QMouseEvent *Event)
{
    QMenu Menu;
    QAction *Replace;
    QAction *Delete;
    QAction *CopyUp;
    QAction *CopyDown;
    QAction *Picked;
    int r;
    int Action;
    Qt::KeyboardModifiers Mods;

    r=ArrowAt(Event->position());
    PressedOnArrow=(r>=0);
    if(r>=0)
    {
        if(Arrows[r].Link>=(int)Links.size())
            return;

        if(Event->button()==Qt::RightButton)
        {
            /* There is nothing to copy from a delete button's side */
            Replace=nullptr;
            CopyUp=nullptr;
            CopyDown=nullptr;
            if(!Arrows[r].IsDelete)
                Replace=Menu.addAction("Replace");
            Delete=Menu.addAction("Delete");
            if(!Arrows[r].IsDelete)
            {
                CopyUp=Menu.addAction("Copy Above");
                CopyDown=Menu.addAction("Copy Below");
            }
            Picked=Menu.exec(Event->globalPosition().toPoint());
            if(Picked==nullptr)
                return;
            if(Picked==Replace)
                SendAction(Arrows[r],e_UIChunkAction_Replace);
            else if(Picked==Delete)
                SendAction(Arrows[r],e_UIChunkAction_Delete);
            else if(Picked==CopyUp)
                SendAction(Arrows[r],e_UIChunkAction_CopyUp);
            else if(Picked==CopyDown)
                SendAction(Arrows[r],e_UIChunkAction_CopyDown);
            return;
        }

        Mods=Event->modifiers();
        if(Arrows[r].IsDelete)
            Action=e_UIChunkAction_Delete;
        else if((Mods&Qt::ControlModifier) && (Mods&Qt::ShiftModifier))
            Action=e_UIChunkAction_CopyDown;
        else if(Mods&Qt::ControlModifier)
            Action=e_UIChunkAction_CopyUp;
        else if(Mods&Qt::ShiftModifier)
            Action=e_UIChunkAction_Delete;
        else
            Action=e_UIChunkAction_Replace;
        SendAction(Arrows[r],Action);
        return;
    }

    /* Not on an arrow, so this starts dragging the divider */
    QSplitterHandle::mousePressEvent(Event);
}

/*******************************************************************************
 * NAME:
 *    QTFDLinkMap::mouseMoveEvent
 *
 * SYNOPSIS:
 *    void QTFDLinkMap::mouseMoveEvent(QMouseEvent *Event);
 *    void QTFDLinkMap::mouseReleaseEvent(QMouseEvent *Event);
 *
 * PARAMETERS:
 *    Event [I] -- The mouse event
 *
 * FUNCTION:
 *    Drags the divider (unless the press was on an arrow).  When no button
 *    is down the cursor shows if the mouse is over an arrow (click) or the
 *    drag area.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    QTFDLinkMap::mousePressEvent()
 ******************************************************************************/
void QTFDLinkMap::mouseMoveEvent(QMouseEvent *Event)
{
    if(Event->buttons()==Qt::NoButton)
    {
        if(ArrowAt(Event->position())>=0)
            setCursor(Qt::PointingHandCursor);
        else
            setCursor(Qt::SplitHCursor);
        return;
    }
    if(PressedOnArrow)
        return;
    QSplitterHandle::mouseMoveEvent(Event);
}

void QTFDLinkMap::mouseReleaseEvent(QMouseEvent *Event)
{
    if(PressedOnArrow)
    {
        PressedOnArrow=false;
        return;
    }
    QSplitterHandle::mouseReleaseEvent(Event);
}

/*******************************************************************************
 * NAME:
 *    QTFDLinkMap::mouseDoubleClickEvent
 *
 * SYNOPSIS:
 *    void QTFDLinkMap::mouseDoubleClickEvent(QMouseEvent *Event);
 *
 * PARAMETERS:
 *    Event [I] -- The mouse event
 *
 * FUNCTION:
 *    Double clicking the drag area asks for the panes to be made equal.
 *    A double click on an arrow is just another click on it (so clicking
 *    arrows quickly still applies each change).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void QTFDLinkMap::mouseDoubleClickEvent(QMouseEvent *Event)
{
    if(ArrowAt(Event->position())>=0)
    {
        mousePressEvent(Event);
        return;
    }
    if(Event->button()==Qt::LeftButton)
        emit DoubleClicked();
}

/*******************************************************************************
 * NAME:
 *    QTFDLinkMap::ArrowAt
 *
 * SYNOPSIS:
 *    int QTFDLinkMap::ArrowAt(const QPointF &Pos);
 *
 * PARAMETERS:
 *    Pos [I] -- The position in the link map
 *
 * FUNCTION:
 *    Finds the arrow (or delete button) under a point.  If they overlap
 *    (tiny fonts) it's the one drawn on top.
 *
 * RETURNS:
 *    The index into 'Arrows' or -1 if the point isn't on an arrow.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
int QTFDLinkMap::ArrowAt(const QPointF &Pos)
{
    int r;

    for(r=(int)Arrows.size()-1;r>=0;r--)
        if(Arrows[r].Rect.contains(Pos))
            return r;
    return -1;
}

/*******************************************************************************
 * NAME:
 *    QTFDLinkMap::wheelEvent
 *
 * SYNOPSIS:
 *    void QTFDLinkMap::wheelEvent(QWheelEvent *Event);
 *
 * PARAMETERS:
 *    Event [I] -- The wheel event
 *
 * FUNCTION:
 *    The mouse wheel on the link map moves between changes.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void QTFDLinkMap::wheelEvent(QWheelEvent *Event)
{
    if(Event->angleDelta().y()>0)
        emit Wheel(-1);
    else if(Event->angleDelta().y()<0)
        emit Wheel(1);
    Event->accept();
}
