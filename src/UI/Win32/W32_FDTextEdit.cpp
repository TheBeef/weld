/*******************************************************************************
 * FILENAME:
 *    W32_FDTextEdit.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the text editor for one pane of a file comparison.  The
 *    text is stored as a list of lines, each change is kept so it can be
 *    undone, and the differences are drawn behind the text.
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
#include "UI/Win32/W32_FDTextEdit.h"
#include "UI/Win32/W32_Colors.h"
#include <algorithm>
#include <imm.h>
#include <limits.h>
#include <math.h>
#include <shellapi.h>
#include <string.h>
#include <wctype.h>

/*** DEFINES                  ***/
#define TEXTEDIT_CLASS          L"WeldTextEdit"

#define SELECT_TIMER            1
#define SELECT_TIMER_MS         50

/* Sizes (before scaling) */
#define TEXT_MARGIN             4       // Before the start of the text
#define GUTTER_PADDING          4       // Each side of the line numbers
#define EXTRA_SCROLL            20      // Past the end of the longest line
#define WHEEL_SIDEWAYS          40
#define MIN_LINE_DIGITS         3

/* The most chars to draw at once (ExtTextOut() has a limit of 8192) */
#define MAX_RUN                 4096

/* What to draw a char with */
#define ATTR_INLINE             0x01
#define ATTR_DIM                0x02
#define ATTR_SELECTED           0x04

#define CHAR_SHOW_TAB           0x2192  // Right arrow
#define CHAR_SHOW_SPACE         0x00B7  // Middle dot

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/
typedef enum
{
    e_CharKind_Space=0,
    e_CharKind_Word,
    e_CharKind_Punct,
    e_CharKindMAX
} e_CharKindType;

/*** FUNCTION PROTOTYPES      ***/
static e_CharKindType CharKind(wchar_t Char);
static bool RangeLineLess(const struct W32FDColRange &a,
        const struct W32FDColRange &b);
static void MarkRanges(const std::vector<struct W32FDColRange> &Ranges,
        int Line,int From,int To,unsigned char Attr,
        std::vector<unsigned char> &Attrs);
static struct W32FDPos MakePos(int Line,int Col);

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    operator<
 *
 * SYNOPSIS:
 *    bool operator<(const struct W32FDPos &a,const struct W32FDPos &b);
 *    bool operator==(const struct W32FDPos &a,const struct W32FDPos &b);
 *    static struct W32FDPos MakePos(int Line,int Col);
 *
 * PARAMETERS:
 *    a [I] -- The first position
 *    b [I] -- The second position
 *    Line [I] -- The line
 *    Col [I] -- The column
 *
 * FUNCTION:
 *    Compares / makes text positions.
 *
 * RETURNS:
 *    true if 'a' is before 'b' / is the same as 'b', or the new position.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool operator<(const struct W32FDPos &a,const struct W32FDPos &b)
{
    if(a.Line!=b.Line)
        return a.Line<b.Line;
    return a.Col<b.Col;
}

bool operator==(const struct W32FDPos &a,const struct W32FDPos &b)
{
    return a.Line==b.Line && a.Col==b.Col;
}

static struct W32FDPos MakePos(int Line,int Col)
{
    struct W32FDPos Pos;

    Pos.Line=Line;
    Pos.Col=Col;
    return Pos;
}

/*******************************************************************************
 * NAME:
 *    CharKind
 *
 * SYNOPSIS:
 *    static e_CharKindType CharKind(wchar_t Char);
 *
 * PARAMETERS:
 *    Char [I] -- The character
 *
 * FUNCTION:
 *    Gets what a character is, for finding the start and end of words.
 *
 * RETURNS:
 *    The kind of character.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static e_CharKindType CharKind(wchar_t Char)
{
    if(iswspace(Char))
        return e_CharKind_Space;
    if(Char==L'_' || IsCharAlphaNumericW(Char) || IS_HIGH_SURROGATE(Char) ||
            IS_LOW_SURROGATE(Char))
    {
        return e_CharKind_Word;
    }
    return e_CharKind_Punct;
}

/*******************************************************************************
 * NAME:
 *    W32FDTextEdit::W32FDTextEdit
 *
 * SYNOPSIS:
 *    W32FDTextEdit::W32FDTextEdit();
 *    W32FDTextEdit::~W32FDTextEdit();
 *    bool W32FDTextEdit::Create(HWND Parent,struct UIMainWindow *NewMainWin,
 *          W32FDTextEditOwner *NewOwner,int NewPane);
 *
 * PARAMETERS:
 *    Parent [I] -- The window to put the editor in
 *    NewMainWin [I] -- The main window (for the right click menu)
 *    NewOwner [I] -- What to tell about changes
 *    NewPane [I] -- The pane number to give the owner
 *
 * FUNCTION:
 *    Sets up / frees / makes the editor.
 *
 * RETURNS:
 *    true -- The editor was made
 *    false -- There was an error
 *
 * SEE ALSO:
 *
 ******************************************************************************/
W32FDTextEdit::W32FDTextEdit()
{
    Win=NULL;
    MainWin=NULL;
    Owner=NULL;
    Pane=0;
    Lines.push_back(L"");
    Cursor=MakePos(0,0);
    Anchor=Cursor;
    ReadOnly=false;
    UndoPos=0;
    SavedPos=0;
    EditGroup=0;
    EditDepth=0;
    ChangePending=false;
    ChangeStart=0;
    ChangeAdded=0;
    ChangeRemoved=0;
    SentModified=false;
    SentCursor=Cursor;
    ShowCursorLater=false;
    Font=NULL;
    LineHeight=1;
    memset(CharWidths,0,sizeof(CharWidths));
    TabWidth=1;
    IndentWidth=8;
    InsertSpaces=false;
    ShowLineNumbers=true;
    ShowWhitespace=false;
    HighlightCurrentLine=false;
    WrapLines=false;
    Widths.push_back(0);
    MaxWidth=0;
    Rows.push_back(1);
    RowStartsValid=false;
    WrapWidth=0;
    TopRow=0;
    ScrollX=0;
    Selecting=false;
    LastDoubleClick=0;
    GoalX=-1;
    WheelLeft=0;
    HighSurrogate=0;
}

W32FDTextEdit::~W32FDTextEdit()
{
    /* The window is freed when its parent is */
    if(Font!=NULL)
        DeleteObject(Font);
}

bool W32FDTextEdit::Create(HWND Parent,struct UIMainWindow *NewMainWin,
        W32FDTextEditOwner *NewOwner,int NewPane)
{
    HWND NewWin;

    MainWin=NewMainWin;
    Owner=NewOwner;
    Pane=NewPane;
    if(!W32_RegisterClass(TEXTEDIT_CLASS,WindowProc,CS_DBLCLKS,IDC_IBEAM,
            NULL))
    {
        return false;
    }
    NewWin=W32_MakeWindow(Parent,TEXTEDIT_CLASS,L"",WS_VISIBLE|WS_VSCROLL|
            WS_HSCROLL|WS_TABSTOP,WS_EX_ACCEPTFILES,0,this);
    if(NewWin==NULL)
        return false;
    Win=NewWin;
    SetFont(W32_GetFixedFontName(),10);
    return true;
}

/*******************************************************************************
 * NAME:
 *    W32FDTextEdit::SetFont
 *
 * SYNOPSIS:
 *    void W32FDTextEdit::SetFont(const std::wstring &Name,int PointSize);
 *    void W32FDTextEdit::SetOptions(const struct UIFDVSettings &Settings);
 *    void W32FDTextEdit::SetContextCmds(const e_CmdType *Cmds,int Count);
 *
 * PARAMETERS:
 *    Name [I] -- The name of the font
 *    PointSize [I] -- The size of the font
 *    Settings [I] -- How the editor looks and works (not the font)
 *    Cmds [I] -- Extra commands for the right click menu (e_CmdMAX for a
 *                separator)
 *    Count [I] -- The number of commands
 *
 * FUNCTION:
 *    Editor options.  The line at the top of the screen stays there.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void W32FDTextEdit::SetFont(const std::wstring &Name,int PointSize)
{
    TEXTMETRICW Metrics;
    HGDIOBJ OldFont;
    HFONT NewFont;
    HDC DC;
    int TopLine;

    /* W32_Scale(96) is the number of pixels in an inch */
    NewFont=CreateFontW(-MulDiv(PointSize,W32_Scale(96),72),0,0,0,FW_NORMAL,
            FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS,DEFAULT_QUALITY,FIXED_PITCH|FF_MODERN,
            Name.c_str());
    if(NewFont==NULL)
        return;
    TopLine=LineOfRow(TopRow);
    if(Font!=NULL)
        DeleteObject(Font);
    Font=NewFont;

    DC=GetDC(Win);
    OldFont=SelectObject(DC,Font);
    GetTextMetricsW(DC,&Metrics);
    GetCharWidth32W(DC,0,127,CharWidths);
    SelectObject(DC,OldFont);
    ReleaseDC(Win,DC);
    LineHeight=std::max(1,(int)(Metrics.tmHeight+Metrics.tmExternalLeading));
    TabWidth=std::max(1,CharWidths[' ']*IndentWidth);

    MeasureAll();
    SetTopRow(RowOfLine(TopLine));
    if(GetFocus()==Win)
    {
        /* The size of the caret depends on the font */
        DestroyCaret();
        CreateCaret(Win,NULL,W32_Scale(1),LineHeight);
        ::ShowCaret(Win);
    }
    UpdateCaret();
    Redraw();
}

void W32FDTextEdit::SetOptions(const struct UIFDVSettings &Settings)
{
    int TopLine;

    TopLine=LineOfRow(TopRow);
    IndentWidth=Settings.IndentWidth>0?Settings.IndentWidth:8;
    InsertSpaces=Settings.InsertSpaces;
    ShowLineNumbers=Settings.ShowLineNumbers;
    ShowWhitespace=Settings.ShowWhitespace;
    HighlightCurrentLine=Settings.HighlightCurrentLine;
    WrapLines=Settings.WrapLines;
    TabWidth=std::max(1,CharWidths[' ']*IndentWidth);
    if(WrapLines)
        ScrollX=0;
    MeasureAll();
    SetTopRow(RowOfLine(TopLine));
    UpdateCaret();
    Redraw();
}

void W32FDTextEdit::SetContextCmds(const e_CmdType *Cmds,int Count)
{
    ContextCmds.assign(Cmds,Cmds+Count);
}

/*******************************************************************************
 * NAME:
 *    W32FDTextEdit::SetLineHighlights
 *
 * SYNOPSIS:
 *    void W32FDTextEdit::SetLineHighlights(
 *          const std::vector<struct UIFDVLineHighlight> &HL);
 *    const std::vector<struct UIFDVLineHighlight> &
 *          W32FDTextEdit::GetLineHighlights(void);
 *    void W32FDTextEdit::SetInlineRanges(
 *          const std::vector<struct UIFDVCharRange> &R);
 *    void W32FDTextEdit::SetDimmedRanges(
 *          const std::vector<struct UIFDVCharRange> &R);
 *    void W32FDTextEdit::SetSyncLines(const std::vector<int> &NewLines);
 *    void W32FDTextEdit::Redraw(void);
 *
 * PARAMETERS:
 *    HL [I] -- The chunks to highlight
 *    R [I] -- The char ranges to highlight / to draw dimmed because they were
 *             removed by the filters
 *    NewLines [I] -- The lines that have sync points
 *
 * FUNCTION:
 *    Sets / gets what is highlighted.  Redraw() draws everything again.
 *
 * RETURNS:
 *    The chunks (GetLineHighlights()).
 *
 * SEE ALSO:
 *    W32FDTextEdit::Paint()
 ******************************************************************************/
void W32FDTextEdit::SetLineHighlights(
        const std::vector<struct UIFDVLineHighlight> &HL)
{
    Highlights=HL;
    Redraw();
}

const std::vector<struct UIFDVLineHighlight> &
        W32FDTextEdit::GetLineHighlights(void)
{
    return Highlights;
}

void W32FDTextEdit::SetInlineRanges(
        const std::vector<struct UIFDVCharRange> &R)
{
    ConvertRanges(R,InlineRanges);
    Redraw();
}

void W32FDTextEdit::SetDimmedRanges(
        const std::vector<struct UIFDVCharRange> &R)
{
    ConvertRanges(R,DimRanges);
    Redraw();
}

void W32FDTextEdit::SetSyncLines(const std::vector<int> &NewLines)
{
    SyncLines=NewLines;
    Redraw();
}

void W32FDTextEdit::Redraw(void)
{
    InvalidateRect(Win,NULL,FALSE);
}

/*******************************************************************************
 * NAME:
 *    W32FDTextEdit::ConvertRanges
 *
 * SYNOPSIS:
 *    void W32FDTextEdit::ConvertRanges(
 *          const std::vector<struct UIFDVCharRange> &In,
 *          std::vector<struct W32FDColRange> &Out);
 *    static bool RangeLineLess(const struct W32FDColRange &a,
 *          const struct W32FDColRange &b);
 *
 * PARAMETERS:
 *    In [I] -- The ranges, in Unicode code points
 *    Out [O] -- The ranges, in UTF-16 units and sorted by line
 *    a [I] -- The first range
 *    b [I] -- The second range
 *
 * FUNCTION:
 *    ConvertRanges() converts the ranges from the program (Windows uses UTF-16
 *    so chars outside the BMP take 2).  RangeLineLess() is for sorting them.
 *
 * RETURNS:
 *    true -- 'a' is on a line before 'b' (RangeLineLess())
 *    false -- It's not
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void W32FDTextEdit::ConvertRanges(
        const std::vector<struct UIFDVCharRange> &In,
        std::vector<struct W32FDColRange> &Out)
{
    struct W32FDColRange Range;
    size_t r;
    int Points;
    int i;

    Out.clear();
    for(r=0;r<In.size();r++)
    {
        if(In[r].Line<0 || In[r].Line>=(int)Lines.size())
            continue;
        const std::wstring &Text=Lines[In[r].Line];
        Range.Line=In[r].Line;
        Range.Start=(int)Text.size();
        Range.End=(int)Text.size();
        Points=0;
        for(i=0;i<(int)Text.size();i++)
        {
            /* The second half of a pair isn't a new code point */
            if(i>0 && IS_SURROGATE_PAIR(Text[i-1],Text[i]))
                continue;
            if(Points==In[r].StartCol)
                Range.Start=i;
            if(Points==In[r].EndCol)
            {
                Range.End=i;
                break;
            }
            Points++;
        }
        if(Range.Start<Range.End)
            Out.push_back(Range);
    }
    std::stable_sort(Out.begin(),Out.end(),RangeLineLess);
}

static bool RangeLineLess(const struct W32FDColRange &a,
        const struct W32FDColRange &b)
{
    return a.Line<b.Line;
}

/*******************************************************************************
 * NAME:
 *    W32FDTextEdit::LoadText
 *
 * SYNOPSIS:
 *    void W32FDTextEdit::LoadText(const std::wstring &Text);
 *
 * PARAMETERS:
 *    Text [I] -- The new text ("\n" line endings)
 *
 * FUNCTION:
 *    Replaces all the text without telling the owner the lines changed and
 *    without undo (used when loading a file).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    W32FDTextEdit::Replace()
 ******************************************************************************/
void W32FDTextEdit::LoadText(const std::wstring &Text)
{
    size_t Start;
    size_t End;

    Lines.clear();
    Start=0;
    for(;;)
    {
        End=Text.find(L'\n',Start);
        if(End==std::wstring::npos)
            break;
        Lines.push_back(Text.substr(Start,End-Start));
        Start=End+1;
    }
    Lines.push_back(Text.substr(Start));

    Cursor=MakePos(0,0);
    Anchor=Cursor;
    GoalX=-1;
    Edits.clear();
    UndoPos=0;
    SavedPos=0;
    ChangePending=false;
    Highlights.clear();
    InlineRanges.clear();
    DimRanges.clear();
    MeasureAll();
    SetScrollX(0);
    SetTopRow(0);
    SendChanges();
}

/*******************************************************************************
 * NAME:
 *    W32FDTextEdit::GetText
 *
 * SYNOPSIS:
 *    std::wstring W32FDTextEdit::GetText(struct W32FDPos Start,
 *          struct W32FDPos End);
 *    std::wstring W32FDTextEdit::GetAllText(void);
 *    const std::wstring &W32FDTextEdit::GetLine(int Line);
 *    int W32FDTextEdit::GetLineCount(void);
 *
 * PARAMETERS:
 *    Start [I] -- The start of the text to get
 *    End [I] -- The end of the text to get
 *    Line [I] -- The line to get
 *
 * FUNCTION:
 *    Gets text from the editor.
 *
 * RETURNS:
 *    The text ("\n" line endings) / the number of lines.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
std::wstring W32FDTextEdit::GetText(struct W32FDPos Start,
        struct W32FDPos End)
{
    std::wstring Ret;
    int l;

    if(Start.Line==End.Line)
        return Lines[Start.Line].substr(Start.Col,End.Col-Start.Col);
    Ret=Lines[Start.Line].substr(Start.Col);
    for(l=Start.Line+1;l<End.Line;l++)
    {
        Ret+=L'\n';
        Ret+=Lines[l];
    }
    Ret+=L'\n';
    Ret.append(Lines[End.Line],0,End.Col);
    return Ret;
}

std::wstring W32FDTextEdit::GetAllText(void)
{
    return GetText(MakePos(0,0),TextEnd());
}

const std::wstring &W32FDTextEdit::GetLine(int Line)
{
    static const std::wstring Empty;

    if(Line<0 || Line>=(int)Lines.size())
        return Empty;
    return Lines[Line];
}

int W32FDTextEdit::GetLineCount(void)
{
    return (int)Lines.size();
}

/*******************************************************************************
 * NAME:
 *    W32FDTextEdit::LineStart
 *
 * SYNOPSIS:
 *    struct W32FDPos W32FDTextEdit::LineStart(int Line);
 *    struct W32FDPos W32FDTextEdit::TextEnd(void);
 *    struct W32FDPos W32FDTextEdit::ClampPos(struct W32FDPos Pos);
 *    struct W32FDPos W32FDTextEdit::PosAfter(struct W32FDPos Start,
 *          const std::wstring &Text);
 *
 * PARAMETERS:
 *    Line [I] -- The line
 *    Pos [I] -- A position that may not be in the text
 *    Start [I] -- Where some text starts
 *    Text [I] -- The text that is there
 *
 * FUNCTION:
 *    Gets positions: the start of a line (or the end of the text if the line
 *    is past the end), the end of all the text, the closest position that is
 *    in the text, or the end of some text.
 *
 * RETURNS:
 *    The position.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
struct W32FDPos W32FDTextEdit::LineStart(int Line)
{
    if(Line>=(int)Lines.size())
        return TextEnd();
    return MakePos(std::max(0,Line),0);
}

struct W32FDPos W32FDTextEdit::TextEnd(void)
{
    return MakePos((int)Lines.size()-1,(int)Lines.back().size());
}

struct W32FDPos W32FDTextEdit::ClampPos(struct W32FDPos Pos)
{
    if(Pos.Line<0)
        return MakePos(0,0);
    if(Pos.Line>=(int)Lines.size())
        return TextEnd();
    Pos.Col=std::max(0,std::min(Pos.Col,(int)Lines[Pos.Line].size()));
    return Pos;
}

struct W32FDPos W32FDTextEdit::PosAfter(struct W32FDPos Start,
        const std::wstring &Text)
{
    size_t Last;

    Last=Text.rfind(L'\n');
    if(Last==std::wstring::npos)
        return MakePos(Start.Line,Start.Col+(int)Text.size());
    return MakePos(Start.Line+(int)std::count(Text.begin(),Text.end(),L'\n'),
            (int)(Text.size()-Last-1));
}

/*******************************************************************************
 * NAME:
 *    W32FDTextEdit::Replace
 *
 * SYNOPSIS:
 *    void W32FDTextEdit::Replace(struct W32FDPos Start,struct W32FDPos End,
 *          const std::wstring &Text);
 *    void W32FDTextEdit::ReplaceRaw(struct W32FDPos Start,
 *          struct W32FDPos End,const std::wstring &Text);
 *
 * PARAMETERS:
 *    Start [I] -- The start of the text to replace
 *    End [I] -- The end of the text to replace (the same as 'Start' to insert)
 *    Text [I] -- The new text ("\n" line endings, "" to delete)
 *
 * FUNCTION:
 *    Replace() changes the text in a way that can be undone.  All edits (from
 *    the user or the program) go through here.
 *
 *    ReplaceRaw() does the work of changing the lines.  It doesn't do anything
 *    about undo.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    W32FDTextEdit::BeginEdit(), W32FDTextEdit::Undo()
 ******************************************************************************/
void W32FDTextEdit::Replace(struct W32FDPos Start,struct W32FDPos End,
        const std::wstring &Text)
{
    struct W32FDEdit Edit;

    Start=ClampPos(Start);
    End=ClampPos(End);
    if(End<Start)
        std::swap(Start,End);
    Edit.Removed=GetText(Start,End);
    if(Edit.Removed==Text)
        return;

    BeginEdit();

    /* Anything that was undone can't be redone after this */
    if(UndoPos<Edits.size())
        Edits.resize(UndoPos);
    if(SavedPos>(long)UndoPos)
        SavedPos=-1;

    Edit.Start=Start;
    Edit.Inserted=Text;
    Edit.OldCursor=Cursor;
    Edit.OldAnchor=Anchor;
    Edit.Group=EditGroup;
    Edit.Kind=e_W32FDEditKind_Other;
    Edits.push_back(Edit);
    UndoPos++;

    ReplaceRaw(Start,End,Text);
    EndEdit();
}

void W32FDTextEdit::ReplaceRaw(struct W32FDPos Start,struct W32FDPos End,
        const std::wstring &Text)
{
    std::vector<std::wstring> NewLines;
    struct W32FDPos NewEnd;
    struct W32FDPos *Move[2];
    size_t From;
    size_t To;
    int Removed;
    int Added;
    int Both;
    int First;
    int l;
    int m;
    bool WasWidest;

    /* Split the new text into lines and add what is left of the old lines to
       each end */
    From=0;
    while((To=Text.find(L'\n',From))!=std::wstring::npos)
    {
        NewLines.push_back(Text.substr(From,To-From));
        From=To+1;
    }
    NewLines.push_back(Text.substr(From));
    NewLines.front().insert(0,Lines[Start.Line],0,Start.Col);
    NewLines.back().append(Lines[End.Line],End.Col,std::wstring::npos);

    Removed=End.Line-Start.Line;
    Added=(int)NewLines.size()-1;
    WasWidest=false;
    for(l=Start.Line;l<=End.Line;l++)
        if(Widths[l]>=MaxWidth)
            WasWidest=true;

    /* Reuse as many of the old lines as we can */
    First=Start.Line;
    Both=std::min(Removed,Added);
    for(l=0;l<=Both;l++)
        Lines[First+l].swap(NewLines[l]);
    if(Removed>Added)
    {
        Lines.erase(Lines.begin()+First+Both+1,Lines.begin()+End.Line+1);
        Widths.erase(Widths.begin()+First+Both+1,Widths.begin()+End.Line+1);
        Rows.erase(Rows.begin()+First+Both+1,Rows.begin()+End.Line+1);
    }
    else if(Added>Removed)
    {
        Lines.insert(Lines.begin()+First+Both+1,NewLines.begin()+Both+1,
                NewLines.end());
        Widths.insert(Widths.begin()+First+Both+1,Added-Removed,0);
        Rows.insert(Rows.begin()+First+Both+1,Added-Removed,1);
    }
    RowStartsValid=false;
    if(WasWidest)
        MaxWidth=0;
    MeasureLines(First,Added+1);
    if(WasWidest)
        MaxWidth=*std::max_element(Widths.begin(),Widths.end());

    /* Keep the cursor in step.  If it was in the text that was replaced then
       it goes to the end of the new text. */
    NewEnd=PosAfter(Start,Text);
    Move[0]=&Cursor;
    Move[1]=&Anchor;
    for(m=0;m<2;m++)
    {
        if(*Move[m]<Start)
            continue;
        if(!(End<*Move[m]))
        {
            *Move[m]=NewEnd;
        }
        else if(Move[m]->Line==End.Line)
        {
            Move[m]->Col+=NewEnd.Col-End.Col;
            Move[m]->Line=NewEnd.Line;
        }
        else
        {
            Move[m]->Line+=Added-Removed;
        }
    }
    AddChange(First,Added,Removed);
}

/*******************************************************************************
 * NAME:
 *    W32FDTextEdit::BeginEdit
 *
 * SYNOPSIS:
 *    void W32FDTextEdit::BeginEdit(void);
 *    void W32FDTextEdit::EndEdit(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Groups edits so they are undone as one step.  The owner is told about all
 *    of them as one change when the group is finished.  Groups can be inside
 *    other groups.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    W32FDTextEdit::Replace()
 ******************************************************************************/
void W32FDTextEdit::BeginEdit(void)
{
    if(EditDepth==0)
        EditGroup++;
    EditDepth++;
}

void W32FDTextEdit::EndEdit(void)
{
    if(EditDepth>0)
        EditDepth--;
    SendChanges();
}

/*******************************************************************************
 * NAME:
 *    W32FDTextEdit::AddChange
 *
 * SYNOPSIS:
 *    void W32FDTextEdit::AddChange(int StartLine,int Added,int Removed);
 *    void W32FDTextEdit::SendChanges(void);
 *
 * PARAMETERS:
 *    StartLine [I] -- The first line that changed
 *    Added [I] -- The number of line breaks that were added
 *    Removed [I] -- The number of line breaks that were removed
 *
 * FUNCTION:
 *    AddChange() remembers that some lines changed.  If there is already a
 *    change waiting to be sent then it's made bigger to cover both.
 *
 *    SendChanges() updates the screen and tells the owner about everything
 *    that has changed.  It does nothing if we are inside BeginEdit().
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    W32FDTextEdit::EndEdit()
 ******************************************************************************/
void W32FDTextEdit::AddChange(int StartLine,int Added,int Removed)
{
    int NewStart;
    int End;            // The last line that changed, before this change
    int OldEnd;         // The same line, before all the changes

    if(!ChangePending)
    {
        ChangePending=true;
        ChangeStart=StartLine;
        ChangeAdded=Added;
        ChangeRemoved=Removed;
        return;
    }
    NewStart=std::min(ChangeStart,StartLine);
    End=std::max(ChangeStart+ChangeAdded,StartLine+Removed);
    OldEnd=End-ChangeAdded+ChangeRemoved;
    ChangeStart=NewStart;
    ChangeAdded=End+Added-Removed-NewStart;
    ChangeRemoved=OldEnd-NewStart;
}

void W32FDTextEdit::SendChanges(void)
{
    if(EditDepth>0)
        return;

    if(ShowCursorLater)
    {
        ShowCursorLater=false;
        UpdateScrollBars();
        ShowCursor();
    }
    if(ChangePending)
    {
        /* The line numbers can get wider, which changes the wrapping */
        if(WrapLines && TextWidth()!=WrapWidth)
            MeasureAll();
        UpdateScrollBars();
        SetTopRow(TopRow);
        UpdateCaret();
        Redraw();

        ChangePending=false;
        Owner->EditLinesChanged(Pane,ChangeStart,ChangeAdded,ChangeRemoved);
    }
    if(IsModified()!=SentModified)
    {
        SentModified=IsModified();
        Owner->EditModifiedChanged(Pane,SentModified);
    }
    if(!(Cursor==SentCursor))
    {
        SentCursor=Cursor;
        Owner->EditCursorMoved(Pane);
    }
}

/*******************************************************************************
 * NAME:
 *    W32FDTextEdit::Undo
 *
 * SYNOPSIS:
 *    void W32FDTextEdit::Undo(void);
 *    void W32FDTextEdit::Redo(void);
 *    bool W32FDTextEdit::CanUndo(void);
 *    bool W32FDTextEdit::CanRedo(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Undoes / redoes the last group of edits.
 *
 * RETURNS:
 *    true -- There is something to undo / redo
 *    false -- There isn't
 *
 * SEE ALSO:
 *    W32FDTextEdit::BeginEdit()
 ******************************************************************************/
void W32FDTextEdit::Undo(void)
{
    int Group;

    if(!CanUndo() || EditDepth>0)
        return;
    Group=Edits[UndoPos-1].Group;
    BeginEdit();
    while(UndoPos>0 && Edits[UndoPos-1].Group==Group)
    {
        UndoPos--;
        const struct W32FDEdit &Edit=Edits[UndoPos];
        ReplaceRaw(Edit.Start,PosAfter(Edit.Start,Edit.Inserted),
                Edit.Removed);
        Cursor=Edit.OldCursor;
        Anchor=Edit.OldAnchor;
    }
    /* New typing must not be added to an old edit */
    if(UndoPos>0)
        Edits[UndoPos-1].Kind=e_W32FDEditKind_Other;
    GoalX=-1;
    EndEdit();
    ShowCursor();
}

void W32FDTextEdit::Redo(void)
{
    int Group;

    if(!CanRedo() || EditDepth>0)
        return;
    Group=Edits[UndoPos].Group;
    BeginEdit();
    while(UndoPos<Edits.size() && Edits[UndoPos].Group==Group)
    {
        const struct W32FDEdit &Edit=Edits[UndoPos];
        ReplaceRaw(Edit.Start,PosAfter(Edit.Start,Edit.Removed),
                Edit.Inserted);
        Cursor=PosAfter(Edit.Start,Edit.Inserted);
        Anchor=Cursor;
        UndoPos++;
    }
    Edits[UndoPos-1].Kind=e_W32FDEditKind_Other;
    GoalX=-1;
    EndEdit();
    ShowCursor();
}

bool W32FDTextEdit::CanUndo(void)
{
    return UndoPos>0 && !ReadOnly;
}

bool W32FDTextEdit::CanRedo(void)
{
    return UndoPos<Edits.size() && !ReadOnly;
}

/*******************************************************************************
 * NAME:
 *    W32FDTextEdit::Cut
 *
 * SYNOPSIS:
 *    void W32FDTextEdit::Cut(void);
 *    void W32FDTextEdit::Copy(void);
 *    void W32FDTextEdit::Paste(void);
 *    void W32FDTextEdit::SelectAll(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Standard edit commands.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void W32FDTextEdit::Cut(void)
{
    if(ReadOnly || !HaveSelection())
        return;
    Copy();
    ReplaceSelection(L"");
}

void W32FDTextEdit::Copy(void)
{
    struct W32FDPos Start;
    struct W32FDPos End;

    if(!HaveSelection())
        return;
    GetSelection(Start,End);
    W32_SetClipboardText(Win,GetText(Start,End));
}

void W32FDTextEdit::Paste(void)
{
    std::wstring Text;

    if(ReadOnly || !W32_GetClipboardText(Win,Text))
        return;
    ReplaceSelection(Text);
}

void W32FDTextEdit::SelectAll(void)
{
    /* This doesn't scroll to the cursor */
    Anchor=MakePos(0,0);
    Cursor=TextEnd();
    GoalX=-1;
    UpdateCaret();
    Redraw();
    SendChanges();
}

/*******************************************************************************
 * NAME:
 *    W32FDTextEdit::SetReadOnly
 *
 * SYNOPSIS:
 *    void W32FDTextEdit::SetReadOnly(bool NewReadOnly);
 *    bool W32FDTextEdit::IsReadOnly(void);
 *    void W32FDTextEdit::SetModified(bool Modified);
 *    bool W32FDTextEdit::IsModified(void);
 *
 * PARAMETERS:
 *    NewReadOnly [I] -- Stop the user from changing the text
 *    Modified [I] -- Has the text changed since it was saved
 *
 * FUNCTION:
 *    Sets / gets the state of the text.  Undoing back to where the text was
 *    saved makes it not modified again.
 *
 * RETURNS:
 *    The state.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void W32FDTextEdit::SetReadOnly(bool NewReadOnly)
{
    ReadOnly=NewReadOnly;
}

bool W32FDTextEdit::IsReadOnly(void)
{
    return ReadOnly;
}

void W32FDTextEdit::SetModified(bool Modified)
{
    if(!Modified)
        SavedPos=(long)UndoPos;
    else if(!IsModified())
        SavedPos=-1;
    SendChanges();
}

bool W32FDTextEdit::IsModified(void)
{
    return SavedPos!=(long)UndoPos;
}

/*******************************************************************************
 * NAME:
 *    W32FDTextEdit::GetCursor
 *
 * SYNOPSIS:
 *    struct W32FDPos W32FDTextEdit::GetCursor(void);
 *    void W32FDTextEdit::GetSelection(struct W32FDPos &Start,
 *          struct W32FDPos &End);
 *    bool W32FDTextEdit::HaveSelection(void);
 *    void W32FDTextEdit::Select(struct W32FDPos NewAnchor,
 *          struct W32FDPos NewCursor);
 *    void W32FDTextEdit::ReplaceSelection(const std::wstring &Text);
 *
 * PARAMETERS:
 *    Start [O] -- The start of the selected text
 *    End [O] -- The end of the selected text (the same as 'Start' if nothing
 *               is selected)
 *    NewAnchor [I] -- Where the selection starts
 *    NewCursor [I] -- Where the cursor goes (the other end of the selection)
 *    Text [I] -- The text to replace the selection with.  If nothing is
 *                selected then this is inserted at the cursor.
 *
 * FUNCTION:
 *    Cursor and selection functions.  Select() and ReplaceSelection() scroll
 *    to the cursor.
 *
 * RETURNS:
 *    The cursor / true if any text is selected.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
struct W32FDPos W32FDTextEdit::GetCursor(void)
{
    return Cursor;
}

void W32FDTextEdit::GetSelection(struct W32FDPos &Start,struct W32FDPos &End)
{
    Start=Anchor;
    End=Cursor;
    if(End<Start)
        std::swap(Start,End);
}

bool W32FDTextEdit::HaveSelection(void)
{
    return !(Anchor==Cursor);
}

void W32FDTextEdit::Select(struct W32FDPos NewAnchor,
        struct W32FDPos NewCursor)
{
    Anchor=ClampPos(NewAnchor);
    Cursor=ClampPos(NewCursor);
    GoalX=-1;
    ShowCursor();
    Redraw();
    SendChanges();
}

void W32FDTextEdit::ReplaceSelection(const std::wstring &Text)
{
    struct W32FDPos Start;
    struct W32FDPos End;

    GetSelection(Start,End);
    Replace(Start,End,Text);
    /* If it's the same text then it is still selected */
    Anchor=Cursor;
    GoalX=-1;
    ShowCursor();
    Redraw();
    SendChanges();
}

/*******************************************************************************
 * NAME:
 *    W32FDTextEdit::MeasureLine
 *
 * SYNOPSIS:
 *    void W32FDTextEdit::MeasureLine(HDC DC,const std::wstring &Text,
 *          std::vector<int> &X);
 *    void W32FDTextEdit::WrapLine(const std::wstring &Text,
 *          const std::vector<int> &X,std::vector<int> &Starts);
 *    void W32FDTextEdit::GetLineLayout(int Line,std::vector<int> &X,
 *          std::vector<int> &Starts);
 *
 * PARAMETERS:
 *    DC [I] -- Something to measure with (must have the font selected)
 *    Text [I] -- The line's text
 *    X [O] -- Where each char goes, from the start of the line.  There is one
 *             more than there are chars (the end of the line).
 *    Starts [O] -- The first char of each row
 *    Line [I] -- The line
 *
 * FUNCTION:
 *    MeasureLine() works out where each char in a line goes.  WrapLine() works
 *    out where the line needs to be split to fit.  GetLineLayout() does both
 *    for one of our lines.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    W32FDTextEdit::PaintText()
 ******************************************************************************/
void W32FDTextEdit::MeasureLine(HDC DC,const std::wstring &Text,
        std::vector<int> &X)
{
    SIZE Size;
    size_t i;
    size_t End;
    size_t c;
    int x;

    X.resize(Text.size()+1);
    X[0]=0;
    x=0;
    i=0;
    while(i<Text.size())
    {
        if(Text[i]==L'\t')
        {
            x=(x/TabWidth+1)*TabWidth;
            X[++i]=x;
            continue;
        }
        if(Text[i]<128)
        {
            x+=CharWidths[Text[i]];
            X[++i]=x;
            continue;
        }

        /* Windows has to measure these because they may come from another
           font or join together */
        End=i;
        while(End<Text.size() && Text[End]>=128 && End-i<MAX_RUN)
            End++;
        if(!GetTextExtentExPointW(DC,&Text[i],(int)(End-i),0,NULL,&X[i+1],
                &Size))
        {
            for(c=i;c<End;c++)
                X[c+1]=(int)(c-i+1)*CharWidths[' '];
        }
        for(c=i;c<End;c++)
            X[c+1]+=x;
        i=End;
        x=X[i];
    }
}

void W32FDTextEdit::WrapLine(const std::wstring &Text,
        const std::vector<int> &X,std::vector<int> &Starts)
{
    int Start;
    int End;
    int Space;
    int Len;

    Starts.clear();
    Starts.push_back(0);
    if(!WrapLines || WrapWidth<=0)
        return;
    Len=(int)Text.size();
    Start=0;
    while(X[Len]-X[Start]>WrapWidth)
    {
        /* Find how many chars fit (always at least one) */
        End=(int)(std::upper_bound(X.begin()+Start+1,X.end(),
                X[Start]+WrapWidth)-X.begin())-1;
        End=std::max(End,Start+1);
        if(End>=Len)
            break;
        /* Split after a space if there is one */
        for(Space=End;Space>Start;Space--)
            if(Text[Space-1]==L' ' || Text[Space-1]==L'\t')
                break;
        if(Space>Start)
            End=Space;
        else if(End>Start+1 && IS_SURROGATE_PAIR(Text[End-1],Text[End]))
            End--;
        Starts.push_back(End);
        Start=End;
    }
}

void W32FDTextEdit::GetLineLayout(int Line,std::vector<int> &X,
        std::vector<int> &Starts)
{
    HGDIOBJ OldFont;
    HDC DC;

    DC=GetDC(Win);
    OldFont=SelectObject(DC,Font);
    MeasureLine(DC,Lines[Line],X);
    SelectObject(DC,OldFont);
    ReleaseDC(Win,DC);
    WrapLine(Lines[Line],X,Starts);
}

/*******************************************************************************
 * NAME:
 *    W32FDTextEdit::MeasureLines
 *
 * SYNOPSIS:
 *    void W32FDTextEdit::MeasureLines(int First,int Count);
 *    void W32FDTextEdit::MeasureAll(void);
 *    void W32FDTextEdit::UpdateRowStarts(void);
 *
 * PARAMETERS:
 *    First [I] -- The first line to measure
 *    Count [I] -- The number of lines to measure
 *
 * FUNCTION:
 *    MeasureLines() works out the size of some lines after they change.
 *    MeasureAll() does all of them (when the text, font, or width changes).
 *    UpdateRowStarts() works out which row each line starts on.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void W32FDTextEdit::MeasureLines(int First,int Count)
{
    std::vector<int> Starts;
    std::vector<int> X;
    HGDIOBJ OldFont;
    HDC DC;
    int l;

    DC=GetDC(Win);
    OldFont=SelectObject(DC,Font);
    for(l=First;l<First+Count;l++)
    {
        MeasureLine(DC,Lines[l],X);
        Widths[l]=X.back();
        MaxWidth=std::max(MaxWidth,X.back());
        WrapLine(Lines[l],X,Starts);
        Rows[l]=(int)Starts.size();
    }
    SelectObject(DC,OldFont);
    ReleaseDC(Win,DC);
    RowStartsValid=false;
}

void W32FDTextEdit::MeasureAll(void)
{
    Widths.assign(Lines.size(),0);
    Rows.assign(Lines.size(),1);
    MaxWidth=0;
    WrapWidth=TextWidth();
    MeasureLines(0,(int)Lines.size());
    UpdateScrollBars();
}

void W32FDTextEdit::UpdateRowStarts(void)
{
    size_t l;
    int Row;

    if(RowStartsValid)
        return;
    RowStarts.resize(Rows.size()+1);
    Row=0;
    for(l=0;l<Rows.size();l++)
    {
        RowStarts[l]=Row;
        Row+=Rows[l];
    }
    RowStarts[l]=Row;
    RowStartsValid=true;
}

/*******************************************************************************
 * NAME:
 *    W32FDTextEdit::RowOfLine
 *
 * SYNOPSIS:
 *    int W32FDTextEdit::RowOfLine(int Line);
 *    int W32FDTextEdit::LineOfRow(int Row);
 *    int W32FDTextEdit::TotalRows(void);
 *    int W32FDTextEdit::PageRows(void);
 *    int W32FDTextEdit::MaxTopRow(void);
 *    double W32FDTextEdit::RowToLines(int Row);
 *
 * PARAMETERS:
 *    Line [I] -- The line
 *    Row [I] -- The row (from the start of the text)
 *
 * FUNCTION:
 *    Converts between lines and rows (these are the same unless the lines are
 *    being wrapped).  RowToLines() has a fraction if the row is part way
 *    through a line.
 *
 * RETURNS:
 *    The row / line / number of rows in the text / number of rows that fit on
 *    the screen / largest that TopRow can be.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
int W32FDTextEdit::RowOfLine(int Line)
{
    UpdateRowStarts();
    Line=std::max(0,std::min(Line,(int)Lines.size()));
    return RowStarts[Line];
}

int W32FDTextEdit::LineOfRow(int Row)
{
    std::vector<int>::iterator Found;

    UpdateRowStarts();
    Found=std::upper_bound(RowStarts.begin(),RowStarts.end()-1,Row);
    return std::max(0,(int)(Found-RowStarts.begin())-1);
}

int W32FDTextEdit::TotalRows(void)
{
    UpdateRowStarts();
    return RowStarts.back();
}

int W32FDTextEdit::PageRows(void)
{
    RECT Client;

    GetClientRect(Win,&Client);
    return std::max(1,(int)Client.bottom/LineHeight);
}

int W32FDTextEdit::MaxTopRow(void)
{
    return std::max(0,TotalRows()-PageRows());
}

double W32FDTextEdit::RowToLines(int Row)
{
    int Line;

    if(Row>=TotalRows())
        return (double)Lines.size();
    Line=LineOfRow(Row);
    return Line+(double)(Row-RowStarts[Line])/Rows[Line];
}

/*******************************************************************************
 * NAME:
 *    W32FDTextEdit::GutterWidth
 *
 * SYNOPSIS:
 *    int W32FDTextEdit::GutterWidth(void);
 *    int W32FDTextEdit::TextWidth(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Works out how wide the line number area is / how much room there is for
 *    the text.
 *
 * RETURNS:
 *    The width in pixels.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
int W32FDTextEdit::GutterWidth(void)
{
    size_t Count;
    int Digits;

    if(!ShowLineNumbers)
        return 0;
    Digits=1;
    for(Count=Lines.size();Count>=10;Count/=10)
        Digits++;
    return W32_Scale(GUTTER_PADDING)*2+CharWidths['9']*
            std::max(Digits,MIN_LINE_DIGITS);
}

int W32FDTextEdit::TextWidth(void)
{
    RECT Client;

    GetClientRect(Win,&Client);
    return std::max(1,(int)Client.right-GutterWidth()-
            W32_Scale(TEXT_MARGIN)*2);
}

/*******************************************************************************
 * NAME:
 *    W32FDTextEdit::LineTopY
 *
 * SYNOPSIS:
 *    double W32FDTextEdit::LineTopY(int Line);
 *
 * PARAMETERS:
 *    Line [I] -- The line (a line past the end is the end of the text)
 *
 * FUNCTION:
 *    Gets the y position (in the window) of the top of a line.  This works for
 *    lines that aren't on the screen as well.
 *
 * RETURNS:
 *    The y position.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
double W32FDTextEdit::LineTopY(int Line)
{
    return ((double)RowOfLine(Line)-TopRow)*LineHeight;
}

/*******************************************************************************
 * NAME:
 *    W32FDTextEdit::GetScroll
 *
 * SYNOPSIS:
 *    void W32FDTextEdit::GetScroll(double &TopLine,double &PageLines,
 *          double &MaxTopLine);
 *    void W32FDTextEdit::SetScroll(double TopLine);
 *    void W32FDTextEdit::ScrollToLine(int Line,bool Center);
 *    void W32FDTextEdit::SetTopRow(int Row);
 *    void W32FDTextEdit::SetScrollX(int x);
 *
 * PARAMETERS:
 *    TopLine [I/O] -- The first line on screen
 *    PageLines [O] -- The number of lines on screen
 *    MaxTopLine [O] -- The largest TopLine can be
 *    Line [I] -- The line to show
 *    Center [I] -- Put the line in the middle of the screen
 *    Row [I] -- The first row on the screen
 *    x [I] -- How far to scroll sideways, in pixels
 *
 * FUNCTION:
 *    Scrolling functions.  The owner is told if this really scrolls.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void W32FDTextEdit::GetScroll(double &TopLine,double &PageLines,
        double &MaxTopLine)
{
    TopLine=RowToLines(TopRow);
    PageLines=PageRows();
    if(WrapLines)
        PageLines=std::max(1.0,RowToLines(TopRow+PageRows())-TopLine);
    MaxTopLine=RowToLines(MaxTopRow());
}

void W32FDTextEdit::SetScroll(double TopLine)
{
    int Line;

    if(TopLine<0)
        TopLine=0;
    if(TopLine>=(double)Lines.size())
    {
        SetTopRow(TotalRows());
        return;
    }
    Line=(int)floor(TopLine);
    SetTopRow(RowOfLine(Line)+(int)lround((TopLine-Line)*Rows[Line]));
}

void W32FDTextEdit::ScrollToLine(int Line,bool Center)
{
    int Row;

    Row=RowOfLine(Line);
    if(Center)
        SetTopRow(Row-PageRows()/2);
    else if(Row<TopRow)
        SetTopRow(Row);
    else if(Row>=TopRow+PageRows())
        SetTopRow(Row-PageRows()+1);
}

void W32FDTextEdit::SetTopRow(int Row)
{
    Row=std::max(0,std::min(Row,MaxTopRow()));
    if(Row==TopRow)
        return;
    TopRow=Row;
    UpdateScrollBars();
    UpdateCaret();
    Redraw();
    Owner->EditScrolled(Pane);
}

void W32FDTextEdit::SetScrollX(int x)
{
    x=std::min(x,MaxWidth+W32_Scale(EXTRA_SCROLL)-TextWidth());
    if(x<0 || WrapLines)
        x=0;
    if(x==ScrollX)
        return;
    ScrollX=x;
    UpdateScrollBars();
    UpdateCaret();
    Redraw();
    Owner->EditScrolledSideways(Pane,ScrollX);
}

/*******************************************************************************
 * NAME:
 *    W32FDTextEdit::UpdateScrollBars
 *
 * SYNOPSIS:
 *    void W32FDTextEdit::UpdateScrollBars(void);
 *    void W32FDTextEdit::OnScrollBar(int Bar,int Code);
 *    void W32FDTextEdit::OnWheel(int Delta,bool Sideways);
 *    void W32FDTextEdit::OnSize(void);
 *
 * PARAMETERS:
 *    Bar [I] -- The scroll bar (SB_VERT or SB_HORZ)
 *    Code [I] -- What the user did (SB_xxx)
 *    Delta [I] -- How far the mouse wheel was moved
 *    Sideways [I] -- Scroll sideways
 *
 * FUNCTION:
 *    UpdateScrollBars() makes the scroll bars match the text.  The others
 *    handle the user scrolling / the window changing size.
 *
 * RETURNS:
 *    NONE
 *
 * NOTES:
 *    The scroll bars are always shown (they are disabled if they aren't
 *    needed) so the text area is always the same size in all the panes.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void W32FDTextEdit::UpdateScrollBars(void)
{
    SCROLLINFO Info;

    memset(&Info,0,sizeof(Info));
    Info.cbSize=sizeof(Info);
    Info.fMask=SIF_ALL|SIF_DISABLENOSCROLL;
    Info.nMax=TotalRows()-1;
    Info.nPage=PageRows();
    Info.nPos=TopRow;
    SetScrollInfo(Win,SB_VERT,&Info,TRUE);

    Info.nMax=WrapLines?0:MaxWidth+W32_Scale(EXTRA_SCROLL)-1;
    Info.nPage=TextWidth();
    Info.nPos=ScrollX;
    SetScrollInfo(Win,SB_HORZ,&Info,TRUE);
}

void W32FDTextEdit::OnScrollBar(int Bar,int Code)
{
    SCROLLINFO Info;
    int Pos;
    int Step;
    int Page;

    memset(&Info,0,sizeof(Info));
    Info.cbSize=sizeof(Info);
    Info.fMask=SIF_ALL;
    GetScrollInfo(Win,Bar,&Info);
    Pos=(Bar==SB_VERT)?TopRow:ScrollX;
    Step=(Bar==SB_VERT)?1:CharWidths[' ']*3;
    Page=(Bar==SB_VERT)?std::max(1,PageRows()-1):TextWidth()/2;
    switch(Code)
    {
        case SB_LINEUP:
            Pos-=Step;
        break;
        case SB_LINEDOWN:
            Pos+=Step;
        break;
        case SB_PAGEUP:
            Pos-=Page;
        break;
        case SB_PAGEDOWN:
            Pos+=Page;
        break;
        case SB_TOP:
            Pos=0;
        break;
        case SB_BOTTOM:
            Pos=Info.nMax;
        break;
        case SB_THUMBTRACK:
        case SB_THUMBPOSITION:
            Pos=Info.nTrackPos;
        break;
        default:
        return;
    }
    if(Bar==SB_VERT)
        SetTopRow(Pos);
    else
        SetScrollX(Pos);
}

void W32FDTextEdit::OnWheel(int Delta,bool Sideways)
{
    int WheelLines;
    int Move;

    if(Sideways)
    {
        SetScrollX(ScrollX+Delta*W32_Scale(WHEEL_SIDEWAYS)/WHEEL_DELTA);
        return;
    }
    WheelLines=W32_GetWheelLines();
    if(WheelLines<0)
        WheelLines=PageRows();
    /* Some wheels send lots of small moves */
    WheelLeft+=Delta*WheelLines;
    Move=WheelLeft/WHEEL_DELTA;
    WheelLeft-=Move*WHEEL_DELTA;
    SetTopRow(TopRow-Move);
}

void W32FDTextEdit::OnSize(void)
{
    int TopLine;

    if(WrapLines && TextWidth()!=WrapWidth)
    {
        TopLine=LineOfRow(TopRow);
        MeasureAll();
        SetTopRow(RowOfLine(TopLine));
    }
    UpdateScrollBars();
    SetTopRow(TopRow);
    SetScrollX(ScrollX);
    UpdateCaret();
    Redraw();
}

/*******************************************************************************
 * NAME:
 *    W32FDTextEdit::PosToPoint
 *
 * SYNOPSIS:
 *    void W32FDTextEdit::PosToPoint(struct W32FDPos Pos,int &Row,int &x);
 *    struct W32FDPos W32FDTextEdit::PointToPos(int Row,int x);
 *    struct W32FDPos W32FDTextEdit::MouseToPos(int x,int y);
 *
 * PARAMETERS:
 *    Pos [I] -- The position in the text
 *    Row [I/O] -- The row (from the start of the text)
 *    x [I/O] -- The x position from the start of the row.  For MouseToPos()
 *               this is from the left of the window.
 *    y [I] -- The y position from the top of the window
 *
 * FUNCTION:
 *    Converts between text positions and where they are.
 *
 * RETURNS:
 *    The closest text position.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void W32FDTextEdit::PosToPoint(struct W32FDPos Pos,int &Row,int &x)
{
    std::vector<int> Starts;
    std::vector<int> X;
    int r;

    GetLineLayout(Pos.Line,X,Starts);
    r=(int)(std::upper_bound(Starts.begin(),Starts.end(),Pos.Col)-
            Starts.begin())-1;
    Row=RowOfLine(Pos.Line)+r;
    x=X[Pos.Col]-X[Starts[r]];
}

struct W32FDPos W32FDTextEdit::PointToPos(int Row,int x)
{
    std::vector<int> Starts;
    std::vector<int> X;
    int Line;
    int Start;
    int End;
    int Col;
    int r;

    if(Row<0)
        return MakePos(0,0);
    if(Row>=TotalRows())
        return TextEnd();
    Line=LineOfRow(Row);
    GetLineLayout(Line,X,Starts);
    r=std::min(Row-RowOfLine(Line),(int)Starts.size()-1);
    Start=Starts[r];
    /* The end of a wrapped row is the start of the next one, so stop before
       it */
    End=(r+1<(int)Starts.size())?Starts[r+1]-1:(int)Lines[Line].size();
    x+=X[Start];
    Col=(int)(std::lower_bound(X.begin()+Start,X.begin()+End+1,x)-X.begin());
    if(Col>End)
        Col=End;
    /* Pick the closest side of the char */
    if(Col>Start && x-X[Col-1]<X[Col]-x)
        Col--;
    if(Col>0 && Col<(int)Lines[Line].size() &&
            IS_SURROGATE_PAIR(Lines[Line][Col-1],Lines[Line][Col]))
    {
        Col--;
    }
    return MakePos(Line,Col);
}

struct W32FDPos W32FDTextEdit::MouseToPos(int x,int y)
{
    int Row;

    /* Round down, even when the mouse is above the window */
    Row=(y>=0)?y/LineHeight:-1-(-1-y)/LineHeight;
    return PointToPos(TopRow+Row,x-GutterWidth()-W32_Scale(TEXT_MARGIN)+
            ScrollX);
}

/*******************************************************************************
 * NAME:
 *    W32FDTextEdit::ShowCursor
 *
 * SYNOPSIS:
 *    void W32FDTextEdit::ShowCursor(void);
 *    void W32FDTextEdit::UpdateCaret(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    ShowCursor() scrolls so the cursor can be seen (if we are inside
 *    BeginEdit() then this waits until the edit is finished).  UpdateCaret()
 *    moves the flashing line to where the cursor is.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void W32FDTextEdit::ShowCursor(void)
{
    int Width;
    int Row;
    int x;

    /* Replace all does this for every match, and only the last one matters */
    if(EditDepth>0)
    {
        ShowCursorLater=true;
        return;
    }

    PosToPoint(Cursor,Row,x);
    if(Row<TopRow)
        SetTopRow(Row);
    else if(Row>=TopRow+PageRows())
        SetTopRow(Row-PageRows()+1);

    Width=TextWidth();
    if(x<ScrollX)
        SetScrollX(x-Width/4);
    else if(x>ScrollX+Width-W32_Scale(2))
        SetScrollX(x-Width+Width/4);
    UpdateCaret();
}

void W32FDTextEdit::UpdateCaret(void)
{
    int Row;
    int x;

    if(GetFocus()!=Win)
        return;
    PosToPoint(Cursor,Row,x);
    x-=ScrollX;
    /* Move it off the window if it's behind the line numbers */
    if(x<-W32_Scale(TEXT_MARGIN))
        x=-10000;
    SetCaretPos(x+GutterWidth()+W32_Scale(TEXT_MARGIN),
            (Row-TopRow)*LineHeight);
}

/*******************************************************************************
 * NAME:
 *    W32FDTextEdit::MoveTo
 *
 * SYNOPSIS:
 *    void W32FDTextEdit::MoveTo(struct W32FDPos Pos,bool Extend);
 *    void W32FDTextEdit::MoveRows(int Count,bool Extend);
 *
 * PARAMETERS:
 *    Pos [I] -- The new position
 *    Count [I] -- How many rows to move down (negative to go up)
 *    Extend [I] -- Extend the selection
 *
 * FUNCTION:
 *    Moves the cursor because of something the user did.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    W32FDTextEdit::Select()
 ******************************************************************************/
void W32FDTextEdit::MoveTo(struct W32FDPos Pos,bool Extend)
{
    Select(Extend?Anchor:Pos,Pos);
}

void W32FDTextEdit::MoveRows(int Count,bool Extend)
{
    int Goal;
    int Row;
    int x;

    PosToPoint(Cursor,Row,x);
    Goal=(GoalX>=0)?GoalX:x;
    Row+=Count;
    /* A page up / down also moves the text */
    if(Count<-1 || Count>1)
        SetTopRow(TopRow+Count);
    if(Row<0)
        Row=0;
    if(Row>=TotalRows())
        Row=TotalRows()-1;
    MoveTo(PointToPos(Row,Goal),Extend);
    GoalX=Goal;
}

/*******************************************************************************
 * NAME:
 *    W32FDTextEdit::NextChar
 *
 * SYNOPSIS:
 *    struct W32FDPos W32FDTextEdit::NextChar(struct W32FDPos Pos);
 *    struct W32FDPos W32FDTextEdit::PrevChar(struct W32FDPos Pos);
 *    struct W32FDPos W32FDTextEdit::NextWord(struct W32FDPos Pos);
 *    struct W32FDPos W32FDTextEdit::PrevWord(struct W32FDPos Pos);
 *    struct W32FDPos W32FDTextEdit::RowEdge(struct W32FDPos Pos,bool End);
 *
 * PARAMETERS:
 *    Pos [I] -- Where to start
 *    End [I] -- Get the end of the row instead of the start
 *
 * FUNCTION:
 *    Finds the next / previous char or word, or the start / end of the row a
 *    position is on.  Chars and words carry on to the next / previous line.
 *
 * RETURNS:
 *    The new position (the same one if there is nowhere to go).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
struct W32FDPos W32FDTextEdit::NextChar(struct W32FDPos Pos)
{
    const std::wstring &Text=Lines[Pos.Line];

    if(Pos.Col>=(int)Text.size())
    {
        if(Pos.Line+1<(int)Lines.size())
            return MakePos(Pos.Line+1,0);
        return Pos;
    }
    if(Pos.Col+1<(int)Text.size() &&
            IS_SURROGATE_PAIR(Text[Pos.Col],Text[Pos.Col+1]))
    {
        Pos.Col++;
    }
    Pos.Col++;
    return Pos;
}

struct W32FDPos W32FDTextEdit::PrevChar(struct W32FDPos Pos)
{
    const std::wstring &Text=Lines[Pos.Line];

    if(Pos.Col<=0)
    {
        if(Pos.Line>0)
            return MakePos(Pos.Line-1,(int)Lines[Pos.Line-1].size());
        return Pos;
    }
    if(Pos.Col>1 && IS_SURROGATE_PAIR(Text[Pos.Col-2],Text[Pos.Col-1]))
        Pos.Col--;
    Pos.Col--;
    return Pos;
}

struct W32FDPos W32FDTextEdit::NextWord(struct W32FDPos Pos)
{
    const std::wstring &Text=Lines[Pos.Line];
    e_CharKindType Kind;

    if(Pos.Col>=(int)Text.size())
        return NextChar(Pos);
    Kind=CharKind(Text[Pos.Col]);
    while(Pos.Col<(int)Text.size() && Kind!=e_CharKind_Space &&
            CharKind(Text[Pos.Col])==Kind)
    {
        Pos.Col++;
    }
    while(Pos.Col<(int)Text.size() &&
            CharKind(Text[Pos.Col])==e_CharKind_Space)
    {
        Pos.Col++;
    }
    return Pos;
}

struct W32FDPos W32FDTextEdit::PrevWord(struct W32FDPos Pos)
{
    const std::wstring &Text=Lines[Pos.Line];
    e_CharKindType Kind;

    if(Pos.Col<=0)
        return PrevChar(Pos);
    while(Pos.Col>0 && CharKind(Text[Pos.Col-1])==e_CharKind_Space)
        Pos.Col--;
    if(Pos.Col==0)
        return Pos;
    Kind=CharKind(Text[Pos.Col-1]);
    while(Pos.Col>0 && CharKind(Text[Pos.Col-1])==Kind)
        Pos.Col--;
    return Pos;
}

struct W32FDPos W32FDTextEdit::RowEdge(struct W32FDPos Pos,bool End)
{
    int Row;
    int x;

    PosToPoint(Pos,Row,x);
    return PointToPos(Row,End?INT_MAX/2:0);
}

/*******************************************************************************
 * NAME:
 *    W32FDTextEdit::OnKey
 *
 * SYNOPSIS:
 *    bool W32FDTextEdit::OnKey(int Key);
 *    void W32FDTextEdit::OnChar(wchar_t Char);
 *
 * PARAMETERS:
 *    Key [I] -- The virtual key that was pressed
 *    Char [I] -- The character that was typed
 *
 * FUNCTION:
 *    Handles the keyboard.  The keyboard shortcuts (like Ctrl+C) have already
 *    been handled by the main window, but there are some old ones here that
 *    aren't in the menus.
 *
 * RETURNS:
 *    true -- The key was handled
 *    false -- Let Windows handle the key
 *
 * SEE ALSO:
 *    W32_MainWindow.h/W32MW_HandleKey()
 ******************************************************************************/
bool W32FDTextEdit::OnKey(int Key)
{
    struct W32FDPos Start;
    struct W32FDPos End;
    bool Shift;
    bool Ctrl;
    bool Alt;

    Shift=GetKeyState(VK_SHIFT)<0;
    Ctrl=GetKeyState(VK_CONTROL)<0;
    Alt=GetKeyState(VK_MENU)<0;
    if(Alt)
    {
        if(Key!=VK_BACK || Ctrl)
            return false;
        if(Shift)
            Redo();
        else
            Undo();
        return true;
    }

    GetSelection(Start,End);
    switch(Key)
    {
        case VK_LEFT:
            if(Ctrl)
                MoveTo(PrevWord(Cursor),Shift);
            else if(HaveSelection() && !Shift)
                MoveTo(Start,false);
            else
                MoveTo(PrevChar(Cursor),Shift);
        break;
        case VK_RIGHT:
            if(Ctrl)
                MoveTo(NextWord(Cursor),Shift);
            else if(HaveSelection() && !Shift)
                MoveTo(End,false);
            else
                MoveTo(NextChar(Cursor),Shift);
        break;
        case VK_UP:
            if(Ctrl)
                SetTopRow(TopRow-1);
            else
                MoveRows(-1,Shift);
        break;
        case VK_DOWN:
            if(Ctrl)
                SetTopRow(TopRow+1);
            else
                MoveRows(1,Shift);
        break;
        case VK_PRIOR:
            MoveRows(-std::max(1,PageRows()-1),Shift);
        break;
        case VK_NEXT:
            MoveRows(std::max(1,PageRows()-1),Shift);
        break;
        case VK_HOME:
            MoveTo(Ctrl?MakePos(0,0):RowEdge(Cursor,false),Shift);
        break;
        case VK_END:
            MoveTo(Ctrl?TextEnd():RowEdge(Cursor,true),Shift);
        break;
        case VK_BACK:
            if(HaveSelection())
                DeleteRange(Start,End);
            else
                DeleteRange(Ctrl?PrevWord(Cursor):PrevChar(Cursor),Cursor);
        break;
        case VK_DELETE:
            if(Shift)
                Cut();
            else if(HaveSelection())
                DeleteRange(Start,End);
            else
                DeleteRange(Cursor,Ctrl?NextWord(Cursor):NextChar(Cursor));
        break;
        case VK_INSERT:
            if(Ctrl)
                Copy();
            else if(Shift)
                Paste();
        break;
        case VK_RETURN:
            TypeText(L"\n",false);
        break;
        case VK_TAB:
            if(Ctrl)
                return false;
            InsertTab();
        break;
        case 'Y':
            if(!Ctrl)
                return false;
            Redo();
        break;
        default:
        return false;
    }
    return true;
}

void W32FDTextEdit::OnChar(wchar_t Char)
{
    std::wstring Text;

    /* The control chars (tab, enter, etc) are handled by OnKey() */
    if(Char<32 || Char==127)
        return;
    if(IS_HIGH_SURROGATE(Char))
    {
        /* The other half is in the next message */
        HighSurrogate=Char;
        return;
    }
    if(IS_LOW_SURROGATE(Char))
    {
        if(HighSurrogate==0)
            return;
        Text+=HighSurrogate;
    }
    HighSurrogate=0;
    Text+=Char;
    TypeText(Text,true);
}

/*******************************************************************************
 * NAME:
 *    W32FDTextEdit::TypeText
 *
 * SYNOPSIS:
 *    void W32FDTextEdit::TypeText(const std::wstring &Text,bool Merge);
 *    void W32FDTextEdit::DeleteRange(struct W32FDPos From,
 *          struct W32FDPos To);
 *    void W32FDTextEdit::InsertTab(void);
 *
 * PARAMETERS:
 *    Text [I] -- What was typed
 *    Merge [I] -- Undo this together with what was typed before it
 *    From [I] -- The start of the text to delete
 *    To [I] -- The end of the text to delete
 *
 * FUNCTION:
 *    Changes the text because of a key the user pressed.  These do nothing if
 *    the pane is read only.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    W32FDTextEdit::Replace()
 ******************************************************************************/
void W32FDTextEdit::TypeText(const std::wstring &Text,bool Merge)
{
    struct W32FDEdit *Last;

    if(ReadOnly)
        return;

    Last=NULL;
    if(Merge && !HaveSelection() && UndoPos>0 && UndoPos==Edits.size() &&
            !(SavedPos==(long)UndoPos))
    {
        Last=&Edits.back();
        if(Last->Kind!=e_W32FDEditKind_Typing ||
                !(PosAfter(Last->Start,Last->Inserted)==Cursor))
        {
            Last=NULL;
        }
    }

    if(Last!=NULL)
    {
        BeginEdit();
        Last->Inserted+=Text;
        ReplaceRaw(Cursor,Cursor,Text);
        EndEdit();
        GoalX=-1;
        ShowCursor();
        return;
    }
    ReplaceSelection(Text);
    if(Merge && UndoPos>0)
        Edits[UndoPos-1].Kind=e_W32FDEditKind_Typing;
}

void W32FDTextEdit::DeleteRange(struct W32FDPos From,struct W32FDPos To)
{
    struct W32FDEdit *Last;
    std::wstring Text;
    bool CanMerge;

    if(ReadOnly || From==To)
        return;

    CanMerge=!HaveSelection();
    if(CanMerge && UndoPos>0 && UndoPos==Edits.size() &&
            !(SavedPos==(long)UndoPos) &&
            Edits.back().Kind==e_W32FDEditKind_Deleting)
    {
        Last=&Edits.back();
        Text=GetText(From,To);
        if(To==Last->Start || From==Last->Start)
        {
            /* Backspace goes before what was deleted, delete goes after */
            if(To==Last->Start)
            {
                Last->Removed.insert(0,Text);
                Last->Start=From;
            }
            else
            {
                Last->Removed+=Text;
            }
            BeginEdit();
            ReplaceRaw(From,To,L"");
            EndEdit();
            GoalX=-1;
            ShowCursor();
            return;
        }
    }

    Replace(From,To,L"");
    if(CanMerge)
        Edits[UndoPos-1].Kind=e_W32FDEditKind_Deleting;
    GoalX=-1;
    ShowCursor();
}

void W32FDTextEdit::InsertTab(void)
{
    struct W32FDPos Start;
    struct W32FDPos End;

    if(!InsertSpaces)
    {
        TypeText(L"\t",true);
        return;
    }
    GetSelection(Start,End);
    TypeText(std::wstring(IndentWidth-Start.Col%IndentWidth,L' '),true);
}

/*******************************************************************************
 * NAME:
 *    W32FDTextEdit::MouseDown
 *
 * SYNOPSIS:
 *    void W32FDTextEdit::MouseDown(int x,int y,bool Extend);
 *    void W32FDTextEdit::MouseDrag(void);
 *    void W32FDTextEdit::SelectWord(struct W32FDPos Pos);
 *
 * PARAMETERS:
 *    x [I] -- The x position in the window
 *    y [I] -- The y position in the window
 *    Extend [I] -- Extend the selection
 *    Pos [I] -- A position in the word
 *
 * FUNCTION:
 *    Handles the mouse.  Clicking moves the cursor, dragging selects (and
 *    scrolls if the mouse goes outside the window), double clicking selects a
 *    word, and triple clicking selects the line.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void W32FDTextEdit::MouseDown(int x,int y,bool Extend)
{
    struct W32FDPos Pos;

    SetFocus(Win);
    Pos=MouseToPos(x,y);
    if(LastDoubleClick!=0 &&
            GetTickCount()-LastDoubleClick<GetDoubleClickTime())
    {
        LastDoubleClick=0;
        Select(MakePos(Pos.Line,0),Pos.Line+1<(int)Lines.size()?
                MakePos(Pos.Line+1,0):TextEnd());
        return;
    }
    LastDoubleClick=0;
    MoveTo(Pos,Extend);
    Selecting=true;
    SetCapture(Win);
    SetTimer(Win,SELECT_TIMER,SELECT_TIMER_MS,NULL);
}

void W32FDTextEdit::MouseDrag(void)
{
    struct W32FDPos Pos;
    POINT Mouse;

    if(!Selecting)
        return;
    GetCursorPos(&Mouse);
    ScreenToClient(Win,&Mouse);
    Pos=MouseToPos(Mouse.x,Mouse.y);
    /* Moving the cursor off the screen scrolls to it */
    if(!(Pos==Cursor))
        MoveTo(Pos,true);
}

void W32FDTextEdit::SelectWord(struct W32FDPos Pos)
{
    const std::wstring &Text=Lines[Pos.Line];
    e_CharKindType Kind;
    int Start;
    int End;

    if(Text.empty())
        return;
    Start=std::min(Pos.Col,(int)Text.size()-1);
    Kind=CharKind(Text[Start]);
    End=Start;
    while(Start>0 && CharKind(Text[Start-1])==Kind)
        Start--;
    while(End<(int)Text.size() && CharKind(Text[End])==Kind)
        End++;
    Select(MakePos(Pos.Line,Start),MakePos(Pos.Line,End));
}

/*******************************************************************************
 * NAME:
 *    W32FDTextEdit::ShowContextMenu
 *
 * SYNOPSIS:
 *    void W32FDTextEdit::ShowContextMenu(LPARAM Pos);
 *
 * PARAMETERS:
 *    Pos [I] -- The lParam from the WM_CONTEXTMENU message
 *
 * FUNCTION:
 *    Shows the standard edit menu plus the comparison commands.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    W32FDTextEdit::SetContextCmds()
 ******************************************************************************/
void W32FDTextEdit::ShowContextMenu(LPARAM Pos)
{
    static const e_CmdType EditCmds[]=
    {
        e_Cmd_Undo,e_Cmd_Redo,e_CmdMAX,e_Cmd_Cut,e_Cmd_Copy,e_Cmd_Paste,
        e_CmdMAX,e_Cmd_SelectAll,e_CmdMAX,
    };
    std::vector<e_CmdType> Cmds;

    SetFocus(Win);
    Cmds.assign(EditCmds,EditCmds+sizeof(EditCmds)/sizeof(EditCmds[0]));
    Cmds.insert(Cmds.end(),ContextCmds.begin(),ContextCmds.end());
    MainWin->RunContextMenu(Win,Pos,Cmds.data(),(int)Cmds.size());
}

/*******************************************************************************
 * NAME:
 *    W32FDTextEdit::Paint
 *
 * SYNOPSIS:
 *    void W32FDTextEdit::Paint(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Draws the editor.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    W32FDTextEdit::PaintBackground(), W32FDTextEdit::PaintRow(),
 *    W32FDTextEdit::PaintGutter()
 ******************************************************************************/
void W32FDTextEdit::Paint(void)
{
    W32PaintBuffer Paint(Win);
    std::vector<int> Starts;
    std::vector<int> X;
    HGDIOBJ OldFont;
    size_t r;
    int Line;
    int Row;
    int LastRow;
    int EndCol;

    OldFont=SelectObject(Paint.DC,Font);
    SetBkMode(Paint.DC,TRANSPARENT);
    PaintBackground(Paint.DC,Paint.Client);

    LastRow=TopRow+Paint.Client.bottom/LineHeight+1;
    for(Line=LineOfRow(TopRow);Line<(int)Lines.size();Line++)
    {
        Row=RowOfLine(Line);
        if(Row>LastRow)
            break;
        MeasureLine(Paint.DC,Lines[Line],X);
        WrapLine(Lines[Line],X,Starts);
        for(r=0;r<Starts.size() && Row+(int)r<=LastRow;r++)
        {
            if(Row+(int)r<TopRow)
                continue;
            EndCol=(r+1<Starts.size())?Starts[r+1]:(int)Lines[Line].size();
            PaintRow(Paint.DC,Line,Starts[r],EndCol,X,
                    (Row+(int)r-TopRow)*LineHeight,r+1==Starts.size());
        }
    }
    PaintGutter(Paint.DC,Paint.Client);
    SelectObject(Paint.DC,OldFont);
}

/*******************************************************************************
 * NAME:
 *    W32FDTextEdit::PaintBackground
 *
 * SYNOPSIS:
 *    void W32FDTextEdit::PaintBackground(HDC DC,const RECT &Client);
 *    COLORREF W32FDTextEdit::LineColor(int Line);
 *
 * PARAMETERS:
 *    DC [I] -- Where to draw
 *    Client [I] -- The size of the window
 *    Line [I] -- The line
 *
 * FUNCTION:
 *    PaintBackground() draws everything that is behind the text: the chunks,
 *    the line the cursor is on, and the sync points.  LineColor() gets the
 *    colour of the chunk a line is in.
 *
 * RETURNS:
 *    The colour (LineColor()).
 *
 * SEE ALSO:
 *    W32FDTextEdit::Paint()
 ******************************************************************************/
void W32FDTextEdit::PaintBackground(HDC DC,const RECT &Client)
{
    COLORREF Color;
    HGDIOBJ OldPen;
    HPEN Pen;
    size_t r;
    int y0;
    int y1;

    W32_FillRect(DC,0,0,Client.right,Client.bottom,
            GetSysColor(COLOR_WINDOW));

    for(r=0;r<Highlights.size();r++)
    {
        const struct UIFDVLineHighlight &HL=Highlights[r];
        /* Clip these because Windows only draws 27 bit positions */
        y0=(int)std::max(-10.0,std::min(LineTopY(HL.StartLine),
                Client.bottom+10.0));
        y1=(int)std::max(-10.0,std::min(LineTopY(HL.EndLine),
                Client.bottom+10.0));
        if((y0<0 && y1<0) || y0>Client.bottom)
            continue;
        if(HL.StartLine!=HL.EndLine)
        {
            W32_FillRect(DC,0,y0,Client.right,y1,
                    W32Color_ChunkFill(HL.Tag,HL.Current));
        }
        else
        {
            /* A gap is 2 lines thick */
            y1=y0+1;
        }
        Color=W32Color_ChunkLine(HL.Tag);
        W32_FillRect(DC,0,y0,Client.right,y0+1,Color);
        W32_FillRect(DC,0,y1,Client.right,y1+1,Color);
    }

    if(HighlightCurrentLine)
    {
        y0=(int)std::max(-10.0,std::min(LineTopY(Cursor.Line),
                Client.bottom+10.0));
        y1=(int)std::max(-10.0,std::min(LineTopY(Cursor.Line+1),
                Client.bottom+10.0));
        W32_FillRect(DC,0,y0,Client.right,y1,
                W32Color_CurrentLine(LineColor(Cursor.Line)));
    }

    Pen=CreatePen(PS_DASH,1,W32COLOR_SYNCPOINT);
    OldPen=SelectObject(DC,Pen);
    for(r=0;r<SyncLines.size();r++)
    {
        y0=(int)std::max(-10.0,std::min(LineTopY(SyncLines[r]),
                Client.bottom+10.0));
        MoveToEx(DC,0,y0,NULL);
        LineTo(DC,Client.right,y0);
    }
    SelectObject(DC,OldPen);
    DeleteObject(Pen);
}

COLORREF W32FDTextEdit::LineColor(int Line)
{
    size_t r;

    for(r=0;r<Highlights.size();r++)
    {
        if(Line>=Highlights[r].StartLine && Line<Highlights[r].EndLine)
        {
            return W32Color_ChunkFill(Highlights[r].Tag,
                    Highlights[r].Current);
        }
    }
    return GetSysColor(COLOR_WINDOW);
}

/*******************************************************************************
 * NAME:
 *    MarkRanges
 *
 * SYNOPSIS:
 *    static void MarkRanges(const std::vector<struct W32FDColRange> &Ranges,
 *          int Line,int From,int To,unsigned char Attr,
 *          std::vector<unsigned char> &Attrs);
 *
 * PARAMETERS:
 *    Ranges [I] -- The ranges (sorted by line)
 *    Line [I] -- The line that is being drawn
 *    From [I] -- The first char being drawn
 *    To [I] -- One past the last char being drawn
 *    Attr [I] -- The bit to set (ATTR_xxx)
 *    Attrs [I/O] -- The attributes for each char, starting at 'From'
 *
 * FUNCTION:
 *    Marks the chars that are in any of the ranges.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    W32FDTextEdit::PaintRow()
 ******************************************************************************/
static void MarkRanges(const std::vector<struct W32FDColRange> &Ranges,
        int Line,int From,int To,unsigned char Attr,
        std::vector<unsigned char> &Attrs)
{
    std::vector<struct W32FDColRange>::const_iterator i;
    struct W32FDColRange Find;
    int c;

    Find.Line=Line;
    Find.Start=0;
    Find.End=0;
    i=std::lower_bound(Ranges.begin(),Ranges.end(),Find,RangeLineLess);
    for(;i!=Ranges.end() && i->Line==Line;++i)
        for(c=std::max(i->Start,From);c<std::min(i->End,To);c++)
            Attrs[c-From]|=Attr;
}

/*******************************************************************************
 * NAME:
 *    W32FDTextEdit::PaintRow
 *
 * SYNOPSIS:
 *    void W32FDTextEdit::PaintRow(HDC DC,int Line,int StartCol,int EndCol,
 *          const std::vector<int> &X,int y,bool LastRow);
 *
 * PARAMETERS:
 *    DC [I] -- Where to draw
 *    Line [I] -- The line
 *    StartCol [I] -- The first char on this row
 *    EndCol [I] -- One past the last char on this row
 *    X [I] -- Where each char in the line goes (see MeasureLine())
 *    y [I] -- The y position to draw at
 *    LastRow [I] -- This is the last row of the line
 *
 * FUNCTION:
 *    Draws the text for a row and the highlights right behind it (the inline
 *    differences and the selection).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    W32FDTextEdit::PaintText()
 ******************************************************************************/
void W32FDTextEdit::PaintRow(HDC DC,int Line,int StartCol,int EndCol,
        const std::vector<int> &X,int y,bool LastRow)
{
    const std::wstring &Text=Lines[Line];
    std::vector<unsigned char> Attrs;
    struct W32FDPos SelStart;
    struct W32FDPos SelEnd;
    COLORREF SelBack;
    COLORREF SelText;
    COLORREF Color;
    wchar_t Marker;
    RECT Client;
    int OffsetX;
    int From;
    int To;
    int c;
    int e;

    /* Only do the chars that can be seen (some files have huge lines) */
    GetClientRect(Win,&Client);
    OffsetX=GutterWidth()+W32_Scale(TEXT_MARGIN)-ScrollX-X[StartCol];
    From=(int)(std::upper_bound(X.begin()+StartCol,X.begin()+EndCol+1,
            GutterWidth()-OffsetX)-X.begin())-1;
    From=std::max(From,StartCol);
    To=(int)(std::lower_bound(X.begin()+From,X.begin()+EndCol+1,
            Client.right-OffsetX)-X.begin());
    To=std::min(To,EndCol);

    GetSelection(SelStart,SelEnd);
    SelBack=GetSysColor(COLOR_HIGHLIGHT);
    SelText=GetSysColor(COLOR_HIGHLIGHTTEXT);
    if(GetFocus()!=Win)
    {
        SelBack=W32_Blend(GetSysColor(COLOR_WINDOW),SelBack,110);
        SelText=GetSysColor(COLOR_WINDOWTEXT);
    }

    Attrs.assign(To-From,0);
    MarkRanges(InlineRanges,Line,From,To,ATTR_INLINE,Attrs);
    MarkRanges(DimRanges,Line,From,To,ATTR_DIM,Attrs);
    if(HaveSelection() && Line>=SelStart.Line && Line<=SelEnd.Line)
    {
        c=(Line==SelStart.Line)?std::max(From,SelStart.Col):From;
        e=(Line==SelEnd.Line)?std::min(To,SelEnd.Col):To;
        for(;c<e;c++)
            Attrs[c-From]|=ATTR_SELECTED;
        /* Show that the line break is selected too */
        if(LastRow && Line<SelEnd.Line)
        {
            W32_FillRect(DC,OffsetX+X[EndCol],y,OffsetX+X[EndCol]+
                    CharWidths[' '],y+LineHeight,SelBack);
        }
    }

    /* Draw each group of chars that look the same */
    for(c=From;c<To;c=e)
    {
        for(e=c+1;e<To && Attrs[e-From]==Attrs[c-From];e++)
        {
        }
        if(Attrs[c-From]&ATTR_SELECTED)
        {
            W32_FillRect(DC,OffsetX+X[c],y,OffsetX+X[e],y+LineHeight,
                    SelBack);
        }
        else if(Attrs[c-From]&ATTR_INLINE)
        {
            W32_FillRect(DC,OffsetX+X[c],y,OffsetX+X[e],y+LineHeight,
                    W32COLOR_INLINE);
        }
    }
    for(c=From;c<To;c=e)
    {
        for(e=c+1;e<To && Attrs[e-From]==Attrs[c-From];e++)
        {
        }
        Color=GetSysColor(COLOR_WINDOWTEXT);
        if(Attrs[c-From]&ATTR_SELECTED)
            Color=SelText;
        else if(Attrs[c-From]&ATTR_DIM)
            Color=W32COLOR_DIMMED;
        PaintText(DC,Text,c,e,X,OffsetX,y,Color);
    }

    if(ShowWhitespace)
    {
        SetTextColor(DC,W32COLOR_DIMMED);
        for(c=From;c<To;c++)
        {
            if(Text[c]!=L' ' && Text[c]!=L'\t')
                continue;
            Marker=(Text[c]==L' ')?CHAR_SHOW_SPACE:CHAR_SHOW_TAB;
            ExtTextOutW(DC,OffsetX+X[c],y,0,NULL,&Marker,1,NULL);
        }
    }
}

/*******************************************************************************
 * NAME:
 *    W32FDTextEdit::PaintText
 *
 * SYNOPSIS:
 *    void W32FDTextEdit::PaintText(HDC DC,const std::wstring &Text,int From,
 *          int To,const std::vector<int> &X,int OffsetX,int y,
 *          COLORREF Color);
 *
 * PARAMETERS:
 *    DC [I] -- Where to draw
 *    Text [I] -- The text of the line
 *    From [I] -- The first char to draw
 *    To [I] -- One past the last char to draw
 *    X [I] -- Where each char in the line goes (see MeasureLine())
 *    OffsetX [I] -- What to add to 'X' to get the position in the window
 *    y [I] -- The y position to draw at
 *    Color [I] -- The colour of the text
 *
 * FUNCTION:
 *    Draws part of a line in one colour.
 *
 * RETURNS:
 *    NONE
 *
 * NOTES:
 *    The chars that aren't ASCII can join together (like Arabic).  So they have
 *    to be drawn in the same groups that MeasureLine() measured them in, even
 *    if we only want part of the group.
 *
 * SEE ALSO:
 *    W32FDTextEdit::MeasureLine()
 ******************************************************************************/
void W32FDTextEdit::PaintText(HDC DC,const std::wstring &Text,int From,int To,
        const std::vector<int> &X,int OffsetX,int y,COLORREF Color)
{
    std::vector<int> Spacing;
    RECT Clip;
    int Start;
    int End;
    int Next;
    int c;

    SetTextColor(DC,Color);
    c=From;
    while(c<To)
    {
        if(Text[c]==L'\t')
        {
            c++;
            continue;
        }
        if(Text[c]<128)
        {
            Next=c;
            Spacing.clear();
            while(Next<To && Text[Next]<128 && Text[Next]!=L'\t' &&
                    Next-c<MAX_RUN)
            {
                Spacing.push_back(X[Next+1]-X[Next]);
                Next++;
            }
            ExtTextOutW(DC,OffsetX+X[c],y,0,NULL,&Text[c],Next-c,
                    Spacing.data());
            c=Next;
            continue;
        }

        Start=c;
        while(Start>0 && Text[Start-1]>=128)
            Start--;
        Start+=(c-Start)/MAX_RUN*MAX_RUN;
        End=Start;
        while(End<(int)Text.size() && Text[End]>=128 && End-Start<MAX_RUN)
            End++;
        Next=std::min(End,To);
        SetRect(&Clip,OffsetX+X[c],y,OffsetX+X[Next],y+LineHeight);
        ExtTextOutW(DC,OffsetX+X[Start],y,ETO_CLIPPED,&Clip,&Text[Start],
                End-Start,NULL);
        c=Next;
    }
}

/*******************************************************************************
 * NAME:
 *    W32FDTextEdit::PaintGutter
 *
 * SYNOPSIS:
 *    void W32FDTextEdit::PaintGutter(HDC DC,const RECT &Client);
 *
 * PARAMETERS:
 *    DC [I] -- Where to draw
 *    Client [I] -- The size of the window
 *
 * FUNCTION:
 *    Draws the line numbers.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    W32FDTextEdit::Paint()
 ******************************************************************************/
void W32FDTextEdit::PaintGutter(HDC DC,const RECT &Client)
{
    std::wstring Number;
    COLORREF Back;
    COLORREF Fore;
    RECT Rect;
    int Width;
    int Line;
    int y;

    Width=GutterWidth();
    if(Width==0)
        return;
    Fore=GetSysColor(COLOR_WINDOWTEXT);
    Back=W32_Blend(GetSysColor(COLOR_WINDOW),Fore,14);
    W32_FillRect(DC,0,0,Width,Client.bottom,Back);
    for(Line=LineOfRow(TopRow);Line<(int)Lines.size();Line++)
    {
        y=(int)LineTopY(Line);
        if(y>Client.bottom)
            break;
        SetTextColor(DC,Line==Cursor.Line?Fore:W32_Blend(Back,Fore,128));
        Number=std::to_wstring(Line+1);
        SetRect(&Rect,0,y,Width-W32_Scale(GUTTER_PADDING),y+LineHeight);
        DrawTextW(DC,Number.c_str(),(int)Number.size(),&Rect,
                DT_RIGHT|DT_TOP|DT_SINGLELINE|DT_NOPREFIX);
    }
}

/*******************************************************************************
 * NAME:
 *    W32FDTextEdit::WindowProc
 *
 * SYNOPSIS:
 *    static LRESULT CALLBACK W32FDTextEdit::WindowProc(HWND Win,UINT Msg,
 *          WPARAM wParam,LPARAM lParam);
 *    LRESULT W32FDTextEdit::HandleMessage(UINT Msg,WPARAM wParam,
 *          LPARAM lParam);
 *
 * PARAMETERS:
 *    Win [I] -- The window
 *    Msg [I] -- The message
 *    wParam [I] -- The first message argument
 *    lParam [I] -- The second message argument
 *
 * FUNCTION:
 *    Handles the messages for the editor.
 *
 * RETURNS:
 *    Depends on the message.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
LRESULT CALLBACK W32FDTextEdit::WindowProc(HWND Win,UINT Msg,WPARAM wParam,
        LPARAM lParam)
{
    W32FDTextEdit *This;

    This=(W32FDTextEdit *)W32_GetWindowObject(Win,Msg,lParam);
    if(This==NULL || This->Win==NULL)
        return DefWindowProcW(Win,Msg,wParam,lParam);
    if(Msg==WM_NCDESTROY)
    {
        This->Win=NULL;
        return DefWindowProcW(Win,Msg,wParam,lParam);
    }
    return This->HandleMessage(Msg,wParam,lParam);
}

LRESULT W32FDTextEdit::HandleMessage(UINT Msg,WPARAM wParam,LPARAM lParam)
{
    std::vector<std::string> Files;
    COMPOSITIONFORM Form;
    HIMC Imm;

    switch(Msg)
    {
        case WM_PAINT:
            Paint();
        return 0;
        case WM_ERASEBKGND:
        return 1;
        case WM_SIZE:
            OnSize();
        return 0;
        case WM_GETDLGCODE:
        return DLGC_WANTALLKEYS|DLGC_WANTARROWS|DLGC_WANTCHARS|DLGC_WANTTAB;
        case WM_SETFOCUS:
            CreateCaret(Win,NULL,W32_Scale(1),LineHeight);
            UpdateCaret();
            ::ShowCaret(Win);
            Redraw();
            Owner->EditGotFocus(Pane);
        return 0;
        case WM_KILLFOCUS:
            DestroyCaret();
            Redraw();
        return 0;
        case WM_KEYDOWN:
        case WM_SYSKEYDOWN:
            if(OnKey((int)wParam))
                return 0;
        break;
        case WM_CHAR:
            OnChar((wchar_t)wParam);
        return 0;
        case WM_IME_STARTCOMPOSITION:
            /* Put the IME's window where the text will go */
            Imm=ImmGetContext(Win);
            if(Imm!=NULL)
            {
                memset(&Form,0,sizeof(Form));
                Form.dwStyle=CFS_POINT;
                GetCaretPos(&Form.ptCurrentPos);
                ImmSetCompositionWindow(Imm,&Form);
                ImmReleaseContext(Win,Imm);
            }
        break;
        case WM_VSCROLL:
            OnScrollBar(SB_VERT,LOWORD(wParam));
        return 0;
        case WM_HSCROLL:
            OnScrollBar(SB_HORZ,LOWORD(wParam));
        return 0;
        case WM_MOUSEWHEEL:
            if(GET_KEYSTATE_WPARAM(wParam)&MK_SHIFT)
                OnWheel(-GET_WHEEL_DELTA_WPARAM(wParam),true);
            else
                OnWheel(GET_WHEEL_DELTA_WPARAM(wParam),false);
        return 0;
        case WM_MOUSEHWHEEL:
            OnWheel(GET_WHEEL_DELTA_WPARAM(wParam),true);
        return 0;
        case WM_LBUTTONDOWN:
            MouseDown(GET_X_LPARAM(lParam),GET_Y_LPARAM(lParam),
                    (wParam&MK_SHIFT)!=0);
        return 0;
        case WM_LBUTTONDBLCLK:
            SelectWord(MouseToPos(GET_X_LPARAM(lParam),
                    GET_Y_LPARAM(lParam)));
            LastDoubleClick=GetTickCount();
        return 0;
        case WM_MOUSEMOVE:
        case WM_TIMER:
            MouseDrag();
        return 0;
        case WM_LBUTTONUP:
            if(Selecting)
                ReleaseCapture();
        return 0;
        case WM_CAPTURECHANGED:
            Selecting=false;
            KillTimer(Win,SELECT_TIMER);
        return 0;
        case WM_CONTEXTMENU:
            ShowContextMenu(lParam);
        return 0;
        case WM_DROPFILES:
            Files=W32MW_GetDroppedFiles((HDROP)wParam);
            if(!Files.empty())
                Owner->EditFileDropped(Pane,Files[0]);
        return 0;
        case WM_SYSCOLORCHANGE:
            Redraw();
        return 0;
        default:
        break;
    }
    return DefWindowProcW(Win,Msg,wParam,lParam);
}
