/*******************************************************************************
 * FILENAME:
 *    W32_Dialog.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the class that all the dialogs are built on.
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
#include "UI/Win32/W32_Dialog.h"
#include "UI/Win32/W32_Icons.h"
#include "UI/Win32/W32_Main.h"
#include "UI/Win32/W32_MainWindow.h"
#include "UI/Win32/W32_Resource.h"
#include <uxtheme.h>

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/

/*** VARIABLE DEFINITIONS     ***/
static std::vector<HWND> m_OpenDialogs;     // The last one is on top

/*******************************************************************************
 * NAME:
 *    W32Dialog::W32Dialog
 *
 * SYNOPSIS:
 *    W32Dialog::W32Dialog();
 *    W32Dialog::~W32Dialog();
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Sets up / frees the dialog.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    W32Dialog::Create()
 ******************************************************************************/
W32Dialog::W32Dialog()
{
    Dlg=NULL;
    FirstFocus=NULL;
    TabCtrl=NULL;
    Done=false;
    Accepted=false;
    StartClient.cx=0;
    StartClient.cy=0;
    MinSize.cx=0;
    MinSize.cy=0;
}

W32Dialog::~W32Dialog()
{
    if(Dlg!=NULL)
        DestroyWindow(Dlg);
}

/*******************************************************************************
 * NAME:
 *    W32Dialog::GetTopDialog
 *
 * SYNOPSIS:
 *    static HWND W32Dialog::GetTopDialog(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets the dialog that is open (the last one opened if there is more than
 *    one).
 *
 * RETURNS:
 *    The dialog or NULL if there are none open.
 *
 * SEE ALSO:
 *    W32Dialog::Run()
 ******************************************************************************/
HWND W32Dialog::GetTopDialog(void)
{
    if(m_OpenDialogs.empty())
        return NULL;
    return m_OpenDialogs.back();
}

/*******************************************************************************
 * NAME:
 *    W32Dialog::Create
 *
 * SYNOPSIS:
 *    bool W32Dialog::Create(int TemplateID);
 *
 * PARAMETERS:
 *    TemplateID [I] -- The dialog template to use (IDD_xxx)
 *
 * FUNCTION:
 *    Makes the dialog.  It isn't shown until Run() is called.
 *
 * RETURNS:
 *    true -- The dialog was made
 *    false -- There was an error
 *
 * SEE ALSO:
 *    W32Dialog::Run()
 ******************************************************************************/
bool W32Dialog::Create(int TemplateID)
{
    HWND Owner;
    RECT Rect;

    Owner=GetTopDialog();
    if(Owner==NULL)
        Owner=W32MW_GetWindow();
    Dlg=CreateDialogParamW(W32_Instance(),MAKEINTRESOURCEW(TemplateID),Owner,
            DialogProc,(LPARAM)this);
    if(Dlg==NULL)
        return false;
    /* Only the dialogs that can be resized show this */
    SendMessageW(Dlg,WM_SETICON,ICON_SMALL,(LPARAM)LoadImageW(W32_Instance(),
            MAKEINTRESOURCEW(IDI_WELD),IMAGE_ICON,
            GetSystemMetrics(SM_CXSMICON),GetSystemMetrics(SM_CYSMICON),
            LR_SHARED));

    GetClientRect(Dlg,&Rect);
    StartClient.cx=Rect.right;
    StartClient.cy=Rect.bottom;
    GetWindowRect(Dlg,&Rect);
    MinSize.cx=Rect.right-Rect.left;
    MinSize.cy=Rect.bottom-Rect.top;
    return true;
}

/*******************************************************************************
 * NAME:
 *    W32Dialog::Center
 *
 * SYNOPSIS:
 *    void W32Dialog::Center(HWND Owner);
 *
 * PARAMETERS:
 *    Owner [I] -- The window to put the dialog in the middle of
 *
 * FUNCTION:
 *    Moves the dialog to the middle of a window, but keeps it on the screen.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void W32Dialog::Center(HWND Owner)
{
    MONITORINFO Monitor;
    RECT Over;
    RECT Rect;
    int Width;
    int Height;
    int x;
    int y;

    Monitor.cbSize=sizeof(Monitor);
    GetMonitorInfoW(MonitorFromWindow(Owner!=NULL?Owner:Dlg,
            MONITOR_DEFAULTTONEAREST),&Monitor);
    Over=Monitor.rcWork;
    if(Owner!=NULL && IsWindowVisible(Owner) && !IsIconic(Owner))
        GetWindowRect(Owner,&Over);

    GetWindowRect(Dlg,&Rect);
    Width=Rect.right-Rect.left;
    Height=Rect.bottom-Rect.top;
    x=(Over.left+Over.right-Width)/2;
    y=(Over.top+Over.bottom-Height)/2;
    if(x+Width>Monitor.rcWork.right)
        x=Monitor.rcWork.right-Width;
    if(y+Height>Monitor.rcWork.bottom)
        y=Monitor.rcWork.bottom-Height;
    if(x<Monitor.rcWork.left)
        x=Monitor.rcWork.left;
    if(y<Monitor.rcWork.top)
        y=Monitor.rcWork.top;
    SetWindowPos(Dlg,NULL,x,y,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);
}

/*******************************************************************************
 * NAME:
 *    W32Dialog::Run
 *
 * SYNOPSIS:
 *    bool W32Dialog::Run(void);
 *    void W32Dialog::End(bool Accept);
 *
 * PARAMETERS:
 *    Accept [I] -- The user pressed OK
 *
 * FUNCTION:
 *    Run() shows the dialog and waits for the user to finish with it.  End()
 *    finishes it.
 *
 * RETURNS:
 *    true -- The user pressed OK
 *    false -- The user cancelled
 *
 * NOTES:
 *    The dialog is only hidden when it's finished so the controls can still be
 *    read.  It's freed when this object is.
 *
 * SEE ALSO:
 *    W32Dialog::Create()
 ******************************************************************************/
bool W32Dialog::Run(void)
{
    HWND Owner;
    bool WasEnabled;

    Owner=GetWindow(Dlg,GW_OWNER);
    Center(Owner);
    Done=false;
    Accepted=false;

    WasEnabled=Owner!=NULL && IsWindowEnabled(Owner);
    if(WasEnabled)
        EnableWindow(Owner,FALSE);
    m_OpenDialogs.push_back(Dlg);
    ShowWindow(Dlg,SW_SHOW);
    if(FirstFocus!=NULL)
        SetFocus(FirstFocus);

    W32Main_RunModal(Dlg,&Done);

    m_OpenDialogs.pop_back();
    /* The owner must be enabled before the dialog goes away or Windows will
       pick another program's window to activate */
    if(WasEnabled)
        EnableWindow(Owner,TRUE);
    if(Owner!=NULL && GetActiveWindow()==Dlg)
        SetActiveWindow(Owner);
    ShowWindow(Dlg,SW_HIDE);
    return Accepted;
}

void W32Dialog::End(bool Accept)
{
    Accepted=Accept;
    Done=true;
    /* Make sure the message loop wakes up to see this */
    PostMessageW(Dlg,WM_NULL,0,0);
}

/*******************************************************************************
 * NAME:
 *    W32Dialog::GetCtrl
 *
 * SYNOPSIS:
 *    HWND W32Dialog::GetCtrl(int ID);
 *
 * PARAMETERS:
 *    ID [I] -- The control ID
 *
 * FUNCTION:
 *    Finds a control on the dialog or on one of its tabs.
 *
 * RETURNS:
 *    The control or NULL if there isn't one with this ID.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
HWND W32Dialog::GetCtrl(int ID)
{
    HWND Ctrl;
    size_t r;

    Ctrl=GetDlgItem(Dlg,ID);
    for(r=0;r<Pages.size() && Ctrl==NULL;r++)
        Ctrl=GetDlgItem(Pages[r],ID);
    return Ctrl;
}

/*******************************************************************************
 * NAME:
 *    W32Dialog::DialogProc
 *
 * SYNOPSIS:
 *    static INT_PTR CALLBACK W32Dialog::DialogProc(HWND Win,UINT Msg,
 *          WPARAM wParam,LPARAM lParam);
 *    INT_PTR W32Dialog::HandleMessage(HWND Win,UINT Msg,WPARAM wParam,
 *          LPARAM lParam);
 *
 * PARAMETERS:
 *    Win [I] -- The dialog (or one of its pages)
 *    Msg [I] -- The message
 *    wParam [I] -- The first message argument
 *    lParam [I] -- The second message argument
 *
 * FUNCTION:
 *    Handles the messages for the dialog and all its pages.
 *
 * RETURNS:
 *    TRUE -- The message was handled
 *    FALSE -- Let Windows handle the message
 *
 * SEE ALSO:
 *
 ******************************************************************************/
INT_PTR CALLBACK W32Dialog::DialogProc(HWND Win,UINT Msg,WPARAM wParam,
        LPARAM lParam)
{
    W32Dialog *This;

    if(Msg==WM_INITDIALOG)
    {
        SetWindowLongPtrW(Win,DWLP_USER,lParam);
        return TRUE;
    }
    This=(W32Dialog *)GetWindowLongPtrW(Win,DWLP_USER);
    if(This==NULL)
        return FALSE;
    return This->HandleMessage(Win,Msg,wParam,lParam);
}

INT_PTR W32Dialog::HandleMessage(HWND Win,UINT Msg,WPARAM wParam,
        LPARAM lParam)
{
    MINMAXINFO *MinMax;

    switch(Msg)
    {
        case WM_COMMAND:
            if(Win==Dlg && LOWORD(wParam)==IDOK)
            {
                if(OnOK())
                    End(true);
            }
            else if(Win==Dlg && LOWORD(wParam)==IDCANCEL)
            {
                End(false);
            }
            else
            {
                OnCommand(LOWORD(wParam),HIWORD(wParam),(HWND)lParam);
            }
        return TRUE;
        case WM_NOTIFY:
            OnNotify((NMHDR *)lParam);
        return TRUE;
        case WM_SIZE:
            if(Win==Dlg && wParam!=SIZE_MINIMIZED)
            {
                MoveAnchors();
                OnResized();
            }
        return TRUE;
        case WM_GETMINMAXINFO:
            if(Win==Dlg && MinSize.cx>0)
            {
                MinMax=(MINMAXINFO *)lParam;
                MinMax->ptMinTrackSize.x=MinSize.cx;
                MinMax->ptMinTrackSize.y=MinSize.cy;
            }
        return TRUE;
        default:
        break;
    }
    return FALSE;
}

/*******************************************************************************
 * NAME:
 *    W32Dialog::OnCommand
 *
 * SYNOPSIS:
 *    virtual void W32Dialog::OnCommand(int ID,int Code,HWND Ctrl);
 *    virtual void W32Dialog::OnNotify(NMHDR *Info);
 *    virtual void W32Dialog::OnResized(void);
 *    virtual bool W32Dialog::OnOK(void);
 *
 * PARAMETERS:
 *    ID [I] -- The control ID
 *    Code [I] -- What happened (BN_xxx, EN_xxx, etc)
 *    Ctrl [I] -- The control
 *    Info [I] -- What happened
 *
 * FUNCTION:
 *    The dialogs replace these to handle what the user does.
 *
 * RETURNS:
 *    true -- Close the dialog (OnOK())
 *    false -- Leave the dialog open
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void W32Dialog::OnCommand(int ID,int Code,HWND Ctrl)
{
    (void)ID;
    (void)Code;
    (void)Ctrl;
}

void W32Dialog::OnNotify(NMHDR *Info)
{
    (void)Info;
}

void W32Dialog::OnResized(void)
{
}

bool W32Dialog::OnOK(void)
{
    return true;
}

/*******************************************************************************
 * NAME:
 *    W32Dialog::AddPage
 *
 * SYNOPSIS:
 *    bool W32Dialog::AddPage(int TabCtrlID,int TemplateID,
 *          const wchar_t *Title);
 *    void W32Dialog::ShowPage(int TabCtrlID,int Page);
 *
 * PARAMETERS:
 *    TabCtrlID [I] -- The tab control's ID
 *    TemplateID [I] -- The template with the page's controls (IDD_xxx)
 *    Title [I] -- The text for the tab
 *    Page [I] -- The index of the page
 *
 * FUNCTION:
 *    Adds a page to a tab control / shows a page.
 *
 * RETURNS:
 *    true -- The page was added
 *    false -- There was an error
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool W32Dialog::AddPage(int TabCtrlID,int TemplateID,const wchar_t *Title)
{
    TCITEMW Item;
    HWND Tabs;
    HWND Page;
    RECT Rect;

    Tabs=GetDlgItem(Dlg,TabCtrlID);
    TabCtrl=Tabs;
    Item.mask=TCIF_TEXT;
    Item.pszText=(wchar_t *)Title;
    SendMessageW(Tabs,TCM_INSERTITEMW,Pages.size(),(LPARAM)&Item);

    Page=CreateDialogParamW(W32_Instance(),MAKEINTRESOURCEW(TemplateID),Dlg,
            DialogProc,(LPARAM)this);
    if(Page==NULL)
        return false;
    EnableThemeDialogTexture(Page,ETDT_ENABLETAB);

    /* Put it inside the tab control, and in front of it */
    GetClientRect(Tabs,&Rect);
    SendMessageW(Tabs,TCM_ADJUSTRECT,FALSE,(LPARAM)&Rect);
    MapWindowPoints(Tabs,Dlg,(POINT *)&Rect,2);
    SetWindowPos(Page,HWND_TOP,Rect.left,Rect.top,
            Rect.right-Rect.left,Rect.bottom-Rect.top,SWP_NOACTIVATE|
            (Pages.empty()?SWP_SHOWWINDOW:0));
    /* The tab key goes page, OK, cancel, tabs (the same as other programs) */
    SetWindowPos(Tabs,HWND_BOTTOM,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|
            SWP_NOACTIVATE);
    Pages.push_back(Page);
    return true;
}

void W32Dialog::ShowPage(int TabCtrlID,int Page)
{
    int r;

    SendMessageW(GetDlgItem(Dlg,TabCtrlID),TCM_SETCURSEL,Page,0);
    for(r=0;r<(int)Pages.size();r++)
        ShowWindow(Pages[r],r==Page?SW_SHOW:SW_HIDE);
}

/*******************************************************************************
 * NAME:
 *    W32Dialog::HandleKey
 *
 * SYNOPSIS:
 *    static bool W32Dialog::HandleKey(const MSG *Msg);
 *    void W32Dialog::NextPage(int Step);
 *
 * PARAMETERS:
 *    Msg [I] -- The message
 *    Step [I] -- 1 for the next page, -1 for the previous one
 *
 * FUNCTION:
 *    HandleKey() makes Ctrl+Tab, Ctrl+Shift+Tab, Ctrl+Page Up and
 *    Ctrl+Page Down change the page of the open dialog (if it has pages).
 *    NextPage() changes the page.
 *
 * RETURNS:
 *    true -- The message was used
 *    false -- Handle the message normally
 *
 * SEE ALSO:
 *    W32Dialog::AddPage()
 ******************************************************************************/
bool W32Dialog::HandleKey(const MSG *Msg)
{
    W32Dialog *This;
    int Step;

    if(Msg->message!=WM_KEYDOWN || GetKeyState(VK_CONTROL)>=0 ||
            GetTopDialog()==NULL)
    {
        return false;
    }
    if(Msg->wParam==VK_TAB)
        Step=GetKeyState(VK_SHIFT)<0?-1:1;
    else if(Msg->wParam==VK_NEXT)
        Step=1;
    else if(Msg->wParam==VK_PRIOR)
        Step=-1;
    else
        return false;

    This=(W32Dialog *)GetWindowLongPtrW(GetTopDialog(),DWLP_USER);
    if(This==NULL || This->TabCtrl==NULL)
        return false;
    This->NextPage(Step);
    return true;
}

void W32Dialog::NextPage(int Step)
{
    int Count;
    int Page;

    Count=(int)Pages.size();
    Page=(int)SendMessageW(TabCtrl,TCM_GETCURSEL,0,0);
    /* The page with the focus is about to be hidden */
    SetFocus(TabCtrl);
    /* This sends TCN_SELCHANGE (TCM_SETCURSEL doesn't) */
    SendMessageW(TabCtrl,TCM_SETCURFOCUS,(Page+Step+Count)%Count,0);
}

/*******************************************************************************
 * NAME:
 *    W32Dialog::AddAnchor
 *
 * SYNOPSIS:
 *    void W32Dialog::AddAnchor(int ID,unsigned int Flags);
 *    void W32Dialog::MoveAnchors(void);
 *    void W32Dialog::MoveCtrlY(int ID,int Amount);
 *
 * PARAMETERS:
 *    ID [I] -- The control ID
 *    Flags [I] -- What to do when the dialog is resized.  A mix of:
 *                     W32DLG_MOVE_X -- Stay with the right edge
 *                     W32DLG_MOVE_Y -- Stay with the bottom edge
 *                     W32DLG_GROW_X -- Get wider
 *                     W32DLG_GROW_Y -- Get taller
 *    Amount [I] -- How far down to move the control
 *
 * FUNCTION:
 *    AddAnchor() sets what a control does when the dialog is resized.
 *    MoveAnchors() moves all the controls after the dialog was resized.
 *    MoveCtrlY() moves the top of a control down (or up), if it grows with
 *    the dialog then the bottom stays where it is.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void W32Dialog::AddAnchor(int ID,unsigned int Flags)
{
    struct W32DialogAnchor Anchor;

    Anchor.Ctrl=GetDlgItem(Dlg,ID);
    Anchor.Flags=Flags;
    GetWindowRect(Anchor.Ctrl,&Anchor.Start);
    MapWindowPoints(NULL,Dlg,(POINT *)&Anchor.Start,2);
    Anchors.push_back(Anchor);
}

void W32Dialog::MoveAnchors(void)
{
    RECT Client;
    RECT Rect;
    HDWP Moves;
    size_t r;
    int dx;
    int dy;

    if(Anchors.empty())
        return;
    GetClientRect(Dlg,&Client);
    dx=Client.right-StartClient.cx;
    dy=Client.bottom-StartClient.cy;
    Moves=BeginDeferWindowPos((int)Anchors.size());
    for(r=0;r<Anchors.size();r++)
    {
        Rect=Anchors[r].Start;
        if(Anchors[r].Flags&W32DLG_MOVE_X)
            Rect.left+=dx;
        if(Anchors[r].Flags&W32DLG_MOVE_Y)
            Rect.top+=dy;
        if(Anchors[r].Flags&(W32DLG_MOVE_X|W32DLG_GROW_X))
            Rect.right+=dx;
        if(Anchors[r].Flags&(W32DLG_MOVE_Y|W32DLG_GROW_Y))
            Rect.bottom+=dy;
        Moves=DeferWindowPos(Moves,Anchors[r].Ctrl,NULL,Rect.left,Rect.top,
                Rect.right-Rect.left,Rect.bottom-Rect.top,
                SWP_NOZORDER|SWP_NOACTIVATE);
    }
    EndDeferWindowPos(Moves);
}

void W32Dialog::MoveCtrlY(int ID,int Amount)
{
    HWND Ctrl;
    size_t r;

    Ctrl=GetDlgItem(Dlg,ID);
    for(r=0;r<Anchors.size();r++)
    {
        if(Anchors[r].Ctrl!=Ctrl)
            continue;
        Anchors[r].Start.top+=Amount;
        if(!(Anchors[r].Flags&W32DLG_GROW_Y))
            Anchors[r].Start.bottom+=Amount;
    }
    MoveAnchors();
}

/*******************************************************************************
 * NAME:
 *    W32Dialog::SetCtrlIcon
 *
 * SYNOPSIS:
 *    void W32Dialog::SetCtrlIcon(int ID,int Icon);
 *
 * PARAMETERS:
 *    ID [I] -- The button's control ID
 *    Icon [I] -- The icon to use (e_W32IconType)
 *
 * FUNCTION:
 *    Sets the icon on a button (the button needs the BS_ICON style).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    W32_Icons.h
 ******************************************************************************/
void W32Dialog::SetCtrlIcon(int ID,int Icon)
{
    SendMessageW(GetCtrl(ID),BM_SETIMAGE,IMAGE_ICON,
            (LPARAM)W32Icon_Get((e_W32IconType)Icon));
}
