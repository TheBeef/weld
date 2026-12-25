/*******************************************************************************
 * FILENAME:
 *    W32_FilterTable.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the table for editing the filters in the preferences
 *    dialog.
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
#include "UI/Win32/W32_FilterTable.h"
#include "OS/Win/Win_Str.h"
#include <string.h>

/*** DEFINES                  ***/
#define COL_ACTIVE              0
#define COL_LABEL               1
#define COL_PATTERN             2
#define COL_COUNT               3

#define MAX_CELL_TEXT           4096

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    W32FilterTable::W32FilterTable
 *
 * SYNOPSIS:
 *    W32FilterTable::W32FilterTable();
 *    void W32FilterTable::Attach(HWND NewList);
 *
 * PARAMETERS:
 *    NewList [I] -- The list control from the dialog.  The dialog must pass its
 *                   WM_NOTIFY messages to OnNotify().
 *
 * FUNCTION:
 *    Sets up the table / makes a list control into a table.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
W32FilterTable::W32FilterTable()
{
    List=NULL;
    EditBox=NULL;
    EditingRow=-1;
    EditingCol=-1;
}

void W32FilterTable::Attach(HWND NewList)
{
    static const wchar_t *Titles[COL_COUNT]={L"Active",L"Name",L"Pattern"};
    static const int Widths[COL_COUNT]={50,180,0};
    LVCOLUMNW Column;
    RECT Client;
    int c;

    List=NewList;
    SendMessageW(List,LVM_SETEXTENDEDLISTVIEWSTYLE,0,LVS_EX_CHECKBOXES|
            LVS_EX_FULLROWSELECT|LVS_EX_GRIDLINES);
    GetClientRect(List,&Client);
    memset(&Column,0,sizeof(Column));
    Column.mask=LVCF_TEXT|LVCF_WIDTH|LVCF_SUBITEM;
    for(c=0;c<COL_COUNT;c++)
    {
        Column.pszText=(wchar_t *)Titles[c];
        Column.iSubItem=c;
        Column.cx=W32_Scale(Widths[c]);
        if(c==COL_PATTERN)
        {
            /* The rest of the room (but leave space for the scroll bar) */
            Column.cx=Client.right-W32_Scale(Widths[COL_ACTIVE]+
                    Widths[COL_LABEL])-GetSystemMetrics(SM_CXVSCROLL);
        }
        SendMessageW(List,LVM_INSERTCOLUMNW,c,(LPARAM)&Column);
    }
    SetWindowSubclass(List,ListProc,0,(DWORD_PTR)this);
}

/*******************************************************************************
 * NAME:
 *    W32FilterTable::AddRow
 *
 * SYNOPSIS:
 *    int W32FilterTable::AddRow(bool Active,const std::string &Label,
 *          const std::string &Pattern);
 *    void W32FilterTable::RemoveRow(int Row);
 *    int W32FilterTable::GetRowCount(void);
 *    void W32FilterTable::GetRow(int Row,bool &Active,std::string &Label,
 *          std::string &Pattern);
 *    int W32FilterTable::GetSelectedRow(void);
 *    void W32FilterTable::EditRow(int Row);
 *
 * PARAMETERS:
 *    Active [I/O] -- The filter is being used
 *    Label [I/O] -- The name of the filter
 *    Pattern [I/O] -- What the filter matches
 *    Row [I] -- The row
 *
 * FUNCTION:
 *    Adds, removes, and gets the rows.  EditRow() lets the user start typing a
 *    new name for a filter.
 *
 * RETURNS:
 *    The new row (AddRow()), the number of rows, or the selected row (-1 for
 *    none).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
int W32FilterTable::AddRow(bool Active,const std::string &Label,
        const std::string &Pattern)
{
    LVITEMW Item;
    int Row;

    memset(&Item,0,sizeof(Item));
    Item.mask=LVIF_TEXT;
    Item.iItem=GetRowCount();
    Item.pszText=(wchar_t *)L"";
    Row=(int)SendMessageW(List,LVM_INSERTITEMW,0,(LPARAM)&Item);
    if(Row<0)
        return -1;
    ListView_SetCheckState(List,Row,Active);
    SetCell(Row,COL_LABEL,Label);
    SetCell(Row,COL_PATTERN,Pattern);
    return Row;
}

void W32FilterTable::RemoveRow(int Row)
{
    EndEdit(false);
    SendMessageW(List,LVM_DELETEITEM,Row,0);
    if(Row>=GetRowCount())
        Row=GetRowCount()-1;
    if(Row>=0)
        SelectRow(Row);
}

int W32FilterTable::GetRowCount(void)
{
    return (int)SendMessageW(List,LVM_GETITEMCOUNT,0,0);
}

void W32FilterTable::GetRow(int Row,bool &Active,std::string &Label,
        std::string &Pattern)
{
    EndEdit(true);
    Active=ListView_GetCheckState(List,Row)!=0;
    Label=GetCell(Row,COL_LABEL);
    Pattern=GetCell(Row,COL_PATTERN);
}

int W32FilterTable::GetSelectedRow(void)
{
    return (int)SendMessageW(List,LVM_GETNEXTITEM,(WPARAM)-1,LVNI_SELECTED);
}

void W32FilterTable::EditRow(int Row)
{
    SelectRow(Row);
    StartEdit(Row,COL_LABEL);
}

/*******************************************************************************
 * NAME:
 *    W32FilterTable::GetCell
 *
 * SYNOPSIS:
 *    std::string W32FilterTable::GetCell(int Row,int Col);
 *    void W32FilterTable::SetCell(int Row,int Col,const std::string &Text);
 *    void W32FilterTable::SelectRow(int Row);
 *
 * PARAMETERS:
 *    Row [I] -- The row
 *    Col [I] -- The column (COL_xxx)
 *    Text [I] -- The new text
 *
 * FUNCTION:
 *    Gets / sets the text in a cell, or selects and scrolls to a row.
 *
 * RETURNS:
 *    The text (GetCell()).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
std::string W32FilterTable::GetCell(int Row,int Col)
{
    wchar_t Buff[MAX_CELL_TEXT];
    LVITEMW Item;

    memset(&Item,0,sizeof(Item));
    Buff[0]=0;
    Item.iSubItem=Col;
    Item.pszText=Buff;
    Item.cchTextMax=MAX_CELL_TEXT;
    SendMessageW(List,LVM_GETITEMTEXTW,Row,(LPARAM)&Item);
    return Win_WideToUTF8(Buff);
}

void W32FilterTable::SetCell(int Row,int Col,const std::string &Text)
{
    std::wstring Wide;
    LVITEMW Item;

    Wide=Win_UTF8ToWide(Text);
    memset(&Item,0,sizeof(Item));
    Item.iSubItem=Col;
    Item.pszText=&Wide[0];
    SendMessageW(List,LVM_SETITEMTEXTW,Row,(LPARAM)&Item);
}

void W32FilterTable::SelectRow(int Row)
{
    LVITEMW Item;

    memset(&Item,0,sizeof(Item));
    Item.stateMask=LVIS_SELECTED|LVIS_FOCUSED;
    Item.state=LVIS_SELECTED|LVIS_FOCUSED;
    SendMessageW(List,LVM_SETITEMSTATE,Row,(LPARAM)&Item);
    SendMessageW(List,LVM_ENSUREVISIBLE,Row,FALSE);
}

/*******************************************************************************
 * NAME:
 *    W32FilterTable::StartEdit
 *
 * SYNOPSIS:
 *    void W32FilterTable::StartEdit(int Row,int Col);
 *    void W32FilterTable::EndEdit(bool Save);
 *
 * PARAMETERS:
 *    Row [I] -- The row to edit
 *    Col [I] -- The column to edit (COL_xxx)
 *    Save [I] -- Keep what was typed
 *
 * FUNCTION:
 *    Puts a text box over a cell / takes it away again.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    W32FilterTable::EditProc()
 ******************************************************************************/
void W32FilterTable::StartEdit(int Row,int Col)
{
    RECT Rect;

    EndEdit(true);
    Rect.top=Col;
    Rect.left=LVIR_LABEL;
    if(!SendMessageW(List,LVM_GETSUBITEMRECT,Row,(LPARAM)&Rect))
        return;
    EditBox=W32_MakeWindow(List,L"EDIT",Win_UTF8ToWide(GetCell(Row,Col)).
            c_str(),WS_VISIBLE|WS_BORDER|ES_AUTOHSCROLL,0,0);
    if(EditBox==NULL)
        return;
    EditingRow=Row;
    EditingCol=Col;
    SendMessageW(EditBox,EM_SETLIMITTEXT,MAX_CELL_TEXT-1,0);
    SetWindowSubclass(EditBox,EditProc,0,(DWORD_PTR)this);
    W32_MoveWindow(EditBox,Rect.left,Rect.top,Rect.right-Rect.left,
            Rect.bottom-Rect.top);
    SetFocus(EditBox);
    SendMessageW(EditBox,EM_SETSEL,0,-1);
}

void W32FilterTable::EndEdit(bool Save)
{
    HWND OldEdit;

    if(EditBox==NULL)
        return;
    /* Freeing it takes away the focus, which calls this again */
    OldEdit=EditBox;
    EditBox=NULL;
    if(Save)
        SetCell(EditingRow,EditingCol,W32_GetText(OldEdit));
    if(GetFocus()==OldEdit)
        SetFocus(List);
    DestroyWindow(OldEdit);
}

/*******************************************************************************
 * NAME:
 *    W32FilterTable::OnNotify
 *
 * SYNOPSIS:
 *    bool W32FilterTable::OnNotify(NMHDR *Info);
 *    static LRESULT CALLBACK W32FilterTable::ListProc(HWND Win,UINT Msg,
 *          WPARAM wParam,LPARAM lParam,UINT_PTR ID,DWORD_PTR This);
 *    static LRESULT CALLBACK W32FilterTable::EditProc(HWND Win,UINT Msg,
 *          WPARAM wParam,LPARAM lParam,UINT_PTR ID,DWORD_PTR This);
 *
 * PARAMETERS:
 *    Info [I] -- What happened
 *    Win [I] -- The window
 *    Msg [I] -- The message
 *    wParam [I] -- The first message argument
 *    lParam [I] -- The second message argument
 *    ID [I] -- The subclass ID
 *    This [I] -- The W32FilterTable the window is part of
 *
 * FUNCTION:
 *    OnNotify() starts editing when a cell is double clicked or F2 is pressed.
 *    ListProc() stops it if the list is scrolled.  EditProc() handles the keys
 *    in the text box: enter and tab keep the change (tab also goes to the next
 *    cell) and escape doesn't.
 *
 * RETURNS:
 *    true -- It was from this table (OnNotify())
 *    false -- It wasn't
 *    For the others this depends on the message
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool W32FilterTable::OnNotify(NMHDR *Info)
{
    NMITEMACTIVATE *Click;

    if(Info->hwndFrom!=List)
        return false;
    if(Info->code==(UINT)NM_DBLCLK)
    {
        Click=(NMITEMACTIVATE *)Info;
        if(Click->iItem>=0 && Click->iSubItem>=COL_LABEL)
            StartEdit(Click->iItem,Click->iSubItem);
    }
    else if(Info->code==(UINT)LVN_KEYDOWN &&
            ((NMLVKEYDOWN *)Info)->wVKey==VK_F2 && GetSelectedRow()>=0)
    {
        StartEdit(GetSelectedRow(),COL_LABEL);
    }
    return true;
}

LRESULT CALLBACK W32FilterTable::ListProc(HWND Win,UINT Msg,WPARAM wParam,
        LPARAM lParam,UINT_PTR ID,DWORD_PTR This)
{
    switch(Msg)
    {
        case WM_VSCROLL:
        case WM_HSCROLL:
        case WM_MOUSEWHEEL:
            ((W32FilterTable *)This)->EndEdit(true);
        break;
        case WM_NCDESTROY:
            RemoveWindowSubclass(Win,ListProc,ID);
        break;
        default:
        break;
    }
    return DefSubclassProc(Win,Msg,wParam,lParam);
}

LRESULT CALLBACK W32FilterTable::EditProc(HWND Win,UINT Msg,WPARAM wParam,
        LPARAM lParam,UINT_PTR ID,DWORD_PTR This)
{
    W32FilterTable *Table=(W32FilterTable *)This;
    int Row;
    int Col;

    switch(Msg)
    {
        case WM_GETDLGCODE:
            /* Or enter would press the dialog's OK button */
        return DefSubclassProc(Win,Msg,wParam,lParam)|DLGC_WANTALLKEYS;
        case WM_KEYDOWN:
            Row=Table->EditingRow;
            Col=Table->EditingCol;
            if(wParam==VK_RETURN || wParam==VK_ESCAPE || wParam==VK_TAB)
            {
                Table->EndEdit(wParam!=VK_ESCAPE);
                if(wParam==VK_TAB)
                {
                    Table->StartEdit(Row,Col==COL_LABEL?COL_PATTERN:
                            COL_LABEL);
                }
                return 0;
            }
        break;
        case WM_CHAR:
            /* These beep */
            if(wParam==VK_RETURN || wParam==VK_ESCAPE || wParam==VK_TAB)
                return 0;
        break;
        case WM_KILLFOCUS:
            DefSubclassProc(Win,Msg,wParam,lParam);
            Table->EndEdit(true);
        return 0;
        case WM_NCDESTROY:
            RemoveWindowSubclass(Win,EditProc,ID);
        break;
        default:
        break;
    }
    return DefSubclassProc(Win,Msg,wParam,lParam);
}
