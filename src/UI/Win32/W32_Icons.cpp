/*******************************************************************************
 * FILENAME:
 *    W32_Icons.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file loads the icons (.png files that are stored in the .exe).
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
#include "UI/Win32/W32_Icons.h"
#include <string.h>

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/

/*** VARIABLE DEFINITIONS     ***/
/* The resource for each icon (in the same order as e_W32IconType) */
static const wchar_t *m_IconNames[e_W32IconMAX]=
{
    L"ICON_ADD",
    L"ICON_APPLICATION_TILE_HORIZONTAL",
    L"ICON_ARROW_DOWN",
    L"ICON_ARROW_JOIN",
    L"ICON_ARROW_LEFT",
    L"ICON_ARROW_OUT",
    L"ICON_ARROW_REDO",
    L"ICON_ARROW_REFRESH",
    L"ICON_ARROW_RIGHT",
    L"ICON_ARROW_ROTATE_ANTICLOCKWISE",
    L"ICON_ARROW_SWITCH",
    L"ICON_ARROW_UNDO",
    L"ICON_ARROW_UP",
    L"ICON_BULLET_TOGGLE_MINUS",
    L"ICON_BULLET_TOGGLE_PLUS",
    L"ICON_COG",
    L"ICON_CROSS",
    L"ICON_CUT",
    L"ICON_DATABASE_GO",
    L"ICON_DATABASE_REFRESH",
    L"ICON_DATABASE_SAVE",
    L"ICON_DELETE",
    L"ICON_DISK",
    L"ICON_DISK_MULTIPLE",
    L"ICON_DOOR_OUT",
    L"ICON_ERROR",
    L"ICON_ERROR_GO",
    L"ICON_EXCLAMATION",
    L"ICON_FIND",
    L"ICON_FOLDER",
    L"ICON_FOLDER_GO",
    L"ICON_FOLDER_PAGE",
    L"ICON_INFORMATION",
    L"ICON_LINK",
    L"ICON_LINK_ADD",
    L"ICON_LINK_BREAK",
    L"ICON_PAGE_ADD",
    L"ICON_PAGE_COPY",
    L"ICON_PAGE_EDIT",
    L"ICON_PAGE_LINK",
    L"ICON_PAGE_PASTE",
    L"ICON_PAGE_SAVE",
    L"ICON_PAGE_WHITE",
    L"ICON_PAGE_WHITE_CODE",
    L"ICON_PAGE_WHITE_COPY",
    L"ICON_PAGE_WHITE_DELETE",
    L"ICON_RESULTSET_NEXT",
    L"ICON_RESULTSET_PREVIOUS",
    L"ICON_STOP",
    L"ICON_TAG_BLUE",
    L"ICON_TAG_BLUE_ADD",
    L"ICON_TEXT_LIST_NUMBERS",
    L"ICON_TEXT_REPLACE",
    L"ICON_TICK",
    L"ICON_ZOOM",
    L"ICON_ZOOM_IN",
    L"ICON_ZOOM_OUT",
};

static ULONG_PTR m_GdiPlusToken;
static HICON m_Icons[e_W32IconMAX];
static HBITMAP m_MenuBitmaps[e_W32IconMAX];
static HIMAGELIST m_ImageList;

/*******************************************************************************
 * NAME:
 *    W32Icon_Init
 *
 * SYNOPSIS:
 *    bool W32Icon_Init(void);
 *    void W32Icon_Shutdown(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Starts GDI+ (which reads the .png files) / frees all the icons and stops
 *    GDI+.
 *
 * RETURNS:
 *    true -- Ready to use
 *    false -- There was an error
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool W32Icon_Init(void)
{
    Gdiplus::GdiplusStartupInput Input;

    return Gdiplus::GdiplusStartup(&m_GdiPlusToken,&Input,NULL)==Gdiplus::Ok;
}

void W32Icon_Shutdown(void)
{
    int r;

    for(r=0;r<e_W32IconMAX;r++)
    {
        if(m_Icons[r]!=NULL)
            DestroyIcon(m_Icons[r]);
        if(m_MenuBitmaps[r]!=NULL)
            DeleteObject(m_MenuBitmaps[r]);
        m_Icons[r]=NULL;
        m_MenuBitmaps[r]=NULL;
    }
    if(m_ImageList!=NULL)
        ImageList_Destroy(m_ImageList);
    m_ImageList=NULL;
    Gdiplus::GdiplusShutdown(m_GdiPlusToken);
}

/*******************************************************************************
 * NAME:
 *    W32Icon_LoadImage
 *
 * SYNOPSIS:
 *    Gdiplus::Bitmap *W32Icon_LoadImage(const wchar_t *Name,int Width,
 *          int Height);
 *
 * PARAMETERS:
 *    Name [I] -- The name of the RCDATA resource with the .png
 *    Width [I] -- The width to make the image
 *    Height [I] -- The height to make the image
 *
 * FUNCTION:
 *    Loads an image from the .exe.
 *
 * RETURNS:
 *    The image (use delete to free it) or NULL if there was an error.
 *
 * SEE ALSO:
 *    W32Icon_Get()
 ******************************************************************************/
Gdiplus::Bitmap *W32Icon_LoadImage(const wchar_t *Name,int Width,int Height)
{
    Gdiplus::Bitmap *Source;
    Gdiplus::Bitmap *Image;
    IStream *Stream;
    HRSRC Res;
    HGLOBAL Loaded;
    HGLOBAL Copy;
    void *Dest;
    DWORD Size;

    Res=FindResourceW(W32_Instance(),Name,(LPCWSTR)RT_RCDATA);
    if(Res==NULL)
        return NULL;
    Size=SizeofResource(W32_Instance(),Res);
    Loaded=LoadResource(W32_Instance(),Res);
    if(Loaded==NULL || Size==0)
        return NULL;

    /* GDI+ reads from a stream and the stream needs its own memory */
    Copy=GlobalAlloc(GMEM_MOVEABLE,Size);
    if(Copy==NULL)
        return NULL;
    Dest=GlobalLock(Copy);
    memcpy(Dest,LockResource(Loaded),Size);
    GlobalUnlock(Copy);
    if(FAILED(CreateStreamOnHGlobal(Copy,TRUE,&Stream)))
    {
        GlobalFree(Copy);
        return NULL;
    }

    /* The source must be freed before the stream it reads from */
    Image=NULL;
    Source=Gdiplus::Bitmap::FromStream(Stream);
    if(Source!=NULL && Source->GetLastStatus()==Gdiplus::Ok)
    {
        Image=new Gdiplus::Bitmap(Width,Height,PixelFormat32bppPARGB);
        Gdiplus::Graphics Draw(Image);
        Gdiplus::ImageAttributes Attr;
        Draw.SetInterpolationMode(
                Gdiplus::InterpolationModeHighQualityBicubic);
        Draw.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
        /* Stop the edges from being mixed with what is outside the image */
        Attr.SetWrapMode(Gdiplus::WrapModeTileFlipXY);
        Draw.DrawImage(Source,Gdiplus::Rect(0,0,Width,Height),0,0,
                Source->GetWidth(),Source->GetHeight(),Gdiplus::UnitPixel,
                &Attr);
    }
    delete Source;
    Stream->Release();
    return Image;
}

/*******************************************************************************
 * NAME:
 *    W32Icon_Get
 *
 * SYNOPSIS:
 *    HICON W32Icon_Get(e_W32IconType Icon);
 *    HBITMAP W32Icon_GetMenuBitmap(e_W32IconType Icon);
 *    HIMAGELIST W32Icon_GetImageList(void);
 *
 * PARAMETERS:
 *    Icon [I] -- The icon to get
 *
 * FUNCTION:
 *    Gets an icon as an icon (for buttons), as a bitmap (for menu items), or
 *    gets an image list with all the icons in it (for tool bars and lists).
 *    They are loaded the first time they are used.
 *
 * RETURNS:
 *    The icon / bitmap / list (shared, do not free it), or NULL if there was
 *    an error.
 *
 * SEE ALSO:
 *    W32Icon_LoadImage()
 ******************************************************************************/
HICON W32Icon_Get(e_W32IconType Icon)
{
    Gdiplus::Bitmap *Image;

    if(Icon<0 || Icon>=e_W32IconMAX)
        return NULL;
    if(m_Icons[Icon]==NULL)
    {
        Image=W32Icon_LoadImage(m_IconNames[Icon],W32_Scale(W32ICON_SIZE),
                W32_Scale(W32ICON_SIZE));
        if(Image!=NULL)
            Image->GetHICON(&m_Icons[Icon]);
        delete Image;
    }
    return m_Icons[Icon];
}

HBITMAP W32Icon_GetMenuBitmap(e_W32IconType Icon)
{
    Gdiplus::BitmapData Data;
    Gdiplus::Bitmap *Image;
    BITMAPINFO Info;
    void *Bits;
    int Size;

    if(Icon<0 || Icon>=e_W32IconMAX)
        return NULL;
    if(m_MenuBitmaps[Icon]!=NULL)
        return m_MenuBitmaps[Icon];

    Size=W32_Scale(W32ICON_SIZE);
    Image=W32Icon_LoadImage(m_IconNames[Icon],Size,Size);
    if(Image==NULL)
        return NULL;

    memset(&Info,0,sizeof(Info));
    Info.bmiHeader.biSize=sizeof(Info.bmiHeader);
    Info.bmiHeader.biWidth=Size;
    Info.bmiHeader.biHeight=-Size;      // Top down
    Info.bmiHeader.biPlanes=1;
    Info.bmiHeader.biBitCount=32;
    Info.bmiHeader.biCompression=BI_RGB;
    Bits=NULL;
    m_MenuBitmaps[Icon]=CreateDIBSection(NULL,&Info,DIB_RGB_COLORS,&Bits,NULL,
            0);
    if(m_MenuBitmaps[Icon]!=NULL)
    {
        /* Menus need the colours multiplied by the alpha (PARGB) */
        Gdiplus::Rect All(0,0,Size,Size);
        Data.Width=Size;
        Data.Height=Size;
        Data.Stride=Size*4;
        Data.PixelFormat=PixelFormat32bppPARGB;
        Data.Scan0=Bits;
        Data.Reserved=0;
        if(Image->LockBits(&All,Gdiplus::ImageLockModeRead|
                Gdiplus::ImageLockModeUserInputBuf,PixelFormat32bppPARGB,
                &Data)==Gdiplus::Ok)
        {
            Image->UnlockBits(&Data);
        }
    }
    delete Image;
    return m_MenuBitmaps[Icon];
}

HIMAGELIST W32Icon_GetImageList(void)
{
    int Size;
    int r;

    if(m_ImageList==NULL)
    {
        Size=W32_Scale(W32ICON_SIZE);
        m_ImageList=ImageList_Create(Size,Size,ILC_COLOR32|ILC_MASK,
                e_W32IconMAX,1);
        for(r=0;r<e_W32IconMAX;r++)
            ImageList_AddIcon(m_ImageList,W32Icon_Get((e_W32IconType)r));
    }
    return m_ImageList;
}
