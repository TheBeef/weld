/*******************************************************************************
 * FILENAME:
 *    W32_FDTextEdit.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the text editor for one pane of a file comparison.
 *
 *    The Windows edit controls can't draw the differences behind the text, or
 *    undo changes made by the program, so this is our own editor.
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
#ifndef __W32_FDTEXTEDIT_H_
#define __W32_FDTEXTEDIT_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/UIFileDiffView.h"
#include "UI/Win32/W32_Common.h"
#include "UI/Win32/W32_MainWindow.h"
#include <string>
#include <vector>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
/* A position in the text.  'Col' is in UTF-16 units. */
struct W32FDPos
{
    int Line;
    int Col;
};

typedef enum
{
    e_W32FDEditKind_Other=0,
    e_W32FDEditKind_Typing,     // More typing can be added to this edit
    e_W32FDEditKind_Deleting,   // More deleting can be added to this edit
    e_W32FDEditKindMAX
} e_W32FDEditKindType;

/* A change to the text (for undo) */
struct W32FDEdit
{
    struct W32FDPos Start;
    std::wstring Removed;       // What was at 'Start' before the change
    std::wstring Inserted;      // What is at 'Start' after the change
    struct W32FDPos OldCursor;  // Where the cursor was before the change
    struct W32FDPos OldAnchor;
    int Group;                  // Same number means undone together
    e_W32FDEditKindType Kind;
};

/* Highlighted characters on a line, in UTF-16 units */
struct W32FDColRange
{
    int Line;
    int Start;
    int End;
};

/***  CLASS DEFINITIONS                ***/
/* What the editor tells the view about.  This is the view the editor is in. */
class W32FDTextEditOwner
{
    public:
        virtual ~W32FDTextEditOwner()
        {
        }
        virtual void EditLinesChanged(int Pane,int StartLine,int Added,
                int Removed)=0;
        virtual void EditModifiedChanged(int Pane,bool Modified)=0;
        virtual void EditCursorMoved(int Pane)=0;
        virtual void EditGotFocus(int Pane)=0;
        virtual void EditScrolled(int Pane)=0;
        virtual void EditScrolledSideways(int Pane,int x)=0;
        virtual void EditFileDropped(int Pane,const std::string &Path)=0;
};

class W32FDTextEdit
{
    public:
        HWND Win;

        W32FDTextEdit();
        ~W32FDTextEdit();
        bool Create(HWND Parent,struct UIMainWindow *NewMainWin,
                W32FDTextEditOwner *NewOwner,int NewPane);

        /* How it looks */
        void SetFont(const std::wstring &Name,int PointSize);
        void SetOptions(const struct UIFDVSettings &Settings);
        void SetContextCmds(const e_CmdType *Cmds,int Count);
        void SetLineHighlights(
                const std::vector<struct UIFDVLineHighlight> &HL);
        const std::vector<struct UIFDVLineHighlight> &GetLineHighlights(
                void);
        void SetInlineRanges(const std::vector<struct UIFDVCharRange> &R);
        void SetDimmedRanges(const std::vector<struct UIFDVCharRange> &R);
        void SetSyncLines(const std::vector<int> &NewLines);
        void Redraw(void);

        /* The text */
        void LoadText(const std::wstring &Text);
        std::wstring GetText(struct W32FDPos Start,struct W32FDPos End);
        std::wstring GetAllText(void);
        const std::wstring &GetLine(int Line);
        int GetLineCount(void);
        struct W32FDPos LineStart(int Line);
        struct W32FDPos TextEnd(void);
        void Replace(struct W32FDPos Start,struct W32FDPos End,
                const std::wstring &Text);
        void BeginEdit(void);
        void EndEdit(void);
        void Undo(void);
        void Redo(void);
        bool CanUndo(void);
        bool CanRedo(void);
        void Cut(void);
        void Copy(void);
        void Paste(void);
        void SelectAll(void);
        void SetReadOnly(bool NewReadOnly);
        bool IsReadOnly(void);
        void SetModified(bool Modified);
        bool IsModified(void);

        /* The cursor.  The selection is from the anchor to the cursor. */
        struct W32FDPos GetCursor(void);
        void GetSelection(struct W32FDPos &Start,struct W32FDPos &End);
        void Select(struct W32FDPos NewAnchor,struct W32FDPos NewCursor);
        void ReplaceSelection(const std::wstring &Text);
        void ShowCursor(void);
        struct W32FDPos NextChar(struct W32FDPos Pos);

        /* Scrolling */
        double LineTopY(int Line);
        void GetScroll(double &TopLine,double &PageLines,double &MaxTopLine);
        void SetScroll(double TopLine);
        void ScrollToLine(int Line,bool Center);
        void SetScrollX(int x);

    private:
        struct UIMainWindow *MainWin;
        W32FDTextEditOwner *Owner;
        int Pane;

        /* The text */
        std::vector<std::wstring> Lines;    // Always has at least one
        struct W32FDPos Cursor;
        struct W32FDPos Anchor;
        bool ReadOnly;

        /* Undo */
        std::vector<struct W32FDEdit> Edits;
        size_t UndoPos;             // The number of edits that are not undone
        long SavedPos;              // UndoPos when saved (-1 = can't get back)
        int EditGroup;
        int EditDepth;              // How deep in BeginEdit() we are

        /* What to tell the owner when the edit is finished */
        bool ChangePending;
        int ChangeStart;
        int ChangeAdded;
        int ChangeRemoved;
        bool SentModified;
        struct W32FDPos SentCursor;
        bool ShowCursorLater;       // Scroll to the cursor

        /* Drawing */
        HFONT Font;
        int LineHeight;
        int CharWidths[128];        // The width of each ASCII char
        int TabWidth;               // In pixels
        int IndentWidth;            // In chars
        bool InsertSpaces;
        bool ShowLineNumbers;
        bool ShowWhitespace;
        bool HighlightCurrentLine;
        bool WrapLines;
        std::vector<struct UIFDVLineHighlight> Highlights;
        std::vector<struct W32FDColRange> InlineRanges;
        std::vector<struct W32FDColRange> DimRanges;
        std::vector<int> SyncLines;
        std::vector<e_CmdType> ContextCmds;

        /* Where the lines are.  When wrapping a line can take more than one
           row on the screen. */
        std::vector<int> Widths;    // Of each line (when not wrapping)
        int MaxWidth;
        std::vector<int> Rows;      // The number of rows for each line
        std::vector<int> RowStarts; // The first row of each line (and the end)
        bool RowStartsValid;
        int WrapWidth;              // What the lines have been wrapped to
        int TopRow;                 // The first row on the screen
        int ScrollX;

        /* The mouse and keyboard */
        bool Selecting;
        DWORD LastDoubleClick;      // When (0 for never)
        int GoalX;                  // Where up / down try to stay (-1 = unset)
        int WheelLeft;
        wchar_t HighSurrogate;      // The first half of a typed character

        static LRESULT CALLBACK WindowProc(HWND Win,UINT Msg,WPARAM wParam,
                LPARAM lParam);
        LRESULT HandleMessage(UINT Msg,WPARAM wParam,LPARAM lParam);

        void ReplaceRaw(struct W32FDPos Start,struct W32FDPos End,
                const std::wstring &Text);
        struct W32FDPos PosAfter(struct W32FDPos Start,
                const std::wstring &Text);
        void AddChange(int StartLine,int Added,int Removed);
        void SendChanges(void);
        struct W32FDPos ClampPos(struct W32FDPos Pos);

        void MeasureLine(HDC DC,const std::wstring &Text,std::vector<int> &X);
        void WrapLine(const std::wstring &Text,const std::vector<int> &X,
                std::vector<int> &Starts);
        void MeasureLines(int First,int Count);
        void GetLineLayout(int Line,std::vector<int> &X,
                std::vector<int> &Starts);
        void MeasureAll(void);
        void UpdateRowStarts(void);
        int RowOfLine(int Line);
        int LineOfRow(int Row);
        int TotalRows(void);
        int PageRows(void);
        int MaxTopRow(void);
        double RowToLines(int Row);
        int GutterWidth(void);
        int TextWidth(void);
        void UpdateScrollBars(void);
        void SetTopRow(int Row);
        void OnScrollBar(int Bar,int Code);
        void OnWheel(int Delta,bool Sideways);
        void OnSize(void);

        void PosToPoint(struct W32FDPos Pos,int &Row,int &x);
        struct W32FDPos PointToPos(int Row,int x);
        struct W32FDPos MouseToPos(int x,int y);
        void UpdateCaret(void);
        void MoveTo(struct W32FDPos Pos,bool Extend);
        void MoveRows(int Count,bool Extend);
        struct W32FDPos PrevChar(struct W32FDPos Pos);
        struct W32FDPos PrevWord(struct W32FDPos Pos);
        struct W32FDPos NextWord(struct W32FDPos Pos);
        struct W32FDPos RowEdge(struct W32FDPos Pos,bool End);
        bool OnKey(int Key);
        void OnChar(wchar_t Char);
        void TypeText(const std::wstring &Text,bool Merge);
        void DeleteRange(struct W32FDPos From,struct W32FDPos To);
        bool HaveSelection(void);
        void InsertTab(void);
        void MouseDown(int x,int y,bool Extend);
        void MouseDrag(void);
        void SelectWord(struct W32FDPos Pos);
        void ShowContextMenu(LPARAM Pos);

        void Paint(void);
        COLORREF LineColor(int Line);
        void PaintBackground(HDC DC,const RECT &Client);
        void PaintRow(HDC DC,int Line,int StartCol,int EndCol,
                const std::vector<int> &X,int y,bool LastRow);
        void PaintText(HDC DC,const std::wstring &Text,int From,int To,
                const std::vector<int> &X,int OffsetX,int y,COLORREF Color);
        void PaintGutter(HDC DC,const RECT &Client);
        void ConvertRanges(const std::vector<struct UIFDVCharRange> &In,
                std::vector<struct W32FDColRange> &Out);
};

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
bool operator<(const struct W32FDPos &a,const struct W32FDPos &b);
bool operator==(const struct W32FDPos &a,const struct W32FDPos &b);

#endif   /* end of "#ifndef __W32_FDTEXTEDIT_H_" */
