/*******************************************************************************
 * FILENAME:
 *    QT_FDTextEdit.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the text editor used in each pane of the Qt file
 *    comparison view.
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
#include "UI/QT/QT_FDTextEdit.h"
#include "UI/QT/QT_Colors.h"
#include <QMenu>
#include <QMimeData>
#include <QPainter>
#include <QScrollBar>
#include <QTextBlock>
#include <QUrl>

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/
/* The widget the line numbers are drawn in */
class QTFDLineArea : public QWidget
{
    public:
        QTFDLineArea(QTFDTextEdit *Editor) : QWidget(Editor)
        {
            Edit=Editor;
        }
        QSize sizeHint() const override
        {
            return QSize(Edit->LineNumberAreaWidth(),0);
        }

    protected:
        void paintEvent(QPaintEvent *Event) override
        {
            Edit->PaintLineNumbers(Event);
        }

    private:
        QTFDTextEdit *Edit;
};

/*** FUNCTION PROTOTYPES      ***/

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    QTFDTextEdit::QTFDTextEdit
 *
 * SYNOPSIS:
 *    QTFDTextEdit::QTFDTextEdit(QWidget *Parent);
 *
 * PARAMETERS:
 *    Parent [I] -- The parent widget
 *
 * FUNCTION:
 *    Makes a new editor.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
QTFDTextEdit::QTFDTextEdit(QWidget *Parent) : QPlainTextEdit(Parent)
{
    LineArea=new QTFDLineArea(this);
    ShowLineNumbers=true;
    HighlightCurLine=false;
    InsertSpaces=false;
    IndentWidth=8;
    LastBlockCount=1;
    Suppress=false;

    setLineWrapMode(QPlainTextEdit::NoWrap);
    setAcceptDrops(true);

    connect(document(),&QTextDocument::contentsChange,this,
            &QTFDTextEdit::OnContentsChange);
    connect(this,&QPlainTextEdit::blockCountChanged,this,
            &QTFDTextEdit::UpdateLineNumberAreaWidth);
    connect(this,&QPlainTextEdit::updateRequest,this,
            &QTFDTextEdit::UpdateLineNumberArea);
    connect(this,&QPlainTextEdit::cursorPositionChanged,this,
            &QTFDTextEdit::UpdateExtraSelections);
    UpdateLineNumberAreaWidth();
}

/*******************************************************************************
 * NAME:
 *    QTFDTextEdit::SetTextNoEvents
 *
 * SYNOPSIS:
 *    void QTFDTextEdit::SetTextNoEvents(const QString &Text);
 *
 * PARAMETERS:
 *    Text [I] -- The new text
 *
 * FUNCTION:
 *    Replaces all the text without sending change events and without undo
 *    (used when loading a file).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void QTFDTextEdit::SetTextNoEvents(const QString &Text)
{
    Suppress=true;
    setPlainText(Text);
    Suppress=false;
    LastBlockCount=document()->blockCount();
    document()->setModified(false);
}

/*******************************************************************************
 * NAME:
 *    QTFDTextEdit::OnContentsChange
 *
 * SYNOPSIS:
 *    void QTFDTextEdit::OnContentsChange(int Position,int Removed,
 *          int Added);
 *
 * PARAMETERS:
 *    Position [I] -- Where the change happened
 *    Removed [I] -- The number of chars removed
 *    Added [I] -- The number of chars added
 *
 * FUNCTION:
 *    Converts a char based change into a line based change and emits
 *    LinesChanged().
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void QTFDTextEdit::OnContentsChange(int Position,int Removed,int Added)
{
    QTextCursor Cur(document());
    int NewCount;
    int StartLine;
    int LinesAdded;
    int LinesRemoved;
    int End;

    (void)Removed;
    NewCount=document()->blockCount();
    if(Suppress)
    {
        LastBlockCount=NewCount;
        return;
    }

    End=std::min(Position+Added,document()->characterCount()-1);
    Cur.setPosition(std::min(Position,End));
    StartLine=Cur.blockNumber();
    Cur.setPosition(End,QTextCursor::KeepAnchor);
    LinesAdded=Cur.selectedText().count(QChar::ParagraphSeparator);
    LinesRemoved=LinesAdded-(NewCount-LastBlockCount);
    if(LinesRemoved<0)
    {
        /* Shouldn't happen; treat the change as a pure insert */
        LinesAdded=NewCount-LastBlockCount;
        LinesRemoved=0;
    }
    LastBlockCount=NewCount;
    emit LinesChanged(StartLine,LinesAdded,LinesRemoved);
}

/*******************************************************************************
 * NAME:
 *    QTFDTextEdit::SetLineHighlights
 *
 * SYNOPSIS:
 *    void QTFDTextEdit::SetLineHighlights(
 *          const std::vector<struct UIFDVLineHighlight> &HL);
 *    const std::vector<struct UIFDVLineHighlight> &
 *          QTFDTextEdit::GetLineHighlights(void);
 *
 * PARAMETERS:
 *    HL [I] -- The chunks to highlight
 *
 * FUNCTION:
 *    Sets / gets the chunks drawn behind the text.
 *
 * RETURNS:
 *    The chunks (GetLineHighlights()).
 *
 * SEE ALSO:
 *    QTFDTextEdit::paintEvent()
 ******************************************************************************/
void QTFDTextEdit::SetLineHighlights(
        const std::vector<struct UIFDVLineHighlight> &HL)
{
    Highlights=HL;
    viewport()->update();
}

const std::vector<struct UIFDVLineHighlight> &QTFDTextEdit::GetLineHighlights(
        void)
{
    return Highlights;
}

/*******************************************************************************
 * NAME:
 *    QTFDTextEdit::SetSyncLines
 *
 * SYNOPSIS:
 *    void QTFDTextEdit::SetSyncLines(const std::vector<int> &Lines);
 *
 * PARAMETERS:
 *    Lines [I] -- The lines that have sync points
 *
 * FUNCTION:
 *    Sets the lines to draw sync point markers on.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void QTFDTextEdit::SetSyncLines(const std::vector<int> &Lines)
{
    SyncLines=Lines;
    viewport()->update();
}

/*******************************************************************************
 * NAME:
 *    QTFDTextEdit::MakeSelections
 *
 * SYNOPSIS:
 *    QList<QTextEdit::ExtraSelection> QTFDTextEdit::MakeSelections(
 *          const std::vector<struct UIFDVCharRange> &R,
 *          const QTextCharFormat &Fmt);
 *
 * PARAMETERS:
 *    R [I] -- The char ranges
 *    Fmt [I] -- The format to use
 *
 * FUNCTION:
 *    Converts char ranges into Qt extra selections.
 *
 * RETURNS:
 *    The selections.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
QList<QTextEdit::ExtraSelection> QTFDTextEdit::MakeSelections(
        const std::vector<struct UIFDVCharRange> &R,const QTextCharFormat &Fmt)
{
    QList<QTextEdit::ExtraSelection> Ret;
    QTextEdit::ExtraSelection Sel;
    unsigned int r;

    for(r=0;r<R.size();r++)
    {
        if(R[r].Line<0 || R[r].Line>=document()->blockCount())
            continue;
        Sel.cursor=QTextCursor(document());
        Sel.cursor.setPosition(ColToPos(R[r].Line,R[r].StartCol));
        Sel.cursor.setPosition(ColToPos(R[r].Line,R[r].EndCol),
                QTextCursor::KeepAnchor);
        Sel.format=Fmt;
        Ret.append(Sel);
    }
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    QTFDTextEdit::SetInlineRanges
 *
 * SYNOPSIS:
 *    void QTFDTextEdit::SetInlineRanges(
 *          const std::vector<struct UIFDVCharRange> &R);
 *    void QTFDTextEdit::SetDimmedRanges(
 *          const std::vector<struct UIFDVCharRange> &R);
 *
 * PARAMETERS:
 *    R [I] -- The char ranges
 *
 * FUNCTION:
 *    Sets the inline difference highlights / the text that was removed
 *    by filters (drawn dimmed).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void QTFDTextEdit::SetInlineRanges(const std::vector<struct UIFDVCharRange> &R)
{
    QTextCharFormat Fmt;

    Fmt.setBackground(QTColor_Inline());
    InlineSel=MakeSelections(R,Fmt);
    UpdateExtraSelections();
}

void QTFDTextEdit::SetDimmedRanges(const std::vector<struct UIFDVCharRange> &R)
{
    QTextCharFormat Fmt;

    Fmt.setForeground(QTColor_Dimmed());
    DimSel=MakeSelections(R,Fmt);
    UpdateExtraSelections();
}

/*******************************************************************************
 * NAME:
 *    QTFDTextEdit::UpdateExtraSelections
 *
 * SYNOPSIS:
 *    void QTFDTextEdit::UpdateExtraSelections(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gives Qt the current line, inline and dimmed highlights.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void QTFDTextEdit::UpdateExtraSelections(void)
{
    QList<QTextEdit::ExtraSelection> All;
    QTextEdit::ExtraSelection Line;

    if(HighlightCurLine)
    {
        Line.format.setBackground(QTColor_CurrentLine());
        Line.format.setProperty(QTextFormat::FullWidthSelection,true);
        Line.cursor=textCursor();
        Line.cursor.clearSelection();
        All.append(Line);
    }
    All.append(InlineSel);
    All.append(DimSel);
    setExtraSelections(All);
}

/*******************************************************************************
 * NAME:
 *    QTFDTextEdit::SetShowLineNumbers
 *
 * SYNOPSIS:
 *    void QTFDTextEdit::SetShowLineNumbers(bool Show);
 *    void QTFDTextEdit::SetHighlightCurrentLine(bool Highlight);
 *    void QTFDTextEdit::SetInsertSpaces(bool Spaces,int Width);
 *    void QTFDTextEdit::SetContextActions(
 *          const QList<QAction *> &Actions);
 *
 * PARAMETERS:
 *    Show [I] -- Show line numbers
 *    Highlight [I] -- Highlight the cursor's line
 *    Spaces [I] -- Insert spaces when tab is pressed
 *    Width [I] -- The indent width
 *    Actions [I] -- Extra actions for the context menu (NULL entries are
 *                   separators)
 *
 * FUNCTION:
 *    Editor options.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void QTFDTextEdit::SetShowLineNumbers(bool Show)
{
    ShowLineNumbers=Show;
    LineArea->setVisible(Show);
    UpdateLineNumberAreaWidth();
}

void QTFDTextEdit::SetHighlightCurrentLine(bool Highlight)
{
    HighlightCurLine=Highlight;
    UpdateExtraSelections();
}

void QTFDTextEdit::SetInsertSpaces(bool Spaces,int Width)
{
    InsertSpaces=Spaces;
    IndentWidth=Width>0?Width:8;
}

void QTFDTextEdit::SetContextActions(const QList<QAction *> &Actions)
{
    ContextActions=Actions;
}

/*******************************************************************************
 * NAME:
 *    QTFDTextEdit::LineTopY
 *
 * SYNOPSIS:
 *    double QTFDTextEdit::LineTopY(int Line);
 *
 * PARAMETERS:
 *    Line [I] -- The line (a line past the end is the end of the text)
 *
 * FUNCTION:
 *    Gets the y position (in viewport coordinates) of the top of a line.
 *
 * RETURNS:
 *    The y position.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
double QTFDTextEdit::LineTopY(int Line)
{
    QTextBlock Block;
    QRectF R;

    if(Line<0)
        Line=0;
    if(Line>=document()->blockCount())
    {
        Block=document()->lastBlock();
        R=blockBoundingGeometry(Block).translated(contentOffset());
        return R.bottom();
    }
    Block=document()->findBlockByNumber(Line);
    R=blockBoundingGeometry(Block).translated(contentOffset());
    return R.top();
}

/*******************************************************************************
 * NAME:
 *    QTFDTextEdit::FirstVisibleLine
 *
 * SYNOPSIS:
 *    int QTFDTextEdit::FirstVisibleLine(void);
 *    int QTFDTextEdit::LastVisibleLine(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets the first / last line on screen.
 *
 * RETURNS:
 *    The line number.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
int QTFDTextEdit::FirstVisibleLine(void)
{
    return firstVisibleBlock().blockNumber();
}

int QTFDTextEdit::LastVisibleLine(void)
{
    return cursorForPosition(QPoint(0,viewport()->height()-1)).blockNumber();
}

/*******************************************************************************
 * NAME:
 *    QTFDTextEdit::LineStartPos
 *
 * SYNOPSIS:
 *    int QTFDTextEdit::LineStartPos(int Line);
 *
 * PARAMETERS:
 *    Line [I] -- The line
 *
 * FUNCTION:
 *    Gets the document position of the start of a line, or the end of the
 *    document if the line is past the end.
 *
 * RETURNS:
 *    The position.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
int QTFDTextEdit::LineStartPos(int Line)
{
    if(Line>=document()->blockCount())
        return document()->characterCount()-1;
    if(Line<0)
        Line=0;
    return document()->findBlockByNumber(Line).position();
}

/*******************************************************************************
 * NAME:
 *    QTFDTextEdit::ColToPos
 *
 * SYNOPSIS:
 *    int QTFDTextEdit::ColToPos(int Line,int Col);
 *
 * PARAMETERS:
 *    Line [I] -- The line
 *    Col [I] -- The column (in Unicode code points)
 *
 * FUNCTION:
 *    Converts a line / column into a document position (Qt uses UTF-16
 *    positions so chars outside the BMP take 2).
 *
 * RETURNS:
 *    The position.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
int QTFDTextEdit::ColToPos(int Line,int Col)
{
    QTextBlock Block;
    QString Text;
    int i;
    int c;

    Block=document()->findBlockByNumber(Line);
    if(!Block.isValid())
        return document()->characterCount()-1;
    Text=Block.text();
    i=0;
    for(c=0;c<Col && i<Text.size();c++)
    {
        if(Text[i].isHighSurrogate() && i+1<Text.size())
            i+=2;
        else
            i++;
    }
    return Block.position()+i;
}

/*******************************************************************************
 * NAME:
 *    QTFDTextEdit::LineText
 *
 * SYNOPSIS:
 *    QString QTFDTextEdit::LineText(int Line);
 *
 * PARAMETERS:
 *    Line [I] -- The line
 *
 * FUNCTION:
 *    Gets the text of a line (without the line break).
 *
 * RETURNS:
 *    The text.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
QString QTFDTextEdit::LineText(int Line)
{
    return document()->findBlockByNumber(Line).text();
}

/*******************************************************************************
 * NAME:
 *    QTFDTextEdit::LineNumberAreaWidth
 *
 * SYNOPSIS:
 *    int QTFDTextEdit::LineNumberAreaWidth(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Works out how wide the line number area needs to be.
 *
 * RETURNS:
 *    The width in pixels (0 if line numbers are off).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
int QTFDTextEdit::LineNumberAreaWidth(void)
{
    int Digits;
    int Max;

    if(!ShowLineNumbers)
        return 0;
    Digits=1;
    Max=qMax(1,blockCount());
    while(Max>=10)
    {
        Max/=10;
        Digits++;
    }
    if(Digits<3)
        Digits=3;
    return 8+fontMetrics().horizontalAdvance(QLatin1Char('9'))*Digits;
}

/*******************************************************************************
 * NAME:
 *    QTFDTextEdit::UpdateLineNumberAreaWidth
 *
 * SYNOPSIS:
 *    void QTFDTextEdit::UpdateLineNumberAreaWidth(void);
 *    void QTFDTextEdit::UpdateLineNumberArea(const QRect &Rect,int DY);
 *
 * PARAMETERS:
 *    Rect [I] -- The area that needs updating
 *    DY [I] -- How far the view scrolled
 *
 * FUNCTION:
 *    Keeps the line number area in step with the editor.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void QTFDTextEdit::UpdateLineNumberAreaWidth(void)
{
    QRect CR;

    setViewportMargins(LineNumberAreaWidth(),0,0,0);
    CR=contentsRect();
    LineArea->setGeometry(QRect(CR.left(),CR.top(),LineNumberAreaWidth(),
            CR.height()));
}

void QTFDTextEdit::UpdateLineNumberArea(const QRect &Rect,int DY)
{
    if(DY)
        LineArea->scroll(0,DY);
    else
        LineArea->update(0,Rect.y(),LineArea->width(),Rect.height());
    if(Rect.contains(viewport()->rect()))
        UpdateLineNumberAreaWidth();
}

/*******************************************************************************
 * NAME:
 *    QTFDTextEdit::resizeEvent
 *
 * SYNOPSIS:
 *    void QTFDTextEdit::resizeEvent(QResizeEvent *Event);
 *
 * PARAMETERS:
 *    Event [I] -- The resize event
 *
 * FUNCTION:
 *    Keeps the line number area the right size.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void QTFDTextEdit::resizeEvent(QResizeEvent *Event)
{
    QPlainTextEdit::resizeEvent(Event);
    UpdateLineNumberAreaWidth();
}

/*******************************************************************************
 * NAME:
 *    QTFDTextEdit::PaintLineNumbers
 *
 * SYNOPSIS:
 *    void QTFDTextEdit::PaintLineNumbers(QPaintEvent *Event);
 *
 * PARAMETERS:
 *    Event [I] -- The paint event for the line number area
 *
 * FUNCTION:
 *    Draws the line numbers.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void QTFDTextEdit::PaintLineNumbers(QPaintEvent *Event)
{
    QPainter Painter(LineArea);
    QTextBlock Block;
    int BlockNumber;
    int Top;
    int Bottom;
    int CurLine;

    Painter.fillRect(Event->rect(),palette().color(QPalette::AlternateBase));
    Block=firstVisibleBlock();
    BlockNumber=Block.blockNumber();
    Top=qRound(blockBoundingGeometry(Block).translated(contentOffset()).
            top());
    Bottom=Top+qRound(blockBoundingRect(Block).height());
    CurLine=textCursor().blockNumber();
    while(Block.isValid() && Top<=Event->rect().bottom())
    {
        if(Block.isVisible() && Bottom>=Event->rect().top())
        {
            Painter.setPen(BlockNumber==CurLine?
                    palette().color(QPalette::Text):
                    palette().color(QPalette::PlaceholderText));
            Painter.drawText(0,Top,LineArea->width()-4,
                    fontMetrics().height(),Qt::AlignRight,
                    QString::number(BlockNumber+1));
        }
        Block=Block.next();
        Top=Bottom;
        Bottom=Top+qRound(blockBoundingRect(Block).height());
        BlockNumber++;
    }
}

/*******************************************************************************
 * NAME:
 *    QTFDTextEdit::paintEvent
 *
 * SYNOPSIS:
 *    void QTFDTextEdit::paintEvent(QPaintEvent *Event);
 *
 * PARAMETERS:
 *    Event [I] -- The paint event
 *
 * FUNCTION:
 *    Draws the chunk backgrounds and sync points and then lets Qt draw the
 *    text on top.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void QTFDTextEdit::paintEvent(QPaintEvent *Event)
{
    QPainter Painter(viewport());
    QPen Pen;
    unsigned int r;
    int First;
    int Last;
    int Width;
    double Y0;
    double Y1;
    double H;

    First=FirstVisibleLine()-1;
    Last=LastVisibleLine()+1;
    Width=viewport()->width();

    for(r=0;r<Highlights.size();r++)
    {
        const struct UIFDVLineHighlight &HL=Highlights[r];
        if(HL.EndLine<First || HL.StartLine>Last)
            continue;
        Y0=LineTopY(HL.StartLine);
        Y1=LineTopY(HL.EndLine);
        H=qMax(1.0,Y1-Y0)+1;
        if(HL.StartLine!=HL.EndLine)
        {
            Painter.fillRect(QRectF(0,Y0,Width,H),QTColor_ChunkFill(HL.Tag));
            if(HL.Current)
                Painter.fillRect(QRectF(0,Y0,Width,H),QTColor_CurrentChunk());
        }
        Painter.setPen(QTColor_ChunkLine(HL.Tag));
        Painter.drawLine(QPointF(0,Y0),QPointF(Width,Y0));
        Painter.drawLine(QPointF(0,Y0+H-1),QPointF(Width,Y0+H-1));
    }

    Pen=QPen(QTColor_SyncPoint());
    Pen.setStyle(Qt::DashLine);
    Painter.setPen(Pen);
    for(r=0;r<SyncLines.size();r++)
    {
        Y0=LineTopY(SyncLines[r]);
        Painter.drawLine(QPointF(0,Y0),QPointF(Width,Y0));
    }
    Painter.end();

    QPlainTextEdit::paintEvent(Event);
}

/*******************************************************************************
 * NAME:
 *    QTFDTextEdit::focusInEvent
 *
 * SYNOPSIS:
 *    void QTFDTextEdit::focusInEvent(QFocusEvent *Event);
 *
 * PARAMETERS:
 *    Event [I] -- The focus event
 *
 * FUNCTION:
 *    Tells the view this pane got the focus.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void QTFDTextEdit::focusInEvent(QFocusEvent *Event)
{
    QPlainTextEdit::focusInEvent(Event);
    emit GotFocus();
}

/*******************************************************************************
 * NAME:
 *    QTFDTextEdit::keyPressEvent
 *
 * SYNOPSIS:
 *    void QTFDTextEdit::keyPressEvent(QKeyEvent *Event);
 *
 * PARAMETERS:
 *    Event [I] -- The key event
 *
 * FUNCTION:
 *    Inserts spaces for tab (if turned on).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void QTFDTextEdit::keyPressEvent(QKeyEvent *Event)
{
    QTextCursor Cur;
    int Col;

    if(InsertSpaces && !isReadOnly() && Event->key()==Qt::Key_Tab &&
            Event->modifiers()==Qt::NoModifier)
    {
        Cur=textCursor();
        Col=Cur.positionInBlock();
        Cur.insertText(QString(IndentWidth-(Col%IndentWidth),' '));
        return;
    }
    QPlainTextEdit::keyPressEvent(Event);
}

/*******************************************************************************
 * NAME:
 *    QTFDTextEdit::contextMenuEvent
 *
 * SYNOPSIS:
 *    void QTFDTextEdit::contextMenuEvent(QContextMenuEvent *Event);
 *
 * PARAMETERS:
 *    Event [I] -- The context menu event
 *
 * FUNCTION:
 *    Shows the standard edit menu plus the comparison actions.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void QTFDTextEdit::contextMenuEvent(QContextMenuEvent *Event)
{
    QMenu *Menu;
    int r;

    setFocus(Qt::MouseFocusReason);
    Menu=createStandardContextMenu(Event->pos());
    if(!ContextActions.isEmpty())
        Menu->addSeparator();
    for(r=0;r<ContextActions.size();r++)
    {
        if(ContextActions[r]==nullptr)
            Menu->addSeparator();
        else
            Menu->addAction(ContextActions[r]);
    }
    Menu->exec(Event->globalPos());
    delete Menu;
}

/*******************************************************************************
 * NAME:
 *    QTFDTextEdit::dragEnterEvent
 *
 * SYNOPSIS:
 *    void QTFDTextEdit::dragEnterEvent(QDragEnterEvent *Event);
 *    void QTFDTextEdit::dropEvent(QDropEvent *Event);
 *
 * PARAMETERS:
 *    Event [I] -- The drag / drop event
 *
 * FUNCTION:
 *    Dropping a file on a pane opens that file in the pane.  Other drops
 *    are handled normally.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void QTFDTextEdit::dragEnterEvent(QDragEnterEvent *Event)
{
    if(Event->mimeData()->hasUrls())
    {
        Event->acceptProposedAction();
        return;
    }
    QPlainTextEdit::dragEnterEvent(Event);
}

void QTFDTextEdit::dropEvent(QDropEvent *Event)
{
    QStringList Files;
    int r;

    if(Event->mimeData()->hasUrls())
    {
        for(r=0;r<Event->mimeData()->urls().size();r++)
        {
            if(Event->mimeData()->urls()[r].isLocalFile())
                Files.append(Event->mimeData()->urls()[r].toLocalFile());
        }
        if(!Files.isEmpty())
        {
            Event->acceptProposedAction();
            emit FilesDropped(Files);
            return;
        }
    }
    QPlainTextEdit::dropEvent(Event);
}
