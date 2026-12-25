/*******************************************************************************
 * FILENAME:
 *    W32_Common.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the helper functions that are used by the rest of the
 *    Win32 GUI.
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
#include "UI/Win32/W32_Common.h"
#include "OS/Win/Win_Str.h"
#include <string.h>

/*** DEFINES                  ***/
#define NORMAL_DPI              96
#define FIXED_FONT_SIZE         10      // In points

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/
static int CALLBACK FontFoundCallback(const LOGFONTW *Font,
        const TEXTMETRICW *Metrics,DWORD Type,LPARAM lParam);

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    W32PaintBuffer::W32PaintBuffer
 *
 * SYNOPSIS:
 *    W32PaintBuffer::W32PaintBuffer(HWND NewWin);
 *    W32PaintBuffer::~W32PaintBuffer();
 *
 * PARAMETERS:
 *    NewWin [I] -- The window that got the WM_PAINT message
 *
 * FUNCTION:
 *    Starts / finishes painting a window.
 *
 * RETURNS:
 *    NONE
 *
 * NOTES:
 *    If the bitmap can't be made then the drawing goes right to the window.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
W32PaintBuffer::W32PaintBuffer(HWND NewWin)
{
    HDC WinDC;

    Win=NewWin;
    OldBitmap=NULL;
    Bitmap=NULL;
    WinDC=BeginPaint(Win,&PS);
    GetClientRect(Win,&Client);

    DC=CreateCompatibleDC(WinDC);
    if(DC!=NULL)
    {
        Bitmap=CreateCompatibleBitmap(WinDC,
                Client.right>0?Client.right:1,
                Client.bottom>0?Client.bottom:1);
    }
    if(DC==NULL || Bitmap==NULL)
    {
        if(DC!=NULL)
            DeleteDC(DC);
        DC=WinDC;
        return;
    }
    OldBitmap=SelectObject(DC,Bitmap);
}

W32PaintBuffer::~W32PaintBuffer()
{
    if(Bitmap!=NULL)
    {
        BitBlt(PS.hdc,PS.rcPaint.left,PS.rcPaint.top,
                PS.rcPaint.right-PS.rcPaint.left,
                PS.rcPaint.bottom-PS.rcPaint.top,DC,PS.rcPaint.left,
                PS.rcPaint.top,SRCCOPY);
        SelectObject(DC,OldBitmap);
        DeleteObject(Bitmap);
        DeleteDC(DC);
    }
    EndPaint(Win,&PS);
}

/*******************************************************************************
 * NAME:
 *    W32_Instance
 *
 * SYNOPSIS:
 *    HINSTANCE W32_Instance(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets the program's instance handle.
 *
 * RETURNS:
 *    The handle.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
HINSTANCE W32_Instance(void)
{
    return GetModuleHandleW(NULL);
}

/*******************************************************************************
 * NAME:
 *    W32_Scale
 *
 * SYNOPSIS:
 *    int W32_Scale(int Pixels);
 *    int W32_Unscale(int Pixels);
 *
 * PARAMETERS:
 *    Pixels [I] -- The size to convert
 *
 * FUNCTION:
 *    W32_Scale() converts a size on a normal (96 DPI) screen into the size to
 *    use on this screen.  W32_Unscale() goes the other way.
 *
 * RETURNS:
 *    The converted size.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
int W32_Scale(int Pixels)
{
    static int DPI=0;
    HDC DC;

    if(DPI==0)
    {
        DC=GetDC(NULL);
        DPI=GetDeviceCaps(DC,LOGPIXELSX);
        ReleaseDC(NULL,DC);
        if(DPI<=0)
            DPI=NORMAL_DPI;
    }
    return MulDiv(Pixels,DPI,NORMAL_DPI);
}

int W32_Unscale(int Pixels)
{
    /* Scaling the normal DPI gives this screen's DPI */
    return MulDiv(Pixels,NORMAL_DPI,W32_Scale(NORMAL_DPI));
}

/*******************************************************************************
 * NAME:
 *    W32_GetUIFont
 *
 * SYNOPSIS:
 *    HFONT W32_GetUIFont(bool Bold,bool Italic,bool StrikeOut);
 *
 * PARAMETERS:
 *    Bold [I] -- Get the bold version
 *    Italic [I] -- Get the italic version
 *    StrikeOut [I] -- Get the version with a line through it
 *
 * FUNCTION:
 *    Gets the font Windows uses for message boxes.  This is used for
 *    everything but the editors.
 *
 * RETURNS:
 *    The font.  This is shared, do not delete it.
 *
 * SEE ALSO:
 *    W32_GetFixedFont()
 ******************************************************************************/
HFONT W32_GetUIFont(bool Bold,bool Italic,bool StrikeOut)
{
    static HFONT Fonts[8];
    NONCLIENTMETRICSW Metrics;
    int Index;

    Index=(Bold?1:0)|(Italic?2:0)|(StrikeOut?4:0);
    if(Fonts[Index]==NULL)
    {
        memset(&Metrics,0,sizeof(Metrics));
        Metrics.cbSize=sizeof(Metrics);
        SystemParametersInfoW(SPI_GETNONCLIENTMETRICS,sizeof(Metrics),
                &Metrics,0);
        if(Bold)
            Metrics.lfMessageFont.lfWeight=FW_BOLD;
        Metrics.lfMessageFont.lfItalic=Italic;
        Metrics.lfMessageFont.lfStrikeOut=StrikeOut;
        Fonts[Index]=CreateFontIndirectW(&Metrics.lfMessageFont);
        if(Fonts[Index]==NULL)
            Fonts[Index]=(HFONT)GetStockObject(DEFAULT_GUI_FONT);
    }
    return Fonts[Index];
}

/*******************************************************************************
 * NAME:
 *    W32_GetFixedFont
 *
 * SYNOPSIS:
 *    HFONT W32_GetFixedFont(void);
 *    std::wstring W32_GetFixedFontName(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets the fixed width font used for patches and the console / the name of
 *    the font to use as the system's fixed width font.
 *
 * RETURNS:
 *    The font (this is shared, do not delete it) / the font's name.
 *
 * SEE ALSO:
 *    W32_GetUIFont()
 ******************************************************************************/
HFONT W32_GetFixedFont(void)
{
    static HFONT Font;

    if(Font==NULL)
    {
        Font=CreateFontW(-W32_Scale(MulDiv(FIXED_FONT_SIZE,NORMAL_DPI,72)),0,
                0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
                OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,DEFAULT_QUALITY,
                FIXED_PITCH|FF_MODERN,W32_GetFixedFontName().c_str());
    }
    return Font;
}

std::wstring W32_GetFixedFontName(void)
{
    static std::wstring Name;

    if(Name.empty())
        Name=W32_IsFontInstalled(L"Consolas")?L"Consolas":L"Courier New";
    return Name;
}

/*******************************************************************************
 * NAME:
 *    FontFoundCallback
 *
 * SYNOPSIS:
 *    static int CALLBACK FontFoundCallback(const LOGFONTW *Font,
 *          const TEXTMETRICW *Metrics,DWORD Type,LPARAM lParam);
 *
 * PARAMETERS:
 *    Font [I] -- The font that was found
 *    Metrics [I] -- The size of the font
 *    Type [I] -- The type of font
 *    lParam [I] -- A pointer to the bool to set
 *
 * FUNCTION:
 *    Called by Windows if W32_IsFontInstalled() finds the font.
 *
 * RETURNS:
 *    0 -- Stop looking
 *
 * SEE ALSO:
 *    W32_IsFontInstalled()
 ******************************************************************************/
static int CALLBACK FontFoundCallback(const LOGFONTW *Font,
        const TEXTMETRICW *Metrics,DWORD Type,LPARAM lParam)
{
    (void)Font;
    (void)Metrics;
    (void)Type;
    *(bool *)lParam=true;
    return 0;
}

/*******************************************************************************
 * NAME:
 *    W32_IsFontInstalled
 *
 * SYNOPSIS:
 *    bool W32_IsFontInstalled(const std::wstring &Name);
 *
 * PARAMETERS:
 *    Name [I] -- The font family to look for
 *
 * FUNCTION:
 *    Checks if there is a font with this name.
 *
 * RETURNS:
 *    true -- The font is installed
 *    false -- There is no font with this name
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool W32_IsFontInstalled(const std::wstring &Name)
{
    LOGFONTW Find;
    HDC DC;
    bool Found;

    if(Name.empty() || Name.size()>=LF_FACESIZE)
        return false;

    memset(&Find,0,sizeof(Find));
    Find.lfCharSet=DEFAULT_CHARSET;
    wcscpy(Find.lfFaceName,Name.c_str());
    Found=false;
    DC=GetDC(NULL);
    EnumFontFamiliesExW(DC,&Find,FontFoundCallback,(LPARAM)&Found,0);
    ReleaseDC(NULL,DC);
    return Found;
}

/*******************************************************************************
 * NAME:
 *    W32_GetFontHeight
 *
 * SYNOPSIS:
 *    int W32_GetFontHeight(HFONT Font);
 *    int W32_GetTextWidth(HFONT Font,const std::wstring &Text);
 *
 * PARAMETERS:
 *    Font [I] -- The font
 *    Text [I] -- The text to measure
 *
 * FUNCTION:
 *    Gets the height of a line / the width of some text.
 *
 * RETURNS:
 *    The size in pixels.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
int W32_GetFontHeight(HFONT Font)
{
    TEXTMETRICW Metrics;
    HGDIOBJ OldFont;
    HDC DC;

    DC=GetDC(NULL);
    OldFont=SelectObject(DC,Font);
    memset(&Metrics,0,sizeof(Metrics));
    GetTextMetricsW(DC,&Metrics);
    SelectObject(DC,OldFont);
    ReleaseDC(NULL,DC);
    return Metrics.tmHeight;
}

int W32_GetTextWidth(HFONT Font,const std::wstring &Text)
{
    HGDIOBJ OldFont;
    SIZE Size;
    HDC DC;

    DC=GetDC(NULL);
    OldFont=SelectObject(DC,Font);
    Size.cx=0;
    GetTextExtentPoint32W(DC,Text.c_str(),(int)Text.size(),&Size);
    SelectObject(DC,OldFont);
    ReleaseDC(NULL,DC);
    return Size.cx;
}

/*******************************************************************************
 * NAME:
 *    W32_RegisterClass
 *
 * SYNOPSIS:
 *    bool W32_RegisterClass(const wchar_t *Name,WNDPROC Proc,UINT Style,
 *          const wchar_t *Cursor,HBRUSH Background);
 *
 * PARAMETERS:
 *    Name [I] -- The name of the new window class
 *    Proc [I] -- The window procedure
 *    Style [I] -- The class style (CS_xxx)
 *    Cursor [I] -- The mouse cursor (IDC_xxx)
 *    Background [I] -- The background brush (NULL if the window draws its own)
 *
 * FUNCTION:
 *    Adds a window class.  It's ok to add the same one more than once.
 *
 * RETURNS:
 *    true -- The class can be used
 *    false -- There was an error
 *
 * SEE ALSO:
 *    W32_MakeWindow()
 ******************************************************************************/
bool W32_RegisterClass(const wchar_t *Name,WNDPROC Proc,UINT Style,
        const wchar_t *Cursor,HBRUSH Background)
{
    WNDCLASSEXW Class;

    memset(&Class,0,sizeof(Class));
    Class.cbSize=sizeof(Class);
    Class.style=Style;
    Class.lpfnWndProc=Proc;
    Class.hInstance=W32_Instance();
    Class.hCursor=LoadCursorW(NULL,Cursor);
    Class.hbrBackground=Background;
    Class.lpszClassName=Name;
    if(RegisterClassExW(&Class)!=0)
        return true;
    return GetLastError()==ERROR_CLASS_ALREADY_EXISTS;
}

/*******************************************************************************
 * NAME:
 *    W32_MakeWindow
 *
 * SYNOPSIS:
 *    HWND W32_MakeWindow(HWND Parent,const wchar_t *Class,
 *          const wchar_t *Text,DWORD Style,DWORD ExStyle,int ID,
 *          void *Param);
 *
 * PARAMETERS:
 *    Parent [I] -- The window to put this one in
 *    Class [I] -- The class of the window to make
 *    Text [I] -- The window's text
 *    Style [I] -- The window style (WS_CHILD is added)
 *    ExStyle [I] -- The extended style (WS_EX_xxx)
 *    ID [I] -- The control ID
 *    Param [I] -- What to send with WM_NCCREATE.  See W32_GetWindowObject()
 *
 * FUNCTION:
 *    Makes a child window that uses the GUI font.  It has no size until it is
 *    moved to where it goes.
 *
 * RETURNS:
 *    The new window or NULL if there was an error.
 *
 * SEE ALSO:
 *    W32_RegisterClass(), W32_GetWindowObject()
 ******************************************************************************/
HWND W32_MakeWindow(HWND Parent,const wchar_t *Class,const wchar_t *Text,
        DWORD Style,DWORD ExStyle,int ID,void *Param)
{
    HWND Win;

    Win=CreateWindowExW(ExStyle,Class,Text,Style|WS_CHILD,0,0,0,0,Parent,
            (HMENU)(INT_PTR)ID,W32_Instance(),Param);
    if(Win!=NULL)
        SendMessageW(Win,WM_SETFONT,(WPARAM)W32_GetUIFont(),FALSE);
    return Win;
}

/*******************************************************************************
 * NAME:
 *    W32_MoveWindow
 *
 * SYNOPSIS:
 *    void W32_MoveWindow(HWND Win,int x,int y,int Width,int Height);
 *
 * PARAMETERS:
 *    Win [I] -- The child window to move
 *    x [I] -- The new left edge
 *    y [I] -- The new top edge
 *    Width [I] -- The new width
 *    Height [I] -- The new height
 *
 * FUNCTION:
 *    Moves a child window and draws it again.  This does nothing if it's
 *    already there.
 *
 * RETURNS:
 *    NONE
 *
 * NOTES:
 *    MoveWindow() copies what was on the screen to the new place.  When a view
 *    is moving lots of windows around that can be part of a different window.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void W32_MoveWindow(HWND Win,int x,int y,int Width,int Height)
{
    RECT Rect;

    GetWindowRect(Win,&Rect);
    MapWindowPoints(NULL,GetParent(Win),(POINT *)&Rect,2);
    if(Rect.left==x && Rect.top==y && Rect.right-Rect.left==Width &&
            Rect.bottom-Rect.top==Height)
    {
        return;
    }
    SetWindowPos(Win,NULL,x,y,Width,Height,SWP_NOZORDER|SWP_NOACTIVATE|
            SWP_NOCOPYBITS);
}

/*******************************************************************************
 * NAME:
 *    W32_GetWindowObject
 *
 * SYNOPSIS:
 *    void *W32_GetWindowObject(HWND Win,UINT Msg,LPARAM lParam);
 *
 * PARAMETERS:
 *    Win [I] -- The window that got the message
 *    Msg [I] -- The message
 *    lParam [I] -- The message's lParam
 *
 * FUNCTION:
 *    Gets the object that goes with a window (the 'Param' that was given to
 *    W32_MakeWindow()).  This must be called for every message the window
 *    procedure gets as it remembers the object when the window is made.
 *
 * RETURNS:
 *    The object or NULL if it isn't known yet.
 *
 * SEE ALSO:
 *    W32_MakeWindow()
 ******************************************************************************/
void *W32_GetWindowObject(HWND Win,UINT Msg,LPARAM lParam)
{
    if(Msg==WM_NCCREATE)
    {
        SetWindowLongPtrW(Win,GWLP_USERDATA,
                (LONG_PTR)((CREATESTRUCTW *)lParam)->lpCreateParams);
    }
    return (void *)GetWindowLongPtrW(Win,GWLP_USERDATA);
}

/*******************************************************************************
 * NAME:
 *    W32_MakeToolTips
 *
 * SYNOPSIS:
 *    HWND W32_MakeToolTips(HWND Parent);
 *    void W32_SetToolTip(HWND ToolTips,HWND Ctrl,const std::wstring &Text);
 *
 * PARAMETERS:
 *    Parent [I] -- The window with the controls that will have tool tips
 *    ToolTips [I] -- What W32_MakeToolTips() returned
 *    Ctrl [I] -- The control to set the tool tip for
 *    Text [I] -- The tool tip (this can have more than one line)
 *
 * FUNCTION:
 *    W32_MakeToolTips() makes the window that shows the tool tips.
 *    W32_SetToolTip() sets / changes the tool tip for a control.
 *
 * RETURNS:
 *    The tool tip window (it's freed when the parent is).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
HWND W32_MakeToolTips(HWND Parent)
{
    HWND ToolTips;

    ToolTips=CreateWindowExW(WS_EX_TOPMOST,TOOLTIPS_CLASSW,NULL,
            WS_POPUP|TTS_NOPREFIX|TTS_ALWAYSTIP,0,0,0,0,Parent,NULL,
            W32_Instance(),NULL);
    /* Setting a width turns on support for more than one line */
    SendMessageW(ToolTips,TTM_SETMAXTIPWIDTH,0,W32_Scale(800));
    return ToolTips;
}

void W32_SetToolTip(HWND ToolTips,HWND Ctrl,const std::wstring &Text)
{
    TOOLINFOW Tool;

    memset(&Tool,0,sizeof(Tool));
    Tool.cbSize=TTTOOLINFOW_V1_SIZE;
    Tool.uFlags=TTF_IDISHWND|TTF_SUBCLASS;
    Tool.hwnd=GetParent(Ctrl);
    Tool.uId=(UINT_PTR)Ctrl;
    Tool.lpszText=(wchar_t *)Text.c_str();
    /* Take off the old one first, or there would be two */
    SendMessageW(ToolTips,TTM_DELTOOLW,0,(LPARAM)&Tool);
    SendMessageW(ToolTips,TTM_ADDTOOLW,0,(LPARAM)&Tool);
}

/*******************************************************************************
 * NAME:
 *    W32_GetText
 *
 * SYNOPSIS:
 *    std::string W32_GetText(HWND Win);
 *    void W32_SetText(HWND Win,const std::string &Text);
 *
 * PARAMETERS:
 *    Win [I] -- The window
 *    Text [I] -- The new text (UTF-8)
 *
 * FUNCTION:
 *    Gets / sets the text of a window.
 *
 * RETURNS:
 *    The text (UTF-8).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
std::string W32_GetText(HWND Win)
{
    std::wstring Text;
    int Len;

    Len=GetWindowTextLengthW(Win);
    if(Len<=0)
        return "";
    Text.resize(Len+1);
    Len=GetWindowTextW(Win,&Text[0],Len+1);
    Text.resize(Len);
    return Win_WideToUTF8(Text);
}

void W32_SetText(HWND Win,const std::string &Text)
{
    SetWindowTextW(Win,Win_UTF8ToWide(Text).c_str());
}

/*******************************************************************************
 * NAME:
 *    W32_AddCR
 *
 * SYNOPSIS:
 *    std::wstring W32_AddCR(const std::wstring &Text);
 *    std::wstring W32_RemoveCR(const std::wstring &Text);
 *
 * PARAMETERS:
 *    Text [I] -- The text to convert
 *
 * FUNCTION:
 *    Converts between the "\n" line endings the program uses and the "\r\n"
 *    line endings the edit controls and the clipboard use.
 *
 * RETURNS:
 *    The converted text.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
std::wstring W32_AddCR(const std::wstring &Text)
{
    std::wstring Ret;
    size_t r;

    Ret.reserve(Text.size()+Text.size()/16);
    for(r=0;r<Text.size();r++)
    {
        if(Text[r]==L'\n' && (r==0 || Text[r-1]!=L'\r'))
            Ret+=L'\r';
        Ret+=Text[r];
    }
    return Ret;
}

std::wstring W32_RemoveCR(const std::wstring &Text)
{
    std::wstring Ret;
    size_t r;

    Ret.reserve(Text.size());
    for(r=0;r<Text.size();r++)
    {
        if(Text[r]!=L'\r')
            Ret+=Text[r];
        else if(r+1>=Text.size() || Text[r+1]!=L'\n')
            Ret+=L'\n';
    }
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    W32_SetClipboardText
 *
 * SYNOPSIS:
 *    bool W32_SetClipboardText(HWND Win,const std::wstring &Text);
 *    bool W32_GetClipboardText(HWND Win,std::wstring &Text);
 *
 * PARAMETERS:
 *    Win [I] -- The window that is using the clipboard
 *    Text [I/O] -- The text ("\n" line endings)
 *
 * FUNCTION:
 *    Puts text on / gets text from the clipboard.
 *
 * RETURNS:
 *    true -- Things worked out
 *    false -- There was an error or there is no text on the clipboard
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool W32_SetClipboardText(HWND Win,const std::wstring &Text)
{
    std::wstring Native;
    HGLOBAL Mem;
    void *Dest;
    size_t Bytes;
    bool RetValue;

    Native=W32_AddCR(Text);
    Bytes=(Native.size()+1)*sizeof(wchar_t);
    Mem=GlobalAlloc(GMEM_MOVEABLE,Bytes);
    if(Mem==NULL)
        return false;
    Dest=GlobalLock(Mem);
    if(Dest==NULL)
    {
        GlobalFree(Mem);
        return false;
    }
    memcpy(Dest,Native.c_str(),Bytes);
    GlobalUnlock(Mem);

    RetValue=false;
    if(OpenClipboard(Win))
    {
        EmptyClipboard();
        RetValue=SetClipboardData(CF_UNICODETEXT,Mem)!=NULL;
        CloseClipboard();
    }
    /* Windows owns the memory if it worked */
    if(!RetValue)
        GlobalFree(Mem);
    return RetValue;
}

bool W32_GetClipboardText(HWND Win,std::wstring &Text)
{
    const wchar_t *Src;
    HANDLE Mem;
    bool RetValue;
    size_t Max;

    if(!IsClipboardFormatAvailable(CF_UNICODETEXT) || !OpenClipboard(Win))
        return false;
    RetValue=false;
    Mem=GetClipboardData(CF_UNICODETEXT);
    if(Mem!=NULL)
    {
        Src=(const wchar_t *)GlobalLock(Mem);
        if(Src!=NULL)
        {
            /* Don't trust the other program to have added the 0 */
            Max=GlobalSize(Mem)/sizeof(wchar_t);
            Text=W32_RemoveCR(std::wstring(Src,wcsnlen(Src,Max)));
            GlobalUnlock(Mem);
            RetValue=true;
        }
    }
    CloseClipboard();
    return RetValue;
}

/*******************************************************************************
 * NAME:
 *    W32_Blend
 *
 * SYNOPSIS:
 *    COLORREF W32_Blend(COLORREF Base,COLORREF Over,int Alpha);
 *    void W32_FillRect(HDC DC,int x1,int y1,int x2,int y2,COLORREF Color);
 *
 * PARAMETERS:
 *    Base [I] -- The colour underneath
 *    Over [I] -- The colour to put on top
 *    Alpha [I] -- How see through 'Over' is (0 = can't see it, 255 = solid)
 *    DC [I] -- Where to draw
 *    x1 [I] -- The left edge
 *    y1 [I] -- The top edge
 *    x2 [I] -- One past the right edge
 *    y2 [I] -- One past the bottom edge
 *    Color [I] -- The colour to fill with
 *
 * FUNCTION:
 *    Mixes two colours / fills in a rectangle.
 *
 * RETURNS:
 *    The mixed colour (W32_Blend()).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
COLORREF W32_Blend(COLORREF Base,COLORREF Over,int Alpha)
{
    int Red;
    int Green;
    int Blue;

    Red=(GetRValue(Base)*(255-Alpha)+GetRValue(Over)*Alpha)/255;
    Green=(GetGValue(Base)*(255-Alpha)+GetGValue(Over)*Alpha)/255;
    Blue=(GetBValue(Base)*(255-Alpha)+GetBValue(Over)*Alpha)/255;
    return RGB(Red,Green,Blue);
}

void W32_FillRect(HDC DC,int x1,int y1,int x2,int y2,COLORREF Color)
{
    RECT Rect;

    if(x2<=x1 || y2<=y1)
        return;
    SetRect(&Rect,x1,y1,x2,y2);
    SetDCBrushColor(DC,Color);
    FillRect(DC,&Rect,(HBRUSH)GetStockObject(DC_BRUSH));
}

/*******************************************************************************
 * NAME:
 *    W32_GetWheelLines
 *
 * SYNOPSIS:
 *    int W32_GetWheelLines(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets how many lines the user wants to scroll for each mouse wheel click.
 *
 * RETURNS:
 *    The number of lines or -1 for a page at a time.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
int W32_GetWheelLines(void)
{
    UINT Lines;

    Lines=3;
    SystemParametersInfoW(SPI_GETWHEELSCROLLLINES,0,&Lines,0);
    if(Lines==WHEEL_PAGESCROLL)
        return -1;
    return (int)Lines;
}
