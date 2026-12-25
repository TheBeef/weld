/*******************************************************************************
 * FILENAME:
 *    W32_TreeList.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has a tree with columns, used by the folder and version
 *    control views.
 *
 *    Windows doesn't have one of these, so this is a list control that only
 *    has the rows that can be seen in it (the parents are expanded).  It can
 *    have more than one list side by side that all show the same rows with
 *    different cells.  They scroll, expand, and select together.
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
#ifndef __W32_TREELIST_H_
#define __W32_TREELIST_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/Win32/W32_Common.h"
#include <stdint.h>
#include <string>
#include <vector>

/***  DEFINES                          ***/
#define W32TREE_MAX_LISTS       3
#define W32TREE_MAX_COLUMNS     4
#define W32TREE_NO_ICON         -1

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
struct W32TreeColumn
{
    const wchar_t *Title;
    int Width;              // Before scaling
    bool AlignRight;
    bool Stretch;           // Gets the room that is left over
    bool Shown;
};

/* What a row looks like in one of the lists */
struct W32TreeCells
{
    std::wstring Text[W32TREE_MAX_COLUMNS];
    int Icon;               // e_W32IconType or W32TREE_NO_ICON
    COLORREF Color;         // CLR_DEFAULT for the normal text colour
    HFONT Font;
};

struct W32TreeRow
{
    uintptr_t ID;           // For whoever is using the tree
    struct W32TreeRow *Parent;
    std::vector<struct W32TreeRow *> Children;
    struct W32TreeCells Cells[W32TREE_MAX_LISTS];
    int Level;              // How many parents it has
    int Index;              // Where it is in the list (-1 = can't be seen)
    bool Expanded;
};

/***  CLASS DEFINITIONS                ***/
/* What the tree tells the view about.  This is the view it's in. */
class W32TreeListOwner
{
    public:
        virtual ~W32TreeListOwner()
        {
        }
        virtual void TreeActivated(int List,struct W32TreeRow *Row)=0;
        virtual void TreeSelectionChanged(int List)=0;
        virtual void TreeGotFocus(int List)=0;
        virtual void TreeDeletePressed(int List)=0;
};

class W32TreeList
{
    public:
        HWND Lists[W32TREE_MAX_LISTS];

        W32TreeList();
        ~W32TreeList();
        bool Create(HWND Parent,int Count,W32TreeListOwner *NewOwner);
        void SetColumns(const struct W32TreeColumn *NewColumns,int Count);
        bool OnNotify(NMHDR *Info,LRESULT &Result);

        struct W32TreeRow *AddRow(struct W32TreeRow *Parent,int Index,
                uintptr_t ID);
        void RemoveRow(struct W32TreeRow *Row);
        void ClearRows(void);
        void RowChanged(struct W32TreeRow *Row);
        void ExpandRow(struct W32TreeRow *Row,bool Expand);
        void ExpandAll(bool Expand);
        void GoToRow(struct W32TreeRow *Row);
        struct W32TreeRow *GetCurrentRow(void);
        std::vector<struct W32TreeRow *> GetSelectedRows(void);

    private:
        W32TreeListOwner *Owner;
        int ListCount;
        struct W32TreeColumn Columns[W32TREE_MAX_COLUMNS];
        int ColumnCount;
        int ShownColumns[W32TREE_MAX_COLUMNS];  // List column -> our column
        std::vector<struct W32TreeRow *> TopRows;
        std::vector<struct W32TreeRow *> Visible;   // The rows in the lists
        std::vector<struct W32TreeRow *> Selected;
        struct W32TreeRow *Current;
        bool RowsChanged;           // 'Visible' needs to be made again
        bool UpdatePending;         // A timer has been started to do it
        int SelectionFrom;          // The list the user is selecting in or -1
        bool SelectionEvent;        // Need to tell the owner
        bool Syncing;               // We are changing the lists

        static LRESULT CALLBACK ListProc(HWND Win,UINT Msg,WPARAM wParam,
                LPARAM lParam,UINT_PTR List,DWORD_PTR This);
        LRESULT HandleMessage(int List,UINT Msg,WPARAM wParam,
                LPARAM lParam);
        void FreeRow(struct W32TreeRow *Row);
        void AddVisible(const std::vector<struct W32TreeRow *> &Rows);
        void SetExpanded(const std::vector<struct W32TreeRow *> &Rows,
                bool Expand);
        void NeedUpdate(void);
        void UpdateRows(void);
        void FixSelection(void);
        void ShowSelection(int SkipList);
        void ReadSelection(void);
        void SendSelectionLater(int List);
        void SyncScroll(int From);
        void StretchColumns(int List);
        RECT GlyphRect(int List,int Index);
        void ToggleRow(struct W32TreeRow *Row);
        bool OnKey(int Key);
        LRESULT OnCustomDraw(int List,NMLVCUSTOMDRAW *Draw);
        void DrawGlyph(int List,HDC DC,int Index,bool Expanded);
        void GetCell(int List,NMLVDISPINFOW *Info);
        int FindText(const NMLVFINDITEMW *Info);
};

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/

#endif   /* end of "#ifndef __W32_TREELIST_H_" */
