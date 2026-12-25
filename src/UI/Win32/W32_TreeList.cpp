/*******************************************************************************
 * FILENAME:
 *    W32_TreeList.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has a tree with columns, used by the folder and version
 *    control views.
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
#include "UI/Win32/W32_TreeList.h"
#include "UI/Win32/W32_Icons.h"
#include <algorithm>
#include <string.h>
#include <uxtheme.h>
#include <vsstyle.h>

/*** DEFINES                  ***/
/* Rows can be added thousands at a time, so the lists are only updated this
   often (in ms) */
#define UPDATE_TIMER            1000    // The timer ID
#define UPDATE_TIMER_MS         30

#define GLYPH_SIZE              9       // Without a theme, before scaling
#define MIN_STRETCH_WIDTH       100

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    W32TreeList::W32TreeList
 *
 * SYNOPSIS:
 *    W32TreeList::W32TreeList();
 *    W32TreeList::~W32TreeList();
 *    bool W32TreeList::Create(HWND Parent,int Count,
 *          W32TreeListOwner *NewOwner);
 *
 * PARAMETERS:
 *    Parent [I] -- The window to put the lists in.  This must pass its
 *                  WM_NOTIFY messages to OnNotify().
 *    Count [I] -- The number of lists to make
 *    NewOwner [I] -- What to tell about the user using the lists
 *
 * FUNCTION:
 *    Sets up / frees / makes the lists.
 *
 * RETURNS:
 *    true -- The lists were made
 *    false -- There was an error
 *
 * SEE ALSO:
 *
 ******************************************************************************/
W32TreeList::W32TreeList()
{
    int r;

    for(r=0;r<W32TREE_MAX_LISTS;r++)
        Lists[r]=NULL;
    for(r=0;r<W32TREE_MAX_COLUMNS;r++)
        ShownColumns[r]=0;
    Owner=NULL;
    ListCount=0;
    ColumnCount=0;
    Current=NULL;
    RowsChanged=false;
    UpdatePending=false;
    SelectionFrom=-1;
    SelectionEvent=false;
    Syncing=false;
}

W32TreeList::~W32TreeList()
{
    size_t r;

    /* The lists were freed when their parent was */
    for(r=0;r<TopRows.size();r++)
        FreeRow(TopRows[r]);
}

bool W32TreeList::Create(HWND Parent,int Count,W32TreeListOwner *NewOwner)
{
    int r;

    Owner=NewOwner;
    ListCount=Count;
    for(r=0;r<ListCount;r++)
    {
        Lists[r]=W32_MakeWindow(Parent,WC_LISTVIEWW,L"",WS_VISIBLE|WS_TABSTOP|
                WS_BORDER|LVS_REPORT|LVS_OWNERDATA|LVS_SHOWSELALWAYS|
                LVS_SHAREIMAGELISTS|LVS_NOSORTHEADER,0,0);
        if(Lists[r]==NULL)
            return false;
        SendMessageW(Lists[r],LVM_SETEXTENDEDLISTVIEWSTYLE,0,
                LVS_EX_FULLROWSELECT|LVS_EX_DOUBLEBUFFER|LVS_EX_LABELTIP);
        SendMessageW(Lists[r],LVM_SETIMAGELIST,LVSIL_SMALL,
                (LPARAM)W32Icon_GetImageList());
        /* The Explorer theme doesn't change the colour of selected text */
        SetWindowTheme(Lists[r],L"Explorer",NULL);
        SetWindowSubclass(Lists[r],ListProc,r,(DWORD_PTR)this);
    }
    return true;
}

/*******************************************************************************
 * NAME:
 *    W32TreeList::SetColumns
 *
 * SYNOPSIS:
 *    void W32TreeList::SetColumns(const struct W32TreeColumn *NewColumns,
 *          int Count);
 *    void W32TreeList::StretchColumns(int List);
 *
 * PARAMETERS:
 *    NewColumns [I] -- The columns
 *    Count [I] -- The number of columns
 *    List [I] -- The list to change
 *
 * FUNCTION:
 *    SetColumns() sets the columns for all the lists.  StretchColumns() makes
 *    the stretchy column fill the space that is left.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void W32TreeList::SetColumns(const struct W32TreeColumn *NewColumns,
        int Count)
{
    LVCOLUMNW Column;
    int Shown;
    int l;
    int c;

    ColumnCount=Count;
    for(c=0;c<Count;c++)
        Columns[c]=NewColumns[c];

    for(l=0;l<ListCount;l++)
    {
        SendMessageW(Lists[l],WM_SETREDRAW,FALSE,0);
        while(SendMessageW(Lists[l],LVM_DELETECOLUMN,0,0))
        {
        }
        Shown=0;
        for(c=0;c<ColumnCount;c++)
        {
            if(!Columns[c].Shown)
                continue;
            memset(&Column,0,sizeof(Column));
            Column.mask=LVCF_TEXT|LVCF_WIDTH|LVCF_FMT|LVCF_SUBITEM;
            Column.fmt=Columns[c].AlignRight?LVCFMT_RIGHT:LVCFMT_LEFT;
            Column.cx=W32_Scale(Columns[c].Width);
            Column.pszText=(wchar_t *)Columns[c].Title;
            Column.iSubItem=Shown;
            SendMessageW(Lists[l],LVM_INSERTCOLUMNW,Shown,(LPARAM)&Column);
            ShownColumns[Shown++]=c;
        }
        SendMessageW(Lists[l],WM_SETREDRAW,TRUE,0);
        InvalidateRect(Lists[l],NULL,TRUE);
        StretchColumns(l);
    }
}

void W32TreeList::StretchColumns(int List)
{
    RECT Client;
    int Stretch;
    int Shown;
    int Used;
    int c;

    Stretch=-1;
    Shown=0;
    Used=0;
    for(c=0;c<ColumnCount;c++)
    {
        if(!Columns[c].Shown)
            continue;
        if(Columns[c].Stretch)
            Stretch=Shown;
        else
            Used+=(int)SendMessageW(Lists[List],LVM_GETCOLUMNWIDTH,Shown,0);
        Shown++;
    }
    if(Stretch<0)
        return;
    GetClientRect(Lists[List],&Client);
    SendMessageW(Lists[List],LVM_SETCOLUMNWIDTH,Stretch,
            std::max(W32_Scale(MIN_STRETCH_WIDTH),(int)Client.right-Used));
}

/*******************************************************************************
 * NAME:
 *    W32TreeList::AddRow
 *
 * SYNOPSIS:
 *    struct W32TreeRow *W32TreeList::AddRow(struct W32TreeRow *Parent,
 *          int Index,uintptr_t ID);
 *    void W32TreeList::RemoveRow(struct W32TreeRow *Row);
 *    void W32TreeList::ClearRows(void);
 *    void W32TreeList::FreeRow(struct W32TreeRow *Row);
 *
 * PARAMETERS:
 *    Parent [I] -- The row to add this one under (NULL for the top)
 *    Index [I] -- Where to put it in the parent's children (it goes on the end
 *                 if this is too big)
 *    ID [I] -- The ID for the new row
 *    Row [I] -- The row to remove / free (and everything under it)
 *
 * FUNCTION:
 *    Adds / removes rows.  FreeRow() only frees the memory.
 *
 * RETURNS:
 *    The new row (AddRow()).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
struct W32TreeRow *W32TreeList::AddRow(struct W32TreeRow *Parent,int Index,
        uintptr_t ID)
{
    std::vector<struct W32TreeRow *> *Rows;
    struct W32TreeRow *Row;
    int l;

    Row=new struct W32TreeRow;
    Row->ID=ID;
    Row->Parent=Parent;
    Row->Level=(Parent==NULL)?0:Parent->Level+1;
    Row->Index=-1;
    Row->Expanded=false;
    for(l=0;l<W32TREE_MAX_LISTS;l++)
    {
        Row->Cells[l].Icon=W32TREE_NO_ICON;
        Row->Cells[l].Color=CLR_DEFAULT;
        Row->Cells[l].Font=W32_GetUIFont();
    }
    Rows=(Parent==NULL)?&TopRows:&Parent->Children;
    Rows->insert(Rows->begin()+std::max(0,std::min(Index,
            (int)Rows->size())),Row);
    RowsChanged=true;
    NeedUpdate();
    return Row;
}

void W32TreeList::RemoveRow(struct W32TreeRow *Row)
{
    std::vector<struct W32TreeRow *> *Rows;
    std::vector<struct W32TreeRow *>::iterator Found;
    struct W32TreeRow *NewCurrent;

    ReadSelection();
    Rows=(Row->Parent==NULL)?&TopRows:&Row->Parent->Children;
    Found=std::find(Rows->begin(),Rows->end(),Row);
    if(Found!=Rows->end())
        Found=Rows->erase(Found);

    /* If the current row goes away then use the one that takes its place */
    NewCurrent=Row->Parent;
    if(Found!=Rows->end())
        NewCurrent=*Found;
    else if(!Rows->empty())
        NewCurrent=Rows->back();
    FreeRow(Row);
    if(Current==NULL)
        Current=NewCurrent;

    RowsChanged=true;
    NeedUpdate();
}

void W32TreeList::ClearRows(void)
{
    size_t r;
    int l;

    for(r=0;r<TopRows.size();r++)
        FreeRow(TopRows[r]);
    TopRows.clear();
    Visible.clear();
    Selected.clear();
    Current=NULL;
    SelectionFrom=-1;
    RowsChanged=true;

    Syncing=true;
    for(l=0;l<ListCount;l++)
        SendMessageW(Lists[l],LVM_SETITEMCOUNT,0,0);
    Syncing=false;
}

void W32TreeList::FreeRow(struct W32TreeRow *Row)
{
    std::vector<struct W32TreeRow *>::iterator Found;
    size_t r;

    for(r=0;r<Row->Children.size();r++)
        FreeRow(Row->Children[r]);

    /* The list may ask about it before we have updated the rows */
    if(Row->Index>=0 && Row->Index<(int)Visible.size() &&
            Visible[Row->Index]==Row)
    {
        Visible[Row->Index]=NULL;
    }
    Found=std::find(Selected.begin(),Selected.end(),Row);
    if(Found!=Selected.end())
        Selected.erase(Found);
    if(Current==Row)
        Current=NULL;
    delete Row;
}

/*******************************************************************************
 * NAME:
 *    W32TreeList::RowChanged
 *
 * SYNOPSIS:
 *    void W32TreeList::RowChanged(struct W32TreeRow *Row);
 *    void W32TreeList::NeedUpdate(void);
 *    void W32TreeList::UpdateRows(void);
 *    void W32TreeList::AddVisible(
 *          const std::vector<struct W32TreeRow *> &Rows);
 *
 * PARAMETERS:
 *    Row [I] -- The row that changed
 *    Rows [I] -- The rows to add
 *
 * FUNCTION:
 *    RowChanged() must be called after changing a row's cells.  NeedUpdate()
 *    makes UpdateRows() be called soon.  UpdateRows() makes the lists match the
 *    rows.  AddVisible() is used by UpdateRows() to find the rows that can be
 *    seen.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void W32TreeList::RowChanged(struct W32TreeRow *Row)
{
    if(Row->Index>=0 || RowsChanged)
        NeedUpdate();
}

void W32TreeList::NeedUpdate(void)
{
    if(!UpdatePending)
        SetTimer(Lists[0],UPDATE_TIMER,UPDATE_TIMER_MS,NULL);
    UpdatePending=true;
}

void W32TreeList::UpdateRows(void)
{
    size_t r;
    int l;

    if(UpdatePending)
        KillTimer(Lists[0],UPDATE_TIMER);
    UpdatePending=false;

    if(RowsChanged)
    {
        ReadSelection();
        RowsChanged=false;
        for(r=0;r<Visible.size();r++)
            if(Visible[r]!=NULL)
                Visible[r]->Index=-1;
        Visible.clear();
        AddVisible(TopRows);
        FixSelection();

        Syncing=true;
        for(l=0;l<ListCount;l++)
        {
            SendMessageW(Lists[l],LVM_SETITEMCOUNT,Visible.size(),
                    LVSICF_NOSCROLL|LVSICF_NOINVALIDATEALL);
        }
        Syncing=false;
        ShowSelection(-1);
        SyncScroll(0);
    }
    for(l=0;l<ListCount;l++)
        InvalidateRect(Lists[l],NULL,FALSE);
}

void W32TreeList::AddVisible(const std::vector<struct W32TreeRow *> &Rows)
{
    size_t r;

    for(r=0;r<Rows.size();r++)
    {
        Rows[r]->Index=(int)Visible.size();
        Visible.push_back(Rows[r]);
        if(Rows[r]->Expanded)
            AddVisible(Rows[r]->Children);
    }
}

/*******************************************************************************
 * NAME:
 *    W32TreeList::ExpandRow
 *
 * SYNOPSIS:
 *    void W32TreeList::ExpandRow(struct W32TreeRow *Row,bool Expand);
 *    void W32TreeList::ExpandAll(bool Expand);
 *    void W32TreeList::SetExpanded(
 *          const std::vector<struct W32TreeRow *> &Rows,bool Expand);
 *    void W32TreeList::ToggleRow(struct W32TreeRow *Row);
 *
 * PARAMETERS:
 *    Row [I] -- The row to change
 *    Expand [I] -- Show the rows under it
 *    Rows [I] -- The rows to change
 *
 * FUNCTION:
 *    Expands / collapses rows.  SetExpanded() does everything under the rows as
 *    well.  ToggleRow() is for when the user clicks on a row.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void W32TreeList::ExpandRow(struct W32TreeRow *Row,bool Expand)
{
    if(Row->Expanded==Expand)
        return;
    Row->Expanded=Expand;
    RowsChanged=true;
    NeedUpdate();
}

void W32TreeList::ExpandAll(bool Expand)
{
    SetExpanded(TopRows,Expand);
    RowsChanged=true;
    UpdateRows();
}

void W32TreeList::SetExpanded(const std::vector<struct W32TreeRow *> &Rows,
        bool Expand)
{
    size_t r;

    for(r=0;r<Rows.size();r++)
    {
        if(!Rows[r]->Children.empty())
            Rows[r]->Expanded=Expand;
        SetExpanded(Rows[r]->Children,Expand);
    }
}

void W32TreeList::ToggleRow(struct W32TreeRow *Row)
{
    if(Row->Children.empty())
        return;
    ExpandRow(Row,!Row->Expanded);
    UpdateRows();
}

/*******************************************************************************
 * NAME:
 *    W32TreeList::GoToRow
 *
 * SYNOPSIS:
 *    void W32TreeList::GoToRow(struct W32TreeRow *Row);
 *    struct W32TreeRow *W32TreeList::GetCurrentRow(void);
 *    std::vector<struct W32TreeRow *> W32TreeList::GetSelectedRows(void);
 *
 * PARAMETERS:
 *    Row [I] -- The row to go to
 *
 * FUNCTION:
 *    GoToRow() selects a row and scrolls to it.  The others get the row that
 *    has the focus and all the rows that are selected.
 *
 * RETURNS:
 *    The row (NULL if there isn't one) / rows.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void W32TreeList::GoToRow(struct W32TreeRow *Row)
{
    struct W32TreeRow *Up;
    int l;

    ReadSelection();
    for(Up=Row->Parent;Up!=NULL;Up=Up->Parent)
        ExpandRow(Up,true);
    Current=Row;
    Selected.assign(1,Row);
    if(RowsChanged)
        UpdateRows();
    else
        ShowSelection(-1);

    Syncing=true;
    for(l=0;l<ListCount;l++)
        SendMessageW(Lists[l],LVM_ENSUREVISIBLE,Row->Index,FALSE);
    Syncing=false;
    SyncScroll(0);
    SendSelectionLater(-1);
}

struct W32TreeRow *W32TreeList::GetCurrentRow(void)
{
    ReadSelection();
    return Current;
}

std::vector<struct W32TreeRow *> W32TreeList::GetSelectedRows(void)
{
    ReadSelection();
    return Selected;
}

/*******************************************************************************
 * NAME:
 *    W32TreeList::FixSelection
 *
 * SYNOPSIS:
 *    void W32TreeList::FixSelection(void);
 *    void W32TreeList::ShowSelection(int SkipList);
 *    void W32TreeList::ReadSelection(void);
 *    void W32TreeList::SendSelectionLater(int List);
 *
 * PARAMETERS:
 *    SkipList [I] -- Don't change this list (-1 to change them all)
 *    List [I] -- The list the user changed (-1 if it was the program)
 *
 * FUNCTION:
 *    FixSelection() moves the selection off rows that can't be seen any more.
 *    ShowSelection() makes the lists show what is selected.  ReadSelection()
 *    finds out what the user has selected (if they have changed it) and
 *    changes the other lists to match.  SendSelectionLater() makes the owner
 *    be told about it soon (Windows sends a lot of messages for one click).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void W32TreeList::FixSelection(void)
{
    std::vector<struct W32TreeRow *> StillThere;
    size_t r;

    for(r=0;r<Selected.size();r++)
        if(Selected[r]->Index>=0)
            StillThere.push_back(Selected[r]);

    /* If the parent was collapsed then go to the parent */
    while(Current!=NULL && Current->Index<0)
        Current=Current->Parent;
    if(StillThere.empty() && Current!=NULL && !Selected.empty())
        StillThere.push_back(Current);
    if(StillThere!=Selected)
        SendSelectionLater(-1);
    Selected=StillThere;
}

void W32TreeList::ShowSelection(int SkipList)
{
    LVITEMW Item;
    size_t r;
    int l;

    Syncing=true;
    memset(&Item,0,sizeof(Item));
    for(l=0;l<ListCount;l++)
    {
        if(l==SkipList)
            continue;
        Item.stateMask=LVIS_SELECTED|LVIS_FOCUSED;
        Item.state=0;
        SendMessageW(Lists[l],LVM_SETITEMSTATE,(WPARAM)-1,(LPARAM)&Item);
        Item.stateMask=LVIS_SELECTED;
        Item.state=LVIS_SELECTED;
        for(r=0;r<Selected.size();r++)
        {
            SendMessageW(Lists[l],LVM_SETITEMSTATE,Selected[r]->Index,
                    (LPARAM)&Item);
        }
        if(Current!=NULL && Current->Index>=0)
        {
            Item.stateMask=LVIS_FOCUSED;
            Item.state=LVIS_FOCUSED;
            SendMessageW(Lists[l],LVM_SETITEMSTATE,Current->Index,
                    (LPARAM)&Item);
        }
    }
    Syncing=false;
}

void W32TreeList::ReadSelection(void)
{
    HWND List;
    int From;
    int Index;

    if(SelectionFrom<0)
        return;
    From=SelectionFrom;
    SelectionFrom=-1;
    List=Lists[From];

    Selected.clear();
    Index=(int)SendMessageW(List,LVM_GETNEXTITEM,(WPARAM)-1,LVNI_SELECTED);
    while(Index>=0)
    {
        if(Index<(int)Visible.size() && Visible[Index]!=NULL)
            Selected.push_back(Visible[Index]);
        Index=(int)SendMessageW(List,LVM_GETNEXTITEM,Index,LVNI_SELECTED);
    }
    Index=(int)SendMessageW(List,LVM_GETNEXTITEM,(WPARAM)-1,LVNI_FOCUSED);
    if(Index>=0 && Index<(int)Visible.size() && Visible[Index]!=NULL)
        Current=Visible[Index];
    ShowSelection(From);
}

void W32TreeList::SendSelectionLater(int List)
{
    if(List>=0)
        SelectionFrom=List;
    if(!SelectionEvent)
        SelectionEvent=PostMessageW(Lists[0],W32M_DEFERRED,0,0)!=FALSE;
}

/*******************************************************************************
 * NAME:
 *    W32TreeList::SyncScroll
 *
 * SYNOPSIS:
 *    void W32TreeList::SyncScroll(int From);
 *
 * PARAMETERS:
 *    From [I] -- The list that was scrolled
 *
 * FUNCTION:
 *    Scrolls the other lists to match this one.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void W32TreeList::SyncScroll(int From)
{
    RECT Rect;
    int Top;
    int Move;
    int l;

    if(Syncing || ListCount<2 || Visible.empty())
        return;
    Syncing=true;
    Top=(int)SendMessageW(Lists[From],LVM_GETTOPINDEX,0,0);
    for(l=0;l<ListCount;l++)
    {
        if(l==From)
            continue;
        Move=Top-(int)SendMessageW(Lists[l],LVM_GETTOPINDEX,0,0);
        if(Move==0)
            continue;
        Rect.left=LVIR_BOUNDS;
        if(SendMessageW(Lists[l],LVM_GETITEMRECT,0,(LPARAM)&Rect))
        {
            SendMessageW(Lists[l],LVM_SCROLL,0,Move*(Rect.bottom-Rect.top));
            if(IsWindowVisible(Lists[l]))
                UpdateWindow(Lists[l]);
        }
    }
    Syncing=false;
}

/*******************************************************************************
 * NAME:
 *    W32TreeList::OnKey
 *
 * SYNOPSIS:
 *    bool W32TreeList::OnKey(int Key);
 *
 * PARAMETERS:
 *    Key [I] -- The virtual key that was pressed
 *
 * FUNCTION:
 *    Handles the keys that expand and collapse rows (the same ones as Windows
 *    uses in a tree).
 *
 * RETURNS:
 *    true -- The key was handled
 *    false -- Let the list handle it
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool W32TreeList::OnKey(int Key)
{
    struct W32TreeRow *Row;

    Row=GetCurrentRow();
    if(Row==NULL || GetKeyState(VK_CONTROL)<0 || GetKeyState(VK_SHIFT)<0)
        return false;
    switch(Key)
    {
        case VK_LEFT:
            if(Row->Expanded && !Row->Children.empty())
                ToggleRow(Row);
            else if(Row->Parent!=NULL)
                GoToRow(Row->Parent);
        break;
        case VK_RIGHT:
            if(!Row->Expanded)
                ToggleRow(Row);
            else if(!Row->Children.empty())
                GoToRow(Row->Children[0]);
        break;
        case VK_ADD:
        case VK_SUBTRACT:
            if(Row->Expanded!=(Key==VK_ADD))
                ToggleRow(Row);
        break;
        case VK_MULTIPLY:
            SetExpanded(std::vector<struct W32TreeRow *>(1,Row),true);
            RowsChanged=true;
            UpdateRows();
        break;
        default:
        return false;
    }
    return true;
}

/*******************************************************************************
 * NAME:
 *    W32TreeList::ListProc
 *
 * SYNOPSIS:
 *    static LRESULT CALLBACK W32TreeList::ListProc(HWND Win,UINT Msg,
 *          WPARAM wParam,LPARAM lParam,UINT_PTR List,DWORD_PTR This);
 *    LRESULT W32TreeList::HandleMessage(int List,UINT Msg,WPARAM wParam,
 *          LPARAM lParam);
 *
 * PARAMETERS:
 *    Win [I] -- The list's window
 *    Msg [I] -- The message
 *    wParam [I] -- The first message argument
 *    lParam [I] -- The second message argument
 *    List [I] -- Which list this is
 *    This [I] -- The W32TreeList the list is part of
 *
 * FUNCTION:
 *    Gets the messages for the lists before they do.
 *
 * RETURNS:
 *    Depends on the message.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
LRESULT CALLBACK W32TreeList::ListProc(HWND Win,UINT Msg,WPARAM wParam,
        LPARAM lParam,UINT_PTR List,DWORD_PTR This)
{
    if(Msg==WM_NCDESTROY)
    {
        RemoveWindowSubclass(Win,ListProc,List);
        return DefSubclassProc(Win,Msg,wParam,lParam);
    }
    return ((W32TreeList *)This)->HandleMessage((int)List,Msg,wParam,lParam);
}

LRESULT W32TreeList::HandleMessage(int List,UINT Msg,WPARAM wParam,
        LPARAM lParam)
{
    LVHITTESTINFO Hit;
    LRESULT Result;
    RECT Rect;

    switch(Msg)
    {
        case WM_TIMER:
            if(wParam==UPDATE_TIMER)
            {
                UpdateRows();
                return 0;
            }
        break;
        case W32M_DEFERRED:
            SelectionEvent=false;
            ReadSelection();
            Owner->TreeSelectionChanged(List);
        return 0;
        case WM_KEYDOWN:
            if(wParam==VK_DELETE)
            {
                Owner->TreeDeletePressed(List);
                return 0;
            }
            if(OnKey((int)wParam))
                return 0;
        break;
        case WM_LBUTTONDOWN:
        case WM_LBUTTONDBLCLK:
            /* See if they clicked on the expand / collapse button */
            memset(&Hit,0,sizeof(Hit));
            Hit.pt.x=GET_X_LPARAM(lParam);
            Hit.pt.y=GET_Y_LPARAM(lParam);
            SendMessageW(Lists[List],LVM_SUBITEMHITTEST,0,(LPARAM)&Hit);
            if(Hit.iItem<0 || Hit.iItem>=(int)Visible.size() ||
                    Visible[Hit.iItem]==NULL || Hit.iSubItem!=0)
            {
                break;
            }
            Rect=GlyphRect(List,Hit.iItem);
            if(PtInRect(&Rect,Hit.pt) && !Visible[Hit.iItem]->Children.
                    empty())
            {
                SetFocus(Lists[List]);
                ToggleRow(Visible[Hit.iItem]);
                return 0;
            }
        break;
        default:
        break;
    }

    Result=DefSubclassProc(Lists[List],Msg,wParam,lParam);

    switch(Msg)
    {
        case WM_SIZE:
            StretchColumns(List);
        break;
        /* The things that can scroll the list */
        case WM_VSCROLL:
        case WM_MOUSEWHEEL:
        case WM_KEYDOWN:
        case WM_LBUTTONDOWN:
        case WM_MOUSEMOVE:
        case WM_TIMER:
            SyncScroll(List);
        break;
        default:
        break;
    }
    return Result;
}

/*******************************************************************************
 * NAME:
 *    W32TreeList::OnNotify
 *
 * SYNOPSIS:
 *    bool W32TreeList::OnNotify(NMHDR *Info,LRESULT &Result);
 *    void W32TreeList::GetCell(int List,NMLVDISPINFOW *Info);
 *    int W32TreeList::FindText(const NMLVFINDITEMW *Info);
 *
 * PARAMETERS:
 *    Info [I/O] -- What the list wants
 *    Result [O] -- What to return from the window procedure
 *    List [I] -- The list that is asking
 *
 * FUNCTION:
 *    OnNotify() handles the WM_NOTIFY messages from the lists.  GetCell() tells
 *    a list what to show in a cell.  FindText() finds the row that starts with
 *    what the user is typing.
 *
 * RETURNS:
 *    true -- It was from one of our lists (OnNotify())
 *    false -- It wasn't
 *    The index of the row or -1 if there isn't one (FindText())
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool W32TreeList::OnNotify(NMHDR *Info,LRESULT &Result)
{
    struct W32TreeRow *Row;
    int l;

    for(l=0;l<ListCount;l++)
        if(Info->hwndFrom==Lists[l])
            break;
    if(l>=ListCount)
        return false;

    Result=0;
    switch(Info->code)
    {
        case LVN_GETDISPINFOW:
            GetCell(l,(NMLVDISPINFOW *)Info);
        break;
        case LVN_ODFINDITEMW:
            Result=FindText((NMLVFINDITEMW *)Info);
        break;
        case LVN_ITEMCHANGED:
        case LVN_ODSTATECHANGED:
            if(!Syncing)
                SendSelectionLater(l);
        break;
        case LVN_ITEMACTIVATE:
            /* The item in this message is only right if it was the mouse, but
               both ways only work on the current row */
            Row=GetCurrentRow();
            if(Row==NULL)
                break;
            ToggleRow(Row);
            Owner->TreeActivated(l,Row);
        break;
        case NM_SETFOCUS:
            Owner->TreeGotFocus(l);
        break;
        case NM_CUSTOMDRAW:
            Result=OnCustomDraw(l,(NMLVCUSTOMDRAW *)Info);
        break;
        default:
        break;
    }
    return true;
}

void W32TreeList::GetCell(int List,NMLVDISPINFOW *Info)
{
    const struct W32TreeCells *Cells;
    struct W32TreeRow *Row;
    LVITEMW &Item=Info->item;

    Row=NULL;
    if(Item.iItem>=0 && Item.iItem<(int)Visible.size())
        Row=Visible[Item.iItem];
    if(Row==NULL)
    {
        if((Item.mask&LVIF_TEXT) && Item.cchTextMax>0)
            Item.pszText[0]=0;
        return;
    }
    Cells=&Row->Cells[List];
    if((Item.mask&LVIF_TEXT) && Item.cchTextMax>0 && Item.iSubItem>=0 &&
            Item.iSubItem<W32TREE_MAX_COLUMNS)
    {
        lstrcpynW(Item.pszText,
                Cells->Text[ShownColumns[Item.iSubItem]].c_str(),
                Item.cchTextMax);
    }
    if(Item.mask&LVIF_IMAGE)
    {
        Item.iImage=(Cells->Icon==W32TREE_NO_ICON)?I_IMAGENONE:Cells->Icon;
    }
    /* Leave room for the expand / collapse button */
    if(Item.mask&LVIF_INDENT)
        Item.iIndent=Row->Level+1;
}

int W32TreeList::FindText(const NMLVFINDITEMW *Info)
{
    size_t Len;
    int Count;
    int Index;
    int r;

    if(!(Info->lvfi.flags&LVFI_STRING) || Info->lvfi.psz==NULL)
        return -1;
    Len=wcslen(Info->lvfi.psz);
    Count=(int)Visible.size();
    for(r=0;r<Count;r++)
    {
        Index=(std::max(0,Info->iStart)+r)%Count;
        if(Visible[Index]!=NULL && _wcsnicmp(Visible[Index]->Cells[0].
                Text[0].c_str(),Info->lvfi.psz,Len)==0)
        {
            return Index;
        }
    }
    return -1;
}

/*******************************************************************************
 * NAME:
 *    W32TreeList::OnCustomDraw
 *
 * SYNOPSIS:
 *    LRESULT W32TreeList::OnCustomDraw(int List,NMLVCUSTOMDRAW *Draw);
 *    RECT W32TreeList::GlyphRect(int List,int Index);
 *    void W32TreeList::DrawGlyph(int List,HDC DC,int Index,bool Expanded);
 *
 * PARAMETERS:
 *    List [I] -- The list that is being drawn
 *    Draw [I/O] -- What is being drawn
 *    Index [I] -- The index of the row
 *    DC [I] -- Where to draw
 *    Expanded [I] -- The row is expanded
 *
 * FUNCTION:
 *    OnCustomDraw() sets the font and colour for each row and adds the expand /
 *    collapse button.  GlyphRect() gets where that button goes and DrawGlyph()
 *    draws it.
 *
 * RETURNS:
 *    What to tell the list (CDRF_xxx) / where the button is.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
LRESULT W32TreeList::OnCustomDraw(int List,NMLVCUSTOMDRAW *Draw)
{
    struct W32TreeRow *Row;
    size_t Index;

    if(Draw->nmcd.dwDrawStage==CDDS_PREPAINT)
        return CDRF_NOTIFYITEMDRAW;
    Index=Draw->nmcd.dwItemSpec;
    if(Index>=Visible.size() || Visible[Index]==NULL)
        return CDRF_DODEFAULT;
    Row=Visible[Index];

    switch(Draw->nmcd.dwDrawStage)
    {
        case CDDS_ITEMPREPAINT:
            Draw->clrText=Row->Cells[List].Color;
            if(Draw->clrText==CLR_DEFAULT)
                Draw->clrText=GetSysColor(COLOR_WINDOWTEXT);
            SelectObject(Draw->nmcd.hdc,Row->Cells[List].Font);
        return CDRF_NEWFONT|CDRF_NOTIFYPOSTPAINT;
        case CDDS_ITEMPOSTPAINT:
            if(!Row->Children.empty())
                DrawGlyph(List,Draw->nmcd.hdc,(int)Index,Row->Expanded);
        break;
        default:
        break;
    }
    return CDRF_DODEFAULT;
}

RECT W32TreeList::GlyphRect(int List,int Index)
{
    RECT Rect;

    memset(&Rect,0,sizeof(Rect));
    Rect.left=LVIR_ICON;
    SendMessageW(Lists[List],LVM_GETITEMRECT,Index,(LPARAM)&Rect);
    Rect.right=Rect.left;
    Rect.left-=W32_Scale(W32ICON_SIZE);
    return Rect;
}

void W32TreeList::DrawGlyph(int List,HDC DC,int Index,bool Expanded)
{
    COLORREF Color;
    HTHEME Theme;
    RECT Rect;
    int Size;
    int Mid;
    int x;
    int y;

    Rect=GlyphRect(List,Index);
    Theme=OpenThemeData(Lists[List],L"TREEVIEW");
    if(Theme!=NULL)
    {
        DrawThemeBackground(Theme,DC,TVP_GLYPH,Expanded?GLPS_OPENED:
                GLPS_CLOSED,&Rect,NULL);
        CloseThemeData(Theme);
        return;
    }

    /* A box with a plus or minus in it */
    Size=W32_Scale(GLYPH_SIZE)|1;
    x=(Rect.left+Rect.right-Size)/2;
    y=(Rect.top+Rect.bottom-Size)/2;
    Mid=Size/2;
    Color=GetSysColor(COLOR_WINDOWTEXT);
    W32_FillRect(DC,x,y,x+Size,y+Size,GetSysColor(COLOR_GRAYTEXT));
    W32_FillRect(DC,x+1,y+1,x+Size-1,y+Size-1,GetSysColor(COLOR_WINDOW));
    W32_FillRect(DC,x+2,y+Mid,x+Size-2,y+Mid+1,Color);
    if(!Expanded)
        W32_FillRect(DC,x+Mid,y+2,x+Mid+1,y+Size-2,Color);
}
