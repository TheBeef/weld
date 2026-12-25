/*******************************************************************************
 * FILENAME:
 *    W32_FDLinkMap.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the link map.  This is the area between two panes that
 *    joins the matching chunks and has the arrows for copying changes.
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
#include "UI/Win32/W32_FDLinkMap.h"
#include "UI/Win32/W32_Colors.h"
#include "UI/Win32/W32_Icons.h"

/*** DEFINES                  ***/
#define LINKMAP_CLASS           L"WeldLinkMap"

/* The size of the arrow images (before scaling) */
#define ARROW_W                 13
#define ARROW_H                 12

/* The dots that show the divider can be dragged */
#define GRIP_DOT_SIZE           2       // Width and height of a dot
#define GRIP_DOT_STEP           5       // From the top of one dot to the next
#define GRIP_ALPHA              90      // How dark the dots are (0-255)

/* Right click menu ID's (0 is for when nothing was picked) */
#define ID_ACTION_FIRST         1       // + e_UIChunkActionType

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/
static Gdiplus::Color ToGdiPlus(COLORREF Color);

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    ToGdiPlus
 *
 * SYNOPSIS:
 *    static Gdiplus::Color ToGdiPlus(COLORREF Color);
 *
 * PARAMETERS:
 *    Color [I] -- The colour to convert
 *
 * FUNCTION:
 *    Converts a Windows colour into a GDI+ one.
 *
 * RETURNS:
 *    The GDI+ colour.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static Gdiplus::Color ToGdiPlus(COLORREF Color)
{
    return Gdiplus::Color(GetRValue(Color),GetGValue(Color),
            GetBValue(Color));
}

/*******************************************************************************
 * NAME:
 *    W32FDLinkMap::W32FDLinkMap
 *
 * SYNOPSIS:
 *    W32FDLinkMap::W32FDLinkMap();
 *    W32FDLinkMap::~W32FDLinkMap();
 *    bool W32FDLinkMap::Create(HWND Parent,W32FDLinkMapOwner *NewOwner,
 *          W32FDTextEdit *LeftEdit,W32FDTextEdit *RightEdit,
 *          int LeftPaneNum);
 *
 * PARAMETERS:
 *    Parent [I] -- The window to put the link map in
 *    NewOwner [I] -- What to tell about clicks
 *    LeftEdit [I] -- The text pane on the left
 *    RightEdit [I] -- The text pane on the right
 *    LeftPaneNum [I] -- The pane number of the left pane
 *
 * FUNCTION:
 *    Sets up / frees / makes the link map.
 *
 * RETURNS:
 *    true -- The link map was made
 *    false -- There was an error
 *
 * SEE ALSO:
 *
 ******************************************************************************/
W32FDLinkMap::W32FDLinkMap()
{
    Win=NULL;
    Owner=NULL;
    Left=NULL;
    Right=NULL;
    LeftPane=0;
    ArrowRight=NULL;
    ArrowLeft=NULL;
    WheelLeft=0;
    Dragging=false;
    DragOffset=0;
}

W32FDLinkMap::~W32FDLinkMap()
{
    delete ArrowRight;
    delete ArrowLeft;
}

bool W32FDLinkMap::Create(HWND Parent,W32FDLinkMapOwner *NewOwner,
        W32FDTextEdit *LeftEdit,W32FDTextEdit *RightEdit,int LeftPaneNum)
{
    Owner=NewOwner;
    Left=LeftEdit;
    Right=RightEdit;
    LeftPane=LeftPaneNum;

    /* The image points right, so mirror it for the other one */
    ArrowRight=W32Icon_LoadImage(L"COPY_ARROW",W32_Scale(ARROW_W),
            W32_Scale(ARROW_H));
    ArrowLeft=W32Icon_LoadImage(L"COPY_ARROW",W32_Scale(ARROW_W),
            W32_Scale(ARROW_H));
    if(ArrowLeft!=NULL)
        ArrowLeft->RotateFlip(Gdiplus::RotateNoneFlipX);

    if(!W32_RegisterClass(LINKMAP_CLASS,WindowProc,CS_HREDRAW|CS_VREDRAW|
            CS_DBLCLKS,IDC_SIZEWE,NULL))
    {
        return false;
    }
    Win=W32_MakeWindow(Parent,LINKMAP_CLASS,L"",WS_VISIBLE,0,0,this);
    return Win!=NULL;
}

/*******************************************************************************
 * NAME:
 *    W32FDLinkMap::SetLinks
 *
 * SYNOPSIS:
 *    void W32FDLinkMap::SetLinks(
 *          const std::vector<struct UIFDVLink> &NewLinks);
 *    void W32FDLinkMap::Redraw(void);
 *
 * PARAMETERS:
 *    NewLinks [I] -- The chunks to draw
 *
 * FUNCTION:
 *    Sets the chunks that join the two panes / draws them again.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void W32FDLinkMap::SetLinks(const std::vector<struct UIFDVLink> &NewLinks)
{
    Links=NewLinks;
    /* The arrows are for the old links */
    Arrows.clear();
    Redraw();
}

void W32FDLinkMap::Redraw(void)
{
    InvalidateRect(Win,NULL,FALSE);
}

/*******************************************************************************
 * NAME:
 *    W32FDLinkMap::EditorOffset
 *
 * SYNOPSIS:
 *    int W32FDLinkMap::EditorOffset(W32FDTextEdit *Edit);
 *
 * PARAMETERS:
 *    Edit [I] -- The editor
 *
 * FUNCTION:
 *    Gets how far down the editor is from the top of this window.
 *
 * RETURNS:
 *    The offset in pixels.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
int W32FDLinkMap::EditorOffset(W32FDTextEdit *Edit)
{
    POINT Pos;

    Pos.x=0;
    Pos.y=0;
    MapWindowPoints(Edit->Win,Win,&Pos,1);
    return Pos.y;
}

/*******************************************************************************
 * NAME:
 *    W32FDLinkMap::Paint
 *
 * SYNOPSIS:
 *    void W32FDLinkMap::Paint(void);
 *    void W32FDLinkMap::PaintLink(Gdiplus::Graphics &Draw,int Index,
 *          const RECT &Client,int OffsetL,int OffsetR);
 *    void W32FDLinkMap::PaintArrow(Gdiplus::Graphics &Draw,int Index,
 *          bool OnLeft,double y,const RECT &Client,bool FromLeft,
 *          bool IsDelete);
 *    void W32FDLinkMap::PaintGrip(HDC DC,const RECT &Client);
 *
 * PARAMETERS:
 *    Draw [I] -- What to draw with
 *    Index [I] -- The index of the chunk
 *    Client [I] -- The size of the window
 *    OffsetL [I] -- How far down the left pane is
 *    OffsetR [I] -- How far down the right pane is
 *    OnLeft [I] -- Put the arrow on the left side
 *    y [I] -- The y position of the arrow
 *    FromLeft [I] -- Clicking the arrow uses the text in the left pane
 *    IsDelete [I] -- Clicking the arrow deletes text
 *    DC [I] -- Where to draw
 *
 * FUNCTION:
 *    Draws the bands that join matching chunks, the push arrows, the delete
 *    buttons, and the dots that show the divider can be dragged.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void W32FDLinkMap::Paint(void)
{
    W32PaintBuffer Paint(Win);
    int OffsetL;
    int OffsetR;
    int r;

    W32_FillRect(Paint.DC,0,0,Paint.Client.right,Paint.Client.bottom,
            GetSysColor(COLOR_BTNFACE));
    Arrows.clear();
    OffsetL=EditorOffset(Left);
    OffsetR=EditorOffset(Right);

    /* This must be finished with before the buffer is copied to the screen */
    {
        Gdiplus::Graphics Draw(Paint.DC);
        Draw.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        for(r=0;r<(int)Links.size();r++)
            PaintLink(Draw,r,Paint.Client,OffsetL,OffsetR);
    }

    /* Last, so the dots are in front of the bands */
    PaintGrip(Paint.DC,Paint.Client);
}

void W32FDLinkMap::PaintLink(Gdiplus::Graphics &Draw,int Index,
        const RECT &Client,int OffsetL,int OffsetR)
{
    const struct UIFDVLink &L=Links[Index];
    Gdiplus::GraphicsPath Path;
    double L0;              // The top and bottom on the left side
    double L1;
    double R0;              // The top and bottom on the right side
    double R1;
    double H;
    float Mid;
    float W;

    L0=Left->LineTopY(L.StartA)+OffsetL;
    L1=Left->LineTopY(L.EndA)+OffsetL;
    R0=Right->LineTopY(L.StartB)+OffsetR;
    R1=Right->LineTopY(L.EndB)+OffsetR;

    /* Skip chunks that are completely off screen */
    H=Client.bottom;
    if(((L0<0 && L1<0) || (L0>H && L1>H)) &&
            ((R0<0 && R1<0) || (R0>H && R1>H)))
    {
        return;
    }

    W=(float)Client.right;
    Mid=W/2;
    Path.AddBezier(-1.0f,(float)L0,Mid,(float)L0,Mid,(float)R0,W,(float)R0);
    Path.AddLine(W,(float)R0,W,(float)R1);
    Path.AddBezier(W,(float)R1,Mid,(float)R1,Mid,(float)L1,-1.0f,(float)L1);
    Path.CloseFigure();
    Gdiplus::SolidBrush Brush(ToGdiPlus(W32Color_ChunkFill(L.Tag,
            L.Current)));
    Gdiplus::Pen Pen(ToGdiPlus(W32Color_ChunkLine(L.Tag)),1.0f);
    Draw.FillPath(&Brush,&Path);
    Draw.DrawPath(&Pen,&Path);

    /* Each side with text has an arrow to copy it to the other side.  If a
       side has no text then its arrow deletes the text on the other side. */
    if(!Right->IsReadOnly())
    {
        PaintArrow(Draw,Index,true,L0+1,Client,L.StartA!=L.EndA,
                L.StartA==L.EndA);
    }
    if(!Left->IsReadOnly())
    {
        PaintArrow(Draw,Index,false,R0+1,Client,L.StartB==L.EndB,
                L.StartB==L.EndB);
    }
}

void W32FDLinkMap::PaintArrow(Gdiplus::Graphics &Draw,int Index,bool OnLeft,
        double y,const RECT &Client,bool FromLeft,bool IsDelete)
{
    Gdiplus::Bitmap *Image;
    struct W32FDArrow Arrow;
    int Width;
    int Height;
    int Border;
    int x;

    if(y<-W32_Scale(ARROW_H) || y>Client.bottom)
        return;
    Width=W32_Scale(ARROW_W);
    Height=W32_Scale(ARROW_H);
    Border=W32_Scale(2);
    x=OnLeft?1:Client.right-1-Width;
    Image=OnLeft?ArrowRight:ArrowLeft;
    if(Image!=NULL)
        Draw.DrawImage(Image,x,(int)y,Width,Height);

    /* Make them a bit bigger so they are easier to click on */
    SetRect(&Arrow.Rect,x-Border,(int)y-Border,x+Width+Border,
            (int)y+Height+Border);
    Arrow.Link=Index;
    Arrow.FromLeft=FromLeft;
    Arrow.IsDelete=IsDelete;
    Arrows.push_back(Arrow);
}

void W32FDLinkMap::PaintGrip(HDC DC,const RECT &Client)
{
    COLORREF Color;
    int Size;
    int x;
    int y;

    Size=W32_Scale(GRIP_DOT_SIZE);
    Color=W32_Blend(GetSysColor(COLOR_BTNFACE),GetSysColor(COLOR_BTNTEXT),
            GRIP_ALPHA);
    x=(Client.right-Size)/2;
    for(y=W32_Scale(GRIP_DOT_STEP)/2;y+Size<=Client.bottom;
            y+=W32_Scale(GRIP_DOT_STEP))
    {
        W32_FillRect(DC,x,y,x+Size,y+Size,Color);
    }
}

/*******************************************************************************
 * NAME:
 *    W32FDLinkMap::ArrowAt
 *
 * SYNOPSIS:
 *    int W32FDLinkMap::ArrowAt(int x,int y);
 *    struct UIFDVEventChunk W32FDLinkMap::ArrowChunk(
 *          const struct W32FDArrow &Arrow);
 *
 * PARAMETERS:
 *    x [I] -- The x position in the window
 *    y [I] -- The y position in the window
 *    Arrow [I] -- The arrow
 *
 * FUNCTION:
 *    ArrowAt() finds the arrow under a point.  If they overlap (tiny fonts)
 *    it's the one drawn on top.  ArrowChunk() gets the chunk an arrow is for.
 *
 * RETURNS:
 *    The index into 'Arrows' or -1 if the point isn't on an arrow / the chunk
 *    ('Action' is set to e_UIChunkActionMAX).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
int W32FDLinkMap::ArrowAt(int x,int y)
{
    POINT Pos;
    int r;

    Pos.x=x;
    Pos.y=y;
    for(r=(int)Arrows.size()-1;r>=0;r--)
        if(PtInRect(&Arrows[r].Rect,Pos))
            return r;
    return -1;
}

struct UIFDVEventChunk W32FDLinkMap::ArrowChunk(
        const struct W32FDArrow &Arrow)
{
    const struct UIFDVLink &L=Links[Arrow.Link];
    struct UIFDVEventChunk Chunk;

    if(Arrow.FromLeft)
    {
        Chunk.FromPane=LeftPane;
        Chunk.ToPane=LeftPane+1;
        Chunk.StartA=L.StartA;
        Chunk.EndA=L.EndA;
        Chunk.StartB=L.StartB;
        Chunk.EndB=L.EndB;
    }
    else
    {
        Chunk.FromPane=LeftPane+1;
        Chunk.ToPane=LeftPane;
        Chunk.StartA=L.StartB;
        Chunk.EndA=L.EndB;
        Chunk.StartB=L.StartA;
        Chunk.EndB=L.EndA;
    }
    Chunk.Action=e_UIChunkActionMAX;
    return Chunk;
}

/*******************************************************************************
 * NAME:
 *    W32FDLinkMap::MouseDown
 *
 * SYNOPSIS:
 *    void W32FDLinkMap::MouseDown(int x,int y,WPARAM Keys);
 *    void W32FDLinkMap::RightClick(int x,int y);
 *
 * PARAMETERS:
 *    x [I] -- The x position in the window
 *    y [I] -- The y position in the window
 *    Keys [I] -- The keys that are down (MK_xxx)
 *
 * FUNCTION:
 *    MouseDown() tells the program about a click on an arrow or starts
 *    dragging the divider.  RightClick() shows a menu of the things that can
 *    be done with the arrow.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void W32FDLinkMap::MouseDown(int x,int y,WPARAM Keys)
{
    struct UIFDVEventChunkClick Click;
    int r;

    r=ArrowAt(x,y);
    if(r<0)
    {
        Dragging=true;
        DragOffset=x;
        SetCapture(Win);
        return;
    }

    /* The program decides what the click does */
    Click.Chunk=ArrowChunk(Arrows[r]);
    Click.IsDelete=Arrows[r].IsDelete;
    Click.Mods=0;
    if(Keys&MK_SHIFT)
        Click.Mods|=UIFDV_MOD_SHIFT;
    if(Keys&MK_CONTROL)
        Click.Mods|=UIFDV_MOD_CONTROL;
    Owner->LinkClicked(Click);
}

void W32FDLinkMap::RightClick(int x,int y)
{
    struct UIFDVEventChunk Chunk;
    HMENU Menu;
    POINT Pos;
    int Picked;
    int r;

    r=ArrowAt(x,y);
    if(r<0)
        return;
    Chunk=ArrowChunk(Arrows[r]);

    /* There is nothing to copy from a delete button's side */
    Menu=CreatePopupMenu();
    if(!Arrows[r].IsDelete)
    {
        AppendMenuW(Menu,MF_STRING,ID_ACTION_FIRST+e_UIChunkAction_Replace,
                L"Replace");
    }
    AppendMenuW(Menu,MF_STRING,ID_ACTION_FIRST+e_UIChunkAction_Delete,
            L"Delete");
    if(!Arrows[r].IsDelete)
    {
        AppendMenuW(Menu,MF_STRING,ID_ACTION_FIRST+e_UIChunkAction_CopyUp,
                L"Copy Above");
        AppendMenuW(Menu,MF_STRING,ID_ACTION_FIRST+e_UIChunkAction_CopyDown,
                L"Copy Below");
    }
    Pos.x=x;
    Pos.y=y;
    ClientToScreen(Win,&Pos);
    Picked=TrackPopupMenu(Menu,TPM_RETURNCMD|TPM_RIGHTBUTTON,Pos.x,Pos.y,0,
            Win,NULL);
    DestroyMenu(Menu);
    if(Picked==0)
        return;
    Chunk.Action=(e_UIChunkActionType)(Picked-ID_ACTION_FIRST);
    Owner->LinkAction(Chunk);
}

/*******************************************************************************
 * NAME:
 *    W32FDLinkMap::WindowProc
 *
 * SYNOPSIS:
 *    static LRESULT CALLBACK W32FDLinkMap::WindowProc(HWND Win,UINT Msg,
 *          WPARAM wParam,LPARAM lParam);
 *    LRESULT W32FDLinkMap::HandleMessage(UINT Msg,WPARAM wParam,
 *          LPARAM lParam);
 *
 * PARAMETERS:
 *    Win [I] -- The window
 *    Msg [I] -- The message
 *    wParam [I] -- The first message argument
 *    lParam [I] -- The second message argument
 *
 * FUNCTION:
 *    Handles the messages for the link map.
 *
 * RETURNS:
 *    Depends on the message.
 *
 * NOTES:
 *    A double click on an arrow is just another click on it (so clicking
 *    arrows quickly still applies each change).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
LRESULT CALLBACK W32FDLinkMap::WindowProc(HWND Win,UINT Msg,WPARAM wParam,
        LPARAM lParam)
{
    W32FDLinkMap *This;

    This=(W32FDLinkMap *)W32_GetWindowObject(Win,Msg,lParam);
    if(This==NULL || This->Win==NULL)
        return DefWindowProcW(Win,Msg,wParam,lParam);
    return This->HandleMessage(Msg,wParam,lParam);
}

LRESULT W32FDLinkMap::HandleMessage(UINT Msg,WPARAM wParam,LPARAM lParam)
{
    POINT Pos;
    int x;
    int y;

    x=GET_X_LPARAM(lParam);
    y=GET_Y_LPARAM(lParam);
    switch(Msg)
    {
        case WM_PAINT:
            Paint();
        return 0;
        case WM_ERASEBKGND:
        return 1;
        case WM_SETCURSOR:
            if(LOWORD(lParam)==HTCLIENT)
            {
                GetCursorPos(&Pos);
                ScreenToClient(Win,&Pos);
                if(ArrowAt(Pos.x,Pos.y)>=0)
                {
                    SetCursor(LoadCursorW(NULL,IDC_HAND));
                    return TRUE;
                }
            }
        break;
        case WM_LBUTTONDBLCLK:
            if(ArrowAt(x,y)<0)
            {
                Owner->LinkDoubleClicked();
                return 0;
            }
            MouseDown(x,y,wParam);
        return 0;
        case WM_LBUTTONDOWN:
            MouseDown(x,y,wParam);
        return 0;
        case WM_RBUTTONDOWN:
            RightClick(x,y);
        return 0;
        case WM_MOUSEMOVE:
            if(Dragging)
            {
                Pos.x=x-DragOffset;
                Pos.y=0;
                MapWindowPoints(Win,GetParent(Win),&Pos,1);
                Owner->LinkDragged(LeftPane,Pos.x);
            }
        return 0;
        case WM_LBUTTONUP:
            if(Dragging)
                ReleaseCapture();
        return 0;
        case WM_CAPTURECHANGED:
            Dragging=false;
        return 0;
        case WM_MOUSEWHEEL:
            WheelLeft+=GET_WHEEL_DELTA_WPARAM(wParam);
            if(WheelLeft>=WHEEL_DELTA || WheelLeft<=-WHEEL_DELTA)
            {
                y=WheelLeft>0?-1:1;
                WheelLeft=0;
                Owner->LinkWheel(y);
            }
        return 0;
        default:
        break;
    }
    return DefWindowProcW(Win,Msg,wParam,lParam);
}
