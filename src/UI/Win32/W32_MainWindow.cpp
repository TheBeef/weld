/*******************************************************************************
 * FILENAME:
 *    W32_MainWindow.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Win32 version of the main window: the menus, tool bar,
 *    status bar, and the tabs that hold the comparisons.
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
#include "UI/Win32/W32_MainWindow.h"
#include "OS/OSFile.h"
#include "OS/Win/Win_Str.h"
#include "UI/Win32/W32_Icons.h"
#include "UI/Win32/W32_Resource.h"
#include <shellapi.h>
#include <string.h>

/*** DEFINES                  ***/
#define MAINWINDOW_CLASS        L"WeldMainWindow"

/* The size of the window if there isn't one in the settings */
#define DEFAULT_WIDTH           1100
#define DEFAULT_HEIGHT          750

#define PROGRESS_WIDTH          120
#define PROGRESS_SPEED          30      // In ms

/* Control ID's.  The commands are ID_CMD_FIRST + e_CmdType. */
#define ID_CMD_FIRST            0x1000
#define ID_DYN_FIRST            0x2000  // + e_DynMenuType*ID_DYN_STEP + Index
#define ID_DYN_STEP             0x0800
#define ID_DYN_LAST             (ID_DYN_FIRST+ID_DYN_STEP*e_DynMenuMAX-1)

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/
static int GetKeyMods(void);
static bool IsTextBoxKey(HWND Win,int Key,int Mods);
static void MoveFocus(HWND Content,HWND From,bool Backwards);

/*** VARIABLE DEFINITIONS     ***/
static struct UIMainWindow *m_MainWindow;
static bool m_AltUsed;      // Alt was used for a shortcut, so not for the menu

/*******************************************************************************
 * NAME:
 *    W32MW_GetWindow
 *
 * SYNOPSIS:
 *    HWND W32MW_GetWindow(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets the main window.
 *
 * RETURNS:
 *    The window or NULL if there isn't one.
 *
 * SEE ALSO:
 *    UIMW_AllocMainWindow()
 ******************************************************************************/
HWND W32MW_GetWindow(void)
{
    if(m_MainWindow==NULL)
        return NULL;
    return m_MainWindow->Win;
}

/*******************************************************************************
 * NAME:
 *    UIMainWindow::UIMainWindow
 *
 * SYNOPSIS:
 *    UIMainWindow::UIMainWindow(uintptr_t NewID);
 *    UIMainWindow::~UIMainWindow();
 *
 * PARAMETERS:
 *    NewID [I] -- The ID to send back with events
 *
 * FUNCTION:
 *    Sets up / frees the main window.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    UIMainWindow::Create()
 ******************************************************************************/
UIMainWindow::UIMainWindow(uintptr_t NewID)
{
    int r;

    ID=NewID;
    Win=NULL;
    Toolbar=NULL;
    StatusBar=NULL;
    Progress=NULL;
    MenuBar=NULL;
    LastFocus=NULL;
    ShowToolbar=true;
    ShowStatusBar=true;
    Maximized=false;
    Fullscreen=false;
    Busy=false;
    ToolbarUpdatePending=false;
    memset(&OldPlacement,0,sizeof(OldPlacement));
    OldPlacement.length=sizeof(OldPlacement);
    for(r=0;r<e_CmdMAX;r++)
    {
        Enabled[r]=true;
        Checked[r]=false;
        Shown[r]=true;
    }
    for(r=0;r<e_W32MenuMAX;r++)
        Menus[r]=NULL;
}

UIMainWindow::~UIMainWindow()
{
    HWND OldWin;

    /* Ignore any messages sent while the window is being freed */
    OldWin=Win;
    Win=NULL;
    if(m_MainWindow==this)
        m_MainWindow=NULL;
    if(OldWin!=NULL)
        DestroyWindow(OldWin);
}

/*******************************************************************************
 * NAME:
 *    UIMainWindow::Create
 *
 * SYNOPSIS:
 *    bool UIMainWindow::Create(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Makes the window and everything on it.
 *
 * RETURNS:
 *    true -- Things worked out
 *    false -- There was an error
 *
 * SEE ALSO:
 *    UIMainWindow::Show()
 ******************************************************************************/
bool UIMainWindow::Create(void)
{
    HWND NewWin;

    if(!W32_RegisterClass(MAINWINDOW_CLASS,WindowProc,0,IDC_ARROW,
            (HBRUSH)(COLOR_BTNFACE+1)))
    {
        return false;
    }
    MakeMenus();
    NewWin=CreateWindowExW(WS_EX_ACCEPTFILES,MAINWINDOW_CLASS,L"Weld",
            WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,CW_USEDEFAULT,CW_USEDEFAULT,
            W32_Scale(DEFAULT_WIDTH),W32_Scale(DEFAULT_HEIGHT),NULL,MenuBar,
            W32_Instance(),this);
    if(NewWin==NULL)
        return false;
    Win=NewWin;
    SendMessageW(Win,WM_SETICON,ICON_BIG,(LPARAM)LoadImageW(W32_Instance(),
            MAKEINTRESOURCEW(IDI_WELD),IMAGE_ICON,GetSystemMetrics(SM_CXICON),
            GetSystemMetrics(SM_CYICON),LR_SHARED));
    SendMessageW(Win,WM_SETICON,ICON_SMALL,(LPARAM)LoadImageW(W32_Instance(),
            MAKEINTRESOURCEW(IDI_WELD),IMAGE_ICON,
            GetSystemMetrics(SM_CXSMICON),GetSystemMetrics(SM_CYSMICON),
            LR_SHARED));

    StatusBar=W32_MakeWindow(Win,STATUSCLASSNAMEW,L"",WS_VISIBLE|
            SBARS_SIZEGRIP,0,0);
    if(StatusBar==NULL || !MakeToolbar() || !TabBar.Create(Win))
        return false;
    Progress=W32_MakeWindow(StatusBar,PROGRESS_CLASSW,L"",PBS_MARQUEE,0,0);
    SendMessageW(Progress,PBM_SETMARQUEE,TRUE,PROGRESS_SPEED);
    m_MainWindow=this;
    Layout();
    return true;
}

/*******************************************************************************
 * NAME:
 *    UIMainWindow::Show
 *
 * SYNOPSIS:
 *    void UIMainWindow::Show(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Shows the window (maximized if that is what the settings asked for).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    UIMW_SetGeometry()
 ******************************************************************************/
void UIMainWindow::Show(void)
{
    ShowWindow(Win,Maximized?SW_SHOWMAXIMIZED:SW_SHOWNORMAL);
    UpdateWindow(Win);
}

/*******************************************************************************
 * NAME:
 *    UIMainWindow::MakeMenus
 *
 * SYNOPSIS:
 *    void UIMainWindow::MakeMenus(void);
 *    void UIMainWindow::FillMenu(int Menu);
 *
 * PARAMETERS:
 *    Menu [I] -- The menu to fill in (e_W32MenuType)
 *
 * FUNCTION:
 *    MakeMenus() makes the menu bar.  FillMenu() fills in one of the menus,
 *    this is done every time the menu is opened so it always shows what can be
 *    done right now.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    W32_Commands.h/g_W32CmdMenus
 ******************************************************************************/
void UIMainWindow::MakeMenus(void)
{
    int r;

    MenuBar=CreateMenu();
    for(r=0;r<e_W32MenuMAX;r++)
        Menus[r]=CreatePopupMenu();
    for(r=0;r<W32CMD_MENU_BAR_COUNT;r++)
    {
        AppendMenuW(MenuBar,MF_POPUP|MF_STRING,(UINT_PTR)Menus[r],
                g_W32CmdMenus[r].Title);
    }
    for(r=0;r<e_W32MenuMAX;r++)
        FillMenu(r);
}

void UIMainWindow::FillMenu(int Menu)
{
    const struct W32MenuItem *Item;
    std::wstring Label;
    HMENU Handle;
    int DynMenu;
    bool NeedSep;
    size_t r;
    size_t c;

    /* This leaves any sub menus alone (DeleteMenu() would free them) */
    Handle=Menus[Menu];
    while(GetMenuItemCount(Handle)>0)
        RemoveMenu(Handle,0,MF_BYPOSITION);

    if(g_W32CmdMenus[Menu].Items==NULL)
    {
        DynMenu=(Menu==e_W32Menu_TextFilters)?e_DynMenu_TextFilters:
                e_DynMenu_FileFilters;
        for(r=0;r<DynItems[DynMenu].size() && r<ID_DYN_STEP;r++)
        {
            /* A & would underline the next letter */
            Label=Win_UTF8ToWide(DynItems[DynMenu][r].Label);
            for(c=0;c<Label.size();c++)
                if(Label[c]==L'&')
                    Label.insert(c++,1,L'&');
            AppendMenuW(Handle,MF_STRING|
                    (DynItems[DynMenu][r].Checked?MF_CHECKED:0)|
                    (DynItems[DynMenu][r].Enabled?0:MF_GRAYED),
                    ID_DYN_FIRST+DynMenu*ID_DYN_STEP+r,Label.c_str());
        }
        return;
    }

    /* Hidden commands can leave separators with nothing between them */
    NeedSep=false;
    for(Item=g_W32CmdMenus[Menu].Items;Item->Type!=e_W32MenuItem_End;Item++)
    {
        if(Item->Type==e_W32MenuItem_Separator)
        {
            NeedSep=GetMenuItemCount(Handle)>0;
            continue;
        }
        if(Item->Type==e_W32MenuItem_Cmd && !Shown[Item->Value])
            continue;
        if(NeedSep)
            AppendMenuW(Handle,MF_SEPARATOR,0,NULL);
        NeedSep=false;
        if(Item->Type==e_W32MenuItem_SubMenu)
        {
            AppendMenuW(Handle,MF_POPUP|MF_STRING,
                    (UINT_PTR)Menus[Item->Value],
                    g_W32CmdMenus[Item->Value].Title);
        }
        else
        {
            AppendCmd(Handle,(e_CmdType)Item->Value);
        }
    }
}

/*******************************************************************************
 * NAME:
 *    UIMainWindow::AppendCmd
 *
 * SYNOPSIS:
 *    void UIMainWindow::AppendCmd(HMENU Menu,e_CmdType Cmd);
 *
 * PARAMETERS:
 *    Menu [I] -- The menu to add to
 *    Cmd [I] -- The command to add
 *
 * FUNCTION:
 *    Adds a command to the end of a menu.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    UIMainWindow::RunContextMenu()
 ******************************************************************************/
void UIMainWindow::AppendCmd(HMENU Menu,e_CmdType Cmd)
{
    const struct W32CmdInfo &Info=W32Cmd_GetInfo(Cmd);
    MENUITEMINFOW Item;
    std::wstring Text;

    Text=Info.Text;
    if(Info.KeyName!=NULL)
    {
        Text+=L'\t';
        Text+=Info.KeyName;
    }
    memset(&Item,0,sizeof(Item));
    Item.cbSize=sizeof(Item);
    Item.fMask=MIIM_ID|MIIM_STRING|MIIM_STATE;
    Item.wID=ID_CMD_FIRST+Cmd;
    Item.dwTypeData=&Text[0];
    Item.fState=(Enabled[Cmd]?MFS_ENABLED:MFS_DISABLED)|
            (Checked[Cmd]?MFS_CHECKED:MFS_UNCHECKED);
    /* The check mark goes where the icon would be */
    if(Info.Icon!=W32CMD_NO_ICON && !Checked[Cmd])
    {
        Item.fMask|=MIIM_BITMAP;
        Item.hbmpItem=W32Icon_GetMenuBitmap((e_W32IconType)Info.Icon);
    }
    InsertMenuItemW(Menu,GetMenuItemCount(Menu),TRUE,&Item);
}

/*******************************************************************************
 * NAME:
 *    UIMainWindow::RunContextMenu
 *
 * SYNOPSIS:
 *    void UIMainWindow::RunContextMenu(HWND From,LPARAM Pos,HMENU Menu);
 *    void UIMainWindow::RunContextMenu(HWND From,LPARAM Pos,
 *          const e_CmdType *Cmds,int Count);
 *
 * PARAMETERS:
 *    From [I] -- The window that was clicked on
 *    Pos [I] -- The lParam from the WM_CONTEXTMENU message
 *    Menu [I] -- The menu to show.  This will be freed.
 *    Cmds [I] -- The commands to put in the menu.  Use e_CmdMAX for a
 *                separator.
 *    Count [I] -- The number of commands
 *
 * FUNCTION:
 *    Shows a right click menu and sends the command the user picks.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    UIMainWindow::AppendCmd()
 ******************************************************************************/
void UIMainWindow::RunContextMenu(HWND From,LPARAM Pos,HMENU Menu)
{
    RECT Rect;
    int Picked;
    int x;
    int y;

    x=GET_X_LPARAM(Pos);
    y=GET_Y_LPARAM(Pos);
    if(x==-1 && y==-1)
    {
        /* It was the menu key instead of the mouse */
        GetWindowRect(From,&Rect);
        x=Rect.left+W32_Scale(40);
        y=Rect.top+W32_Scale(40);
    }
    Picked=TrackPopupMenu(Menu,TPM_RETURNCMD|TPM_RIGHTBUTTON,x,y,0,Win,NULL);
    DestroyMenu(Menu);
    if(Picked!=0)
        OnCommand(Picked);
}

void UIMainWindow::RunContextMenu(HWND From,LPARAM Pos,const e_CmdType *Cmds,
        int Count)
{
    HMENU Menu;
    int r;

    Menu=CreatePopupMenu();
    for(r=0;r<Count;r++)
    {
        if(Cmds[r]==e_CmdMAX)
            AppendMenuW(Menu,MF_SEPARATOR,0,NULL);
        else if(Shown[Cmds[r]])
            AppendCmd(Menu,Cmds[r]);
    }
    RunContextMenu(From,Pos,Menu);
}

/*******************************************************************************
 * NAME:
 *    UIMainWindow::MakeToolbar
 *
 * SYNOPSIS:
 *    bool UIMainWindow::MakeToolbar(void);
 *    void UIMainWindow::UpdateToolbar(void);
 *    void UIMainWindow::CmdStatesChanged(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    MakeToolbar() makes the tool bar.  UpdateToolbar() enables / disables the
 *    buttons.  CmdStatesChanged() makes that happen soon.
 *
 * RETURNS:
 *    true -- Things worked out
 *    false -- There was an error
 *
 * NOTES:
 *    The program disables all the commands and then enables the ones it wants
 *    every time the cursor moves.  Waiting until it's done stops the tool bar
 *    from flickering.
 *
 * SEE ALSO:
 *    W32_Commands.h/g_W32CmdToolbar
 ******************************************************************************/
bool UIMainWindow::MakeToolbar(void)
{
    const struct W32MenuItem *Item;
    TBBUTTON Button;

    Toolbar=W32_MakeWindow(Win,TOOLBARCLASSNAMEW,L"",WS_VISIBLE|TBSTYLE_FLAT|
            TBSTYLE_TOOLTIPS|TBSTYLE_WRAPABLE|CCS_TOP|CCS_NODIVIDER,0,0);
    if(Toolbar==NULL)
        return false;
    SendMessageW(Toolbar,TB_BUTTONSTRUCTSIZE,sizeof(TBBUTTON),0);
    SendMessageW(Toolbar,TB_SETIMAGELIST,0,(LPARAM)W32Icon_GetImageList());

    for(Item=g_W32CmdToolbar;Item->Type!=e_W32MenuItem_End;Item++)
    {
        memset(&Button,0,sizeof(Button));
        if(Item->Type==e_W32MenuItem_Separator)
        {
            Button.fsStyle=BTNS_SEP;
        }
        else
        {
            Button.iBitmap=W32Cmd_GetInfo((e_CmdType)Item->Value).Icon;
            Button.idCommand=ID_CMD_FIRST+Item->Value;
            Button.fsState=TBSTATE_ENABLED;
            Button.fsStyle=BTNS_BUTTON;
        }
        SendMessageW(Toolbar,TB_ADDBUTTONSW,1,(LPARAM)&Button);
    }
    SendMessageW(Toolbar,TB_AUTOSIZE,0,0);
    return true;
}

void UIMainWindow::UpdateToolbar(void)
{
    const struct W32MenuItem *Item;
    int CtrlID;

    ToolbarUpdatePending=false;
    for(Item=g_W32CmdToolbar;Item->Type!=e_W32MenuItem_End;Item++)
    {
        if(Item->Type!=e_W32MenuItem_Cmd)
            continue;
        CtrlID=ID_CMD_FIRST+Item->Value;
        if((SendMessageW(Toolbar,TB_ISBUTTONENABLED,CtrlID,0)!=0)!=
                Enabled[Item->Value])
        {
            SendMessageW(Toolbar,TB_ENABLEBUTTON,CtrlID,
                    MAKELPARAM(Enabled[Item->Value],0));
        }
        if((SendMessageW(Toolbar,TB_ISBUTTONHIDDEN,CtrlID,0)!=0)==
                Shown[Item->Value])
        {
            SendMessageW(Toolbar,TB_HIDEBUTTON,CtrlID,
                    MAKELPARAM(!Shown[Item->Value],0));
        }
    }
}

void UIMainWindow::CmdStatesChanged(void)
{
    if(ToolbarUpdatePending)
        return;
    ToolbarUpdatePending=PostMessageW(Win,W32M_DEFERRED,0,0)!=FALSE;
}

/*******************************************************************************
 * NAME:
 *    UIMainWindow::SendCmd
 *
 * SYNOPSIS:
 *    void UIMainWindow::SendCmd(e_CmdType Cmd);
 *    bool UIMainWindow::IsUsable(e_CmdType Cmd);
 *    void UIMainWindow::OnCommand(int CtrlID);
 *
 * PARAMETERS:
 *    Cmd [I] -- The command
 *    CtrlID [I] -- The ID of the menu item / tool bar button that was picked
 *
 * FUNCTION:
 *    SendCmd() sends a command to the program.  IsUsable() checks if the user
 *    can use a command right now.  OnCommand() handles something being picked
 *    from the menus or tool bar.
 *
 * RETURNS:
 *    true -- The command can be used (IsUsable())
 *    false -- The command is disabled or hidden
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIMainWindow::SendCmd(e_CmdType Cmd)
{
    struct UIMWEvent Event;

    Event.EventType=e_UIMWEvent_Command;
    Event.ID=ID;
    Event.Win=this;
    Event.Info.Cmd.Cmd=Cmd;
    MW_Event(&Event);
}

bool UIMainWindow::IsUsable(e_CmdType Cmd)
{
    return Enabled[Cmd] && Shown[Cmd];
}

void UIMainWindow::OnCommand(int CtrlID)
{
    struct UIMWEvent Event;
    int Menu;
    int Index;

    if(CtrlID>=ID_CMD_FIRST && CtrlID<ID_CMD_FIRST+e_CmdMAX)
    {
        SendCmd((e_CmdType)(CtrlID-ID_CMD_FIRST));
    }
    else if(CtrlID>=ID_DYN_FIRST && CtrlID<=ID_DYN_LAST)
    {
        Menu=(CtrlID-ID_DYN_FIRST)/ID_DYN_STEP;
        Index=(CtrlID-ID_DYN_FIRST)%ID_DYN_STEP;
        if(Index>=(int)DynItems[Menu].size())
            return;
        DynItems[Menu][Index].Checked=!DynItems[Menu][Index].Checked;

        Event.EventType=e_UIMWEvent_DynMenuToggled;
        Event.ID=ID;
        Event.Win=this;
        Event.Info.DynMenu.Menu=(e_DynMenuType)Menu;
        Event.Info.DynMenu.Index=Index;
        Event.Info.DynMenu.Checked=DynItems[Menu][Index].Checked;
        MW_Event(&Event);
    }
}

/*******************************************************************************
 * NAME:
 *    UIMainWindow::OnNotify
 *
 * SYNOPSIS:
 *    LRESULT UIMainWindow::OnNotify(NMHDR *Info);
 *    void UIMainWindow::OnMenuSelect(int CtrlID,UINT Flags);
 *
 * PARAMETERS:
 *    Info [I/O] -- What happened
 *    CtrlID [I] -- The ID of the menu item the user is on
 *    Flags [I] -- The type of menu item (MF_xxx)
 *
 * FUNCTION:
 *    OnNotify() gives the tool bar its tool tips.  OnMenuSelect() shows help
 *    for the menu items on the status bar.
 *
 * RETURNS:
 *    What to send back to the control.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
LRESULT UIMainWindow::OnNotify(NMHDR *Info)
{
    NMTBGETINFOTIPW *Tip;
    std::wstring Text;
    size_t r;
    int Cmd;

    if(Info->hwndFrom!=Toolbar || Info->code!=TBN_GETINFOTIPW)
        return 0;

    Tip=(NMTBGETINFOTIPW *)Info;
    Cmd=Tip->iItem-ID_CMD_FIRST;
    if(Cmd<0 || Cmd>=e_CmdMAX)
        return 0;
    const struct W32CmdInfo &CmdInfo=W32Cmd_GetInfo((e_CmdType)Cmd);
    if(CmdInfo.Help!=NULL)
    {
        Text=CmdInfo.Help;
    }
    else
    {
        Text=CmdInfo.Text;
        for(r=Text.find(L'&');r!=std::wstring::npos;r=Text.find(L'&'))
            Text.erase(r,1);
    }
    if(CmdInfo.KeyName!=NULL)
        Text+=std::wstring(L" (")+CmdInfo.KeyName+L")";
    lstrcpynW(Tip->pszText,Text.c_str(),Tip->cchTextMax);
    return 0;
}

void UIMainWindow::OnMenuSelect(int CtrlID,UINT Flags)
{
    const wchar_t *Help;

    Help=NULL;
    if(!(Flags&(MF_POPUP|MF_SEPARATOR|MF_SYSMENU)) &&
            CtrlID>=ID_CMD_FIRST && CtrlID<ID_CMD_FIRST+e_CmdMAX)
    {
        Help=W32Cmd_GetInfo((e_CmdType)(CtrlID-ID_CMD_FIRST)).Help;
    }
    SendMessageW(StatusBar,SB_SETTEXTW,0,(LPARAM)(Help!=NULL?Help:
            StatusText.c_str()));
}

/*******************************************************************************
 * NAME:
 *    UIMainWindow::Layout
 *
 * SYNOPSIS:
 *    void UIMainWindow::Layout(void);
 *    HWND UIMainWindow::GetContent(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Layout() moves everything to where it goes and shows the current tab's
 *    window.  GetContent() gets that window.
 *
 * RETURNS:
 *    The window or NULL if there are no tabs (GetContent()).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIMainWindow::Layout(void)
{
    RECT Client;
    RECT Rect;
    HWND Content;
    size_t r;
    int Parts[2];
    int Top;
    int Bottom;
    int TabHeight;

    if(StatusBar==NULL || TabBar.Win==NULL || IsIconic(Win))
        return;
    GetClientRect(Win,&Client);

    Top=0;
    if(ShowToolbar)
    {
        SendMessageW(Toolbar,TB_AUTOSIZE,0,0);
        GetWindowRect(Toolbar,&Rect);
        Top=Rect.bottom-Rect.top;
    }

    Bottom=Client.bottom;
    if(ShowStatusBar)
    {
        SendMessageW(StatusBar,WM_SIZE,0,0);
        GetWindowRect(StatusBar,&Rect);
        Bottom-=Rect.bottom-Rect.top;
        Parts[0]=Client.right-W32_Scale(PROGRESS_WIDTH)-
                (Rect.bottom-Rect.top);
        if(Parts[0]<0)
            Parts[0]=0;
        Parts[1]=-1;
        SendMessageW(StatusBar,SB_SETPARTS,2,(LPARAM)Parts);
        SendMessageW(StatusBar,SB_GETRECT,1,(LPARAM)&Rect);
        InflateRect(&Rect,-W32_Scale(2),-W32_Scale(2));
        W32_MoveWindow(Progress,Rect.left,Rect.top,W32_Scale(PROGRESS_WIDTH),
                Rect.bottom-Rect.top);
    }

    TabHeight=TabBar.GetHeight();
    W32_MoveWindow(TabBar.Win,0,Top,Client.right,TabHeight);
    ShowWindow(TabBar.Win,TabHeight>0?SW_SHOWNA:SW_HIDE);
    Top+=TabHeight;
    if(Bottom<Top)
        Bottom=Top;

    /* Show the new one before hiding the old one so the focus isn't lost */
    Content=GetContent();
    if(Content!=NULL)
    {
        SetWindowPos(Content,HWND_TOP,0,Top,Client.right,Bottom-Top,
                SWP_SHOWWINDOW|SWP_NOACTIVATE);
    }
    for(r=0;r<TabBar.Tabs.size();r++)
        if(TabBar.Tabs[r].Content!=Content)
            ShowWindow(TabBar.Tabs[r].Content,SW_HIDE);
}

HWND UIMainWindow::GetContent(void)
{
    if(TabBar.Current<0)
        return NULL;
    return TabBar.Tabs[TabBar.Current].Content;
}

/*******************************************************************************
 * NAME:
 *    UIMainWindow::SendTabEvent
 *
 * SYNOPSIS:
 *    void UIMainWindow::SendTabEvent(e_UIMWEventType Type,HWND Content);
 *
 * PARAMETERS:
 *    Type [I] -- The event to send
 *    Content [I] -- The tab's window (NULL if there are no tabs)
 *
 * FUNCTION:
 *    Tells the program the tab changed / the user wants to close a tab.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIMainWindow::SendTabEvent(e_UIMWEventType Type,HWND Content)
{
    struct UIMWEvent Event;

    Event.EventType=Type;
    Event.ID=ID;
    Event.Win=this;
    Event.Info.Tab.Content=reinterpret_cast<t_UITabContent *>(Content);
    MW_Event(&Event);
}

/*******************************************************************************
 * NAME:
 *    UIMainWindow::RememberFocus
 *
 * SYNOPSIS:
 *    void UIMainWindow::RememberFocus(void);
 *    void UIMainWindow::RestoreFocus(void);
 *    void UIMainWindow::FocusContent(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Windows doesn't remember what had the keyboard focus when the user goes
 *    to another window and back, so RememberFocus() and RestoreFocus() do.
 *    FocusContent() moves the focus to the current tab (if it's not already in
 *    it).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIMainWindow::RememberFocus(void)
{
    HWND Focus;

    Focus=GetFocus();
    if(Focus!=NULL && IsChild(Win,Focus))
        LastFocus=Focus;
}

void UIMainWindow::RestoreFocus(void)
{
    if(LastFocus!=NULL && IsChild(Win,LastFocus) &&
            IsWindowVisible(LastFocus) && IsWindowEnabled(LastFocus))
    {
        SetFocus(LastFocus);
    }
    else if(GetContent()!=NULL)
    {
        SetFocus(GetContent());
    }
    LastFocus=NULL;
}

void UIMainWindow::FocusContent(void)
{
    HWND Content;
    HWND Focus;

    Content=GetContent();
    Focus=GetFocus();
    if(Content==NULL || (Focus!=NULL && IsChild(Content,Focus)))
        return;
    LastFocus=NULL;
    /* If the user is in another window then this happens when they come back */
    if(GetActiveWindow()==Win)
        SetFocus(Content);
}

/*******************************************************************************
 * NAME:
 *    UIMainWindow::SetFullscreen
 *
 * SYNOPSIS:
 *    void UIMainWindow::SetFullscreen(bool NewFullscreen);
 *    void UIMainWindow::SetBusy(bool NewBusy);
 *    void UIMainWindow::SetStatusText(const std::wstring &Text);
 *
 * PARAMETERS:
 *    NewFullscreen [I] -- Cover the whole screen
 *    NewBusy [I] -- Show the busy indicator
 *    Text [I] -- The text for the status bar
 *
 * FUNCTION:
 *    Changes how the window looks.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIMainWindow::SetFullscreen(bool NewFullscreen)
{
    MONITORINFO Monitor;
    LONG_PTR Style;

    if(NewFullscreen==Fullscreen)
        return;
    Fullscreen=NewFullscreen;
    Style=GetWindowLongPtrW(Win,GWL_STYLE);
    if(Fullscreen)
    {
        GetWindowPlacement(Win,&OldPlacement);
        Monitor.cbSize=sizeof(Monitor);
        GetMonitorInfoW(MonitorFromWindow(Win,MONITOR_DEFAULTTONEAREST),
                &Monitor);
        SetWindowLongPtrW(Win,GWL_STYLE,Style&~WS_OVERLAPPEDWINDOW);
        SetWindowPos(Win,HWND_TOP,Monitor.rcMonitor.left,
                Monitor.rcMonitor.top,
                Monitor.rcMonitor.right-Monitor.rcMonitor.left,
                Monitor.rcMonitor.bottom-Monitor.rcMonitor.top,
                SWP_NOOWNERZORDER|SWP_FRAMECHANGED);
    }
    else
    {
        SetWindowLongPtrW(Win,GWL_STYLE,Style|WS_OVERLAPPEDWINDOW);
        SetWindowPlacement(Win,&OldPlacement);
        SetWindowPos(Win,NULL,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|
                SWP_NOOWNERZORDER|SWP_FRAMECHANGED);
    }
}

void UIMainWindow::SetBusy(bool NewBusy)
{
    Busy=NewBusy;
    ShowWindow(Progress,Busy?SW_SHOWNA:SW_HIDE);
    SetCursor(LoadCursorW(NULL,Busy?IDC_WAIT:IDC_ARROW));
    /* The program may be about to do something that takes a while without
       coming back to the message loop */
    UpdateWindow(StatusBar);
    UpdateWindow(Progress);
}

void UIMainWindow::SetStatusText(const std::wstring &Text)
{
    StatusText=Text;
    SendMessageW(StatusBar,SB_SETTEXTW,0,(LPARAM)StatusText.c_str());
}

/*******************************************************************************
 * NAME:
 *    W32MW_GetDroppedFiles
 *
 * SYNOPSIS:
 *    std::vector<std::string> W32MW_GetDroppedFiles(HDROP Drop);
 *
 * PARAMETERS:
 *    Drop [I] -- The wParam from the WM_DROPFILES message.  This will be freed.
 *
 * FUNCTION:
 *    Gets the files that were dropped on a window.
 *
 * RETURNS:
 *    The paths of the files.
 *
 * SEE ALSO:
 *    UIMainWindow::OnDropFiles()
 ******************************************************************************/
std::vector<std::string> W32MW_GetDroppedFiles(HDROP Drop)
{
    std::vector<std::string> Paths;
    std::wstring Path;
    UINT Count;
    UINT Len;
    UINT r;

    Count=DragQueryFileW(Drop,0xFFFFFFFF,NULL,0);
    for(r=0;r<Count;r++)
    {
        Len=DragQueryFileW(Drop,r,NULL,0);
        Path.resize(Len+1);
        Len=DragQueryFileW(Drop,r,&Path[0],Len+1);
        Path.resize(Len);
        if(!Path.empty())
            Paths.push_back(OS_FromNativePath(Win_WideToUTF8(Path)));
    }
    DragFinish(Drop);
    return Paths;
}

/*******************************************************************************
 * NAME:
 *    UIMainWindow::OnDropFiles
 *
 * SYNOPSIS:
 *    void UIMainWindow::OnDropFiles(HDROP Drop);
 *    bool UIMainWindow::AskClose(void);
 *
 * PARAMETERS:
 *    Drop [I] -- The files that were dropped
 *
 * FUNCTION:
 *    OnDropFiles() opens a comparison of the files dropped on the window.
 *    AskClose() asks the program if the window can close.
 *
 * RETURNS:
 *    true -- It can close (AskClose())
 *    false -- Leave it open
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIMainWindow::OnDropFiles(HDROP Drop)
{
    std::vector<std::string> Paths;
    struct UIMWEvent Event;

    Paths=W32MW_GetDroppedFiles(Drop);
    if(Paths.empty())
        return;
    SetForegroundWindow(Win);
    Event.EventType=e_UIMWEvent_FilesDropped;
    Event.ID=ID;
    Event.Win=this;
    Event.Info.Files.Paths=&Paths;
    MW_Event(&Event);
}

bool UIMainWindow::AskClose(void)
{
    struct UIMWEvent Event;

    Event.EventType=e_UIMWEvent_CloseRequest;
    Event.ID=ID;
    Event.Win=this;
    return MW_Event(&Event);
}

/*******************************************************************************
 * NAME:
 *    UIMainWindow::WindowProc
 *
 * SYNOPSIS:
 *    static LRESULT CALLBACK UIMainWindow::WindowProc(HWND Win,UINT Msg,
 *          WPARAM wParam,LPARAM lParam);
 *    LRESULT UIMainWindow::HandleMessage(UINT Msg,WPARAM wParam,
 *          LPARAM lParam);
 *
 * PARAMETERS:
 *    Win [I] -- The window
 *    Msg [I] -- The message
 *    wParam [I] -- The first message argument
 *    lParam [I] -- The second message argument
 *
 * FUNCTION:
 *    Handles the messages for the main window.
 *
 * RETURNS:
 *    Depends on the message.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
LRESULT CALLBACK UIMainWindow::WindowProc(HWND Win,UINT Msg,WPARAM wParam,
        LPARAM lParam)
{
    struct UIMainWindow *This;

    This=(struct UIMainWindow *)W32_GetWindowObject(Win,Msg,lParam);
    if(This==NULL || This->Win==NULL)
        return DefWindowProcW(Win,Msg,wParam,lParam);
    return This->HandleMessage(Msg,wParam,lParam);
}

LRESULT UIMainWindow::HandleMessage(UINT Msg,WPARAM wParam,LPARAM lParam)
{
    int r;

    switch(Msg)
    {
        case WM_SIZE:
            if(wParam!=SIZE_MINIMIZED)
                Layout();
        return 0;
        case WM_COMMAND:
            OnCommand(LOWORD(wParam));
        return 0;
        case WM_NOTIFY:
        return OnNotify((NMHDR *)lParam);
        case WM_INITMENUPOPUP:
            for(r=0;r<e_W32MenuMAX;r++)
                if(Menus[r]==(HMENU)wParam)
                    FillMenu(r);
        return 0;
        case WM_MENUSELECT:
            OnMenuSelect(LOWORD(wParam),HIWORD(wParam));
        return 0;
        case WM_ACTIVATE:
            if(LOWORD(wParam)==WA_INACTIVE)
                RememberFocus();
            else if(HIWORD(wParam)==0)
                RestoreFocus();
        return 0;
        case WM_SETFOCUS:
            RestoreFocus();
        return 0;
        case WM_SETCURSOR:
            if(Busy)
            {
                SetCursor(LoadCursorW(NULL,IDC_WAIT));
                return TRUE;
            }
        break;
        case WM_DROPFILES:
            OnDropFiles((HDROP)wParam);
        return 0;
        case W32M_DEFERRED:
            UpdateToolbar();
        return 0;
        case W32M_TAB_CHANGED:
            Layout();
            FocusContent();
            SendTabEvent(e_UIMWEvent_TabChanged,GetContent());
        return 0;
        case W32M_TAB_CLOSE:
            SendTabEvent(e_UIMWEvent_TabCloseRequest,
                    TabBar.Tabs[wParam].Content);
        return 0;
        case WM_CLOSE:
            if(AskClose())
            {
                ShowWindow(Win,SW_HIDE);
                PostQuitMessage(0);
            }
        return 0;
        case WM_QUERYENDSESSION:
            /* Windows is shutting down */
        return AskClose();
        default:
        break;
    }
    return DefWindowProcW(Win,Msg,wParam,lParam);
}

/*******************************************************************************
 * NAME:
 *    GetKeyMods
 *
 * SYNOPSIS:
 *    static int GetKeyMods(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets which of shift, control, and alt are being held down.
 *
 * RETURNS:
 *    The MOD_xxx flags.
 *
 * SEE ALSO:
 *    W32MW_HandleKey()
 ******************************************************************************/
static int GetKeyMods(void)
{
    int Mods;

    Mods=0;
    if(GetKeyState(VK_SHIFT)<0)
        Mods|=MOD_SHIFT;
    if(GetKeyState(VK_CONTROL)<0)
        Mods|=MOD_CONTROL;
    if(GetKeyState(VK_MENU)<0)
        Mods|=MOD_ALT;
    return Mods;
}

/*******************************************************************************
 * NAME:
 *    IsTextBoxKey
 *
 * SYNOPSIS:
 *    static bool IsTextBoxKey(HWND Win,int Key,int Mods);
 *
 * PARAMETERS:
 *    Win [I] -- The window with the keyboard focus
 *    Key [I] -- The virtual key that was pressed
 *    Mods [I] -- The MOD_xxx flags for the keys that were held down
 *
 * FUNCTION:
 *    Checks if a key should go to a text box (like the find box) instead of
 *    being a shortcut.  So Ctrl+C copies from the text box you are in and not
 *    from the comparison.
 *
 * RETURNS:
 *    true -- Send it to the text box
 *    false -- It's not a text box, or it isn't one of the edit keys
 *
 * SEE ALSO:
 *    W32MW_HandleKey()
 ******************************************************************************/
static bool IsTextBoxKey(HWND Win,int Key,int Mods)
{
    wchar_t Class[32];

    if(Mods!=MOD_CONTROL)
        return false;
    if(Key!='A' && Key!='C' && Key!='V' && Key!='X' && Key!='Z')
        return false;
    Class[0]=0;
    GetClassNameW(Win,Class,sizeof(Class)/sizeof(Class[0]));
    return lstrcmpiW(Class,L"Edit")==0 || lstrcmpiW(Class,L"RICHEDIT50W")==0;
}

/*******************************************************************************
 * NAME:
 *    MoveFocus
 *
 * SYNOPSIS:
 *    static void MoveFocus(HWND Content,HWND From,bool Backwards);
 *
 * PARAMETERS:
 *    Content [I] -- The view in the current tab
 *    From [I] -- The window with the keyboard focus
 *    Backwards [I] -- Go to the previous one instead of the next one
 *
 * FUNCTION:
 *    Moves the keyboard focus to the next control (for the tab key).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    W32MW_HandleKey()
 ******************************************************************************/
static void MoveFocus(HWND Content,HWND From,bool Backwards)
{
    HWND Next;

    Next=GetNextDlgTabItem(Content,From,Backwards);
    if(Next==NULL || Next==From)
        return;
    SetFocus(Next);
    if(SendMessageW(Next,WM_GETDLGCODE,0,0)&DLGC_HASSETSEL)
        SendMessageW(Next,EM_SETSEL,0,-1);
}

/*******************************************************************************
 * NAME:
 *    W32MW_HandleKey
 *
 * SYNOPSIS:
 *    bool W32MW_HandleKey(const MSG *Msg);
 *
 * PARAMETERS:
 *    Msg [I] -- The message that is about to be handled
 *
 * FUNCTION:
 *    Handles the keyboard shortcuts and the tab key for the main window.  The
 *    message loop calls this with every message.
 *
 * RETURNS:
 *    true -- The message was handled
 *    false -- Send the message to the window it's for
 *
 * SEE ALSO:
 *    W32_Commands.h/W32Cmd_FindKey()
 ******************************************************************************/
bool W32MW_HandleKey(const MSG *Msg)
{
    HWND Content;
    e_CmdType Cmd;
    int Key;
    int Mods;

    /* Letting go of alt opens the menu, unless Windows saw another key being
       pressed with it.  It doesn't see the ones we handle here. */
    if((Msg->message==WM_KEYUP || Msg->message==WM_SYSKEYUP) &&
            Msg->wParam==VK_MENU && m_AltUsed)
    {
        m_AltUsed=false;
        return true;
    }
    if(Msg->message!=WM_KEYDOWN && Msg->message!=WM_SYSKEYDOWN)
        return false;
    if(m_MainWindow==NULL || (Msg->hwnd!=m_MainWindow->Win &&
            !IsChild(m_MainWindow->Win,Msg->hwnd)))
    {
        return false;
    }
    Key=(int)Msg->wParam;
    Mods=GetKeyMods();
    if(Key==VK_MENU)
        m_AltUsed=false;
    Content=m_MainWindow->GetContent();

    /* The view gets the first look (for the find bar and path boxes) */
    if(Content!=NULL && Mods==0 && (Key==VK_ESCAPE || Key==VK_RETURN) &&
            SendMessageW(Content,W32M_KEY,Key,0))
    {
        return true;
    }

    if(IsTextBoxKey(Msg->hwnd,Key,Mods))
    {
        if(Key!='A')
            return false;
        SendMessageW(Msg->hwnd,EM_SETSEL,0,-1);
        return true;
    }

    if(W32Cmd_FindKey(Key,Mods,Cmd))
    {
        m_AltUsed=(Mods&MOD_ALT)!=0;
        if(m_MainWindow->IsUsable(Cmd))
        {
            m_MainWindow->SendCmd(Cmd);
            return true;
        }
        /* Windows beeps if we let it see alt keys that aren't for a menu */
        if(Mods&MOD_ALT)
            return true;
    }

    if(Key==VK_TAB && !(Mods&(MOD_CONTROL|MOD_ALT)) && Content!=NULL &&
            !(SendMessageW(Msg->hwnd,WM_GETDLGCODE,0,0)&DLGC_WANTTAB))
    {
        MoveFocus(Content,Msg->hwnd,(Mods&MOD_SHIFT)!=0);
        return true;
    }
    return false;
}

/*******************************************************************************
 * NAME:
 *    UIMW_AllocMainWindow
 *
 * SYNOPSIS:
 *    t_UIMainWindow *UIMW_AllocMainWindow(uintptr_t ID);
 *    void UIMW_FreeMainWindow(t_UIMainWindow *Win);
 *
 * PARAMETERS:
 *    ID [I] -- The ID to send back with events
 *    Win [I] -- The window to free
 *
 * FUNCTION:
 *    Makes / frees the main window.
 *
 * RETURNS:
 *    The new window or NULL on error.
 *
 * SEE ALSO:
 *    UIMW_Show()
 ******************************************************************************/
t_UIMainWindow *UIMW_AllocMainWindow(uintptr_t ID)
{
    struct UIMainWindow *Win;

    Win=new struct UIMainWindow(ID);
    if(!Win->Create())
    {
        delete Win;
        return NULL;
    }
    return Win;
}

void UIMW_FreeMainWindow(t_UIMainWindow *Win)
{
    delete Win;
}

/*******************************************************************************
 * NAME:
 *    UIMW_Show
 *
 * SYNOPSIS:
 *    void UIMW_Show(t_UIMainWindow *Win);
 *    void UIMW_SetTitle(t_UIMainWindow *Win,const char *Title);
 *    void UIMW_SetFullscreen(t_UIMainWindow *Win,bool Fullscreen);
 *    void UIMW_ShowToolbar(t_UIMainWindow *Win,bool Show);
 *    void UIMW_ShowStatusbar(t_UIMainWindow *Win,bool Show);
 *    void UIMW_SetStatusText(t_UIMainWindow *Win,const char *Text);
 *    void UIMW_SetBusy(t_UIMainWindow *Win,bool Busy);
 *
 * PARAMETERS:
 *    Win [I] -- The window
 *    Title [I] -- The window title
 *    Fullscreen [I] -- Go full screen
 *    Show [I] -- Show the bar
 *    Text [I] -- The status text
 *    Busy [I] -- Show the busy indicator
 *
 * FUNCTION:
 *    Simple window functions.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIMW_Show(t_UIMainWindow *Win)
{
    Win->Show();
}

void UIMW_SetTitle(t_UIMainWindow *Win,const char *Title)
{
    W32_SetText(Win->Win,Title);
}

void UIMW_SetFullscreen(t_UIMainWindow *Win,bool Fullscreen)
{
    Win->SetFullscreen(Fullscreen);
}

void UIMW_ShowToolbar(t_UIMainWindow *Win,bool Show)
{
    Win->ShowToolbar=Show;
    ShowWindow(Win->Toolbar,Show?SW_SHOWNA:SW_HIDE);
    Win->Layout();
}

void UIMW_ShowStatusbar(t_UIMainWindow *Win,bool Show)
{
    Win->ShowStatusBar=Show;
    ShowWindow(Win->StatusBar,Show?SW_SHOWNA:SW_HIDE);
    Win->Layout();
}

void UIMW_SetStatusText(t_UIMainWindow *Win,const char *Text)
{
    Win->SetStatusText(Win_UTF8ToWide(Text));
}

void UIMW_SetBusy(t_UIMainWindow *Win,bool Busy)
{
    Win->SetBusy(Busy);
}

/*******************************************************************************
 * NAME:
 *    UIMW_SetGeometry
 *
 * SYNOPSIS:
 *    void UIMW_SetGeometry(t_UIMainWindow *Win,int Width,int Height,
 *          bool Maximized);
 *    void UIMW_GetGeometry(t_UIMainWindow *Win,int &Width,int &Height,
 *          bool &Maximized);
 *
 * PARAMETERS:
 *    Win [I] -- The window
 *    Width [I/O] -- The width (-1 for the default)
 *    Height [I/O] -- The height (-1 for the default)
 *    Maximized [I/O] -- Is the window maximized
 *
 * FUNCTION:
 *    Sets / gets the window size.
 *
 * RETURNS:
 *    NONE
 *
 * NOTES:
 *    The size is what is inside the window's frame, before scaling (the same
 *    as the Qt version, so they can share a settings file).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIMW_SetGeometry(t_UIMainWindow *Win,int Width,int Height,
        bool Maximized)
{
    MONITORINFO Monitor;
    RECT Rect;
    RECT Old;
    int x;
    int y;

    Win->Maximized=Maximized;
    if(Width<=0 || Height<=0)
        return;

    SetRect(&Rect,0,0,W32_Scale(Width),W32_Scale(Height));
    AdjustWindowRectEx(&Rect,WS_OVERLAPPEDWINDOW,FALSE,WS_EX_ACCEPTFILES);
    Width=Rect.right-Rect.left;
    Height=Rect.bottom-Rect.top;

    /* Keep it on the screen (it may have been saved on a bigger one) */
    Monitor.cbSize=sizeof(Monitor);
    GetMonitorInfoW(MonitorFromWindow(Win->Win,MONITOR_DEFAULTTONEAREST),
            &Monitor);
    if(Width>Monitor.rcWork.right-Monitor.rcWork.left)
        Width=Monitor.rcWork.right-Monitor.rcWork.left;
    if(Height>Monitor.rcWork.bottom-Monitor.rcWork.top)
        Height=Monitor.rcWork.bottom-Monitor.rcWork.top;
    GetWindowRect(Win->Win,&Old);
    x=Old.left;
    y=Old.top;
    if(x+Width>Monitor.rcWork.right)
        x=Monitor.rcWork.right-Width;
    if(y+Height>Monitor.rcWork.bottom)
        y=Monitor.rcWork.bottom-Height;
    SetWindowPos(Win->Win,NULL,x,y,Width,Height,SWP_NOZORDER|SWP_NOACTIVATE);
}

void UIMW_GetGeometry(t_UIMainWindow *Win,int &Width,int &Height,
        bool &Maximized)
{
    WINDOWPLACEMENT Place;
    RECT Frame;

    Place.length=sizeof(Place);
    GetWindowPlacement(Win->Win,&Place);
    Maximized=IsZoomed(Win->Win) || (IsIconic(Win->Win) &&
            (Place.flags&WPF_RESTORETOMAXIMIZED));
    if(Maximized || Win->Fullscreen)
        return;

    SetRectEmpty(&Frame);
    AdjustWindowRectEx(&Frame,WS_OVERLAPPEDWINDOW,FALSE,WS_EX_ACCEPTFILES);
    Width=W32_Unscale(Place.rcNormalPosition.right-
            Place.rcNormalPosition.left-(Frame.right-Frame.left));
    Height=W32_Unscale(Place.rcNormalPosition.bottom-
            Place.rcNormalPosition.top-(Frame.bottom-Frame.top));
}

/*******************************************************************************
 * NAME:
 *    UIMW_EnableCmd
 *
 * SYNOPSIS:
 *    void UIMW_EnableCmd(t_UIMainWindow *Win,e_CmdType Cmd,bool Enable);
 *    void UIMW_CheckCmd(t_UIMainWindow *Win,e_CmdType Cmd,bool Checked);
 *    void UIMW_ShowCmd(t_UIMainWindow *Win,e_CmdType Cmd,bool Show);
 *
 * PARAMETERS:
 *    Win [I] -- The window
 *    Cmd [I] -- The command
 *    Enable [I] -- Enable the command
 *    Checked [I] -- Check the command
 *    Show [I] -- Show the command
 *
 * FUNCTION:
 *    Changes the state of a command's menu item / tool bar button.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIMW_EnableCmd(t_UIMainWindow *Win,e_CmdType Cmd,bool Enable)
{
    if(Cmd<0 || Cmd>=e_CmdMAX || Win->Enabled[Cmd]==Enable)
        return;
    Win->Enabled[Cmd]=Enable;
    Win->CmdStatesChanged();
}

void UIMW_CheckCmd(t_UIMainWindow *Win,e_CmdType Cmd,bool Checked)
{
    if(Cmd>=0 && Cmd<e_CmdMAX)
        Win->Checked[Cmd]=Checked;
}

void UIMW_ShowCmd(t_UIMainWindow *Win,e_CmdType Cmd,bool Show)
{
    if(Cmd<0 || Cmd>=e_CmdMAX || Win->Shown[Cmd]==Show)
        return;
    Win->Shown[Cmd]=Show;
    Win->CmdStatesChanged();
}

/*******************************************************************************
 * NAME:
 *    UIMW_SetDynMenu
 *
 * SYNOPSIS:
 *    void UIMW_SetDynMenu(t_UIMainWindow *Win,e_DynMenuType Menu,
 *          const std::vector<struct UIDynMenuItem> &Items);
 *
 * PARAMETERS:
 *    Win [I] -- The window
 *    Menu [I] -- The menu
 *    Items [I] -- The items to put in the menu
 *
 * FUNCTION:
 *    Fills in a menu that is built at run time.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIMW_SetDynMenu(t_UIMainWindow *Win,e_DynMenuType Menu,
        const std::vector<struct UIDynMenuItem> &Items)
{
    Win->DynItems[Menu]=Items;
}

/*******************************************************************************
 * NAME:
 *    UIMW_AddTab
 *
 * SYNOPSIS:
 *    void UIMW_AddTab(t_UIMainWindow *Win,t_UITabContent *Content,
 *          const char *Label);
 *    void UIMW_RemoveTab(t_UIMainWindow *Win,t_UITabContent *Content);
 *    void UIMW_SetTabLabel(t_UIMainWindow *Win,t_UITabContent *Content,
 *          const char *Label,const char *ToolTip);
 *    void UIMW_SetCurrentTab(t_UIMainWindow *Win,t_UITabContent *Content);
 *    t_UITabContent *UIMW_GetCurrentTab(t_UIMainWindow *Win);
 *    void UIMW_SwitchTab(t_UIMainWindow *Win,int Delta);
 *
 * PARAMETERS:
 *    Win [I] -- The window
 *    Content [I] -- The tab content (a view's window)
 *    Label [I] -- The tab label
 *    ToolTip [I] -- The tab tool tip
 *    Delta [I] -- How many tabs to move (-1 = previous, 1 = next)
 *
 * FUNCTION:
 *    Tab functions.
 *
 * RETURNS:
 *    UIMW_GetCurrentTab() returns the current tab content or NULL.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIMW_AddTab(t_UIMainWindow *Win,t_UITabContent *Content,
        const char *Label)
{
    Win->TabBar.Add(reinterpret_cast<HWND>(Content),Win_UTF8ToWide(Label));
    Win->Layout();
}

void UIMW_RemoveTab(t_UIMainWindow *Win,t_UITabContent *Content)
{
    int Index;
    bool WasCurrent;

    Index=Win->TabBar.Find(reinterpret_cast<HWND>(Content));
    if(Index<0)
        return;
    WasCurrent=(Index==Win->TabBar.Current);
    Win->TabBar.Remove(Index);
    Win->Layout();
    ShowWindow(reinterpret_cast<HWND>(Content),SW_HIDE);
    if(!WasCurrent)
        return;
    Win->FocusContent();
    Win->SendTabEvent(e_UIMWEvent_TabChanged,Win->GetContent());
}

void UIMW_SetTabLabel(t_UIMainWindow *Win,t_UITabContent *Content,
        const char *Label,const char *ToolTip)
{
    Win->TabBar.SetLabel(Win->TabBar.Find(reinterpret_cast<HWND>(Content)),
            Win_UTF8ToWide(Label),Win_UTF8ToWide(ToolTip));
}

void UIMW_SetCurrentTab(t_UIMainWindow *Win,t_UITabContent *Content)
{
    Win->TabBar.SetCurrent(Win->TabBar.Find(reinterpret_cast<HWND>(
            Content)));
    Win->Layout();
    Win->FocusContent();
}

t_UITabContent *UIMW_GetCurrentTab(t_UIMainWindow *Win)
{
    return reinterpret_cast<t_UITabContent *>(Win->GetContent());
}

void UIMW_SwitchTab(t_UIMainWindow *Win,int Delta)
{
    int Count;

    Count=(int)Win->TabBar.Tabs.size();
    if(Count<2)
        return;
    Win->TabBar.SetCurrent(((Win->TabBar.Current+Delta)%Count+Count)%Count);
    Win->Layout();
    Win->FocusContent();
    Win->SendTabEvent(e_UIMWEvent_TabChanged,Win->GetContent());
}
