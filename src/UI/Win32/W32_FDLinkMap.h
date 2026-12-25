/*******************************************************************************
 * FILENAME:
 *    W32_FDLinkMap.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the link map.  This is the area between two panes that
 *    joins the matching chunks and has the arrows for copying changes.  It's
 *    also the divider for resizing the panes.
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
#ifndef __W32_FDLINKMAP_H_
#define __W32_FDLINKMAP_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/UIFileDiffView.h"
#include "UI/Win32/W32_Common.h"
#include "UI/Win32/W32_FDTextEdit.h"
#include "UI/Win32/W32_GdiPlus.h"
#include <vector>

/***  DEFINES                          ***/
#define W32LINKMAP_WIDTH        50      // Before scaling

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
/* An arrow (or delete button) that was drawn */
struct W32FDArrow
{
    RECT Rect;
    int Link;               // The index of the chunk
    bool FromLeft;          // The chunk's 'From' side is the left pane
    bool IsDelete;
};

/***  CLASS DEFINITIONS                ***/
/* What the link map tells the view about.  This is the view it's in. */
class W32FDLinkMapOwner
{
    public:
        virtual ~W32FDLinkMapOwner()
        {
        }
        virtual void LinkClicked(const struct UIFDVEventChunkClick &Click)=0;
        virtual void LinkAction(const struct UIFDVEventChunk &Chunk)=0;
        virtual void LinkWheel(int Direction)=0;
        virtual void LinkDoubleClicked(void)=0;
        virtual void LinkDragged(int LeftPane,int x)=0;
};

class W32FDLinkMap
{
    public:
        HWND Win;

        W32FDLinkMap();
        ~W32FDLinkMap();
        bool Create(HWND Parent,W32FDLinkMapOwner *NewOwner,
                W32FDTextEdit *LeftEdit,W32FDTextEdit *RightEdit,
                int LeftPaneNum);
        void SetLinks(const std::vector<struct UIFDVLink> &NewLinks);
        void Redraw(void);

    private:
        W32FDLinkMapOwner *Owner;
        W32FDTextEdit *Left;
        W32FDTextEdit *Right;
        int LeftPane;
        std::vector<struct UIFDVLink> Links;
        std::vector<struct W32FDArrow> Arrows;
        Gdiplus::Bitmap *ArrowRight;
        Gdiplus::Bitmap *ArrowLeft;
        int WheelLeft;
        bool Dragging;
        int DragOffset;         // From the left of the window to the mouse

        static LRESULT CALLBACK WindowProc(HWND Win,UINT Msg,WPARAM wParam,
                LPARAM lParam);
        LRESULT HandleMessage(UINT Msg,WPARAM wParam,LPARAM lParam);
        int EditorOffset(W32FDTextEdit *Edit);
        void Paint(void);
        void PaintLink(Gdiplus::Graphics &Draw,int Index,const RECT &Client,
                int OffsetL,int OffsetR);
        void PaintArrow(Gdiplus::Graphics &Draw,int Index,bool OnLeft,
                double y,const RECT &Client,bool FromLeft,bool IsDelete);
        void PaintGrip(HDC DC,const RECT &Client);
        int ArrowAt(int x,int y);
        struct UIFDVEventChunk ArrowChunk(const struct W32FDArrow &Arrow);
        void MouseDown(int x,int y,WPARAM Keys);
        void RightClick(int x,int y);
};

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/

#endif   /* end of "#ifndef __W32_FDLINKMAP_H_" */
