/*******************************************************************************
 * FILENAME:
 *    QT_FDTextEdit.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the text editor used in each pane of the Qt file
 *    comparison view.  It is a QPlainTextEdit that also draws line numbers,
 *    chunk backgrounds, inline highlights and sync points, and reports
 *    edits in terms of lines.
 *
 *    In Qt Designer this is a QPlainTextEdit promoted to QTFDTextEdit
 *    (header "UI/QT/QT_FDTextEdit.h").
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
#ifndef __QT_FDTEXTEDIT_H_
#define __QT_FDTEXTEDIT_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/UIFileDiffView.h"
#include <QList>
#include <QPlainTextEdit>
#include <QStringList>
#include <QTextEdit>
#include <vector>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/

/***  CLASS DEFINITIONS                ***/
class QTFDTextEdit : public QPlainTextEdit
{
    Q_OBJECT

    public:
        QTFDTextEdit(QWidget *Parent=nullptr);

        void SetTextNoEvents(const QString &Text);
        void SetLineHighlights(
                const std::vector<struct UIFDVLineHighlight> &HL);
        const std::vector<struct UIFDVLineHighlight> &GetLineHighlights(void);
        void SetInlineRanges(const std::vector<struct UIFDVCharRange> &R);
        void SetDimmedRanges(const std::vector<struct UIFDVCharRange> &R);
        void SetSyncLines(const std::vector<int> &Lines);
        void SetShowLineNumbers(bool Show);
        void SetHighlightCurrentLine(bool Highlight);
        void SetInsertSpaces(bool Spaces,int Width);
        void SetContextActions(const QList<QAction *> &Actions);
        double LineTopY(int Line);
        int FirstVisibleLine(void);
        int LastVisibleLine(void);
        int LineStartPos(int Line);
        int ColToPos(int Line,int Col);
        QString LineText(int Line);
        int LineNumberAreaWidth(void);
        void PaintLineNumbers(QPaintEvent *Event);

    signals:
        void LinesChanged(int StartLine,int Added,int Removed);
        void GotFocus(void);
        void FilesDropped(const QStringList &Files);

    protected:
        void paintEvent(QPaintEvent *Event) override;
        void resizeEvent(QResizeEvent *Event) override;
        void focusInEvent(QFocusEvent *Event) override;
        void keyPressEvent(QKeyEvent *Event) override;
        void contextMenuEvent(QContextMenuEvent *Event) override;
        void dragEnterEvent(QDragEnterEvent *Event) override;
        void dropEvent(QDropEvent *Event) override;

    private slots:
        void OnContentsChange(int Position,int Removed,int Added);
        void UpdateLineNumberAreaWidth(void);
        void UpdateLineNumberArea(const QRect &Rect,int DY);
        void UpdateExtraSelections(void);

    private:
        QWidget *LineArea;
        std::vector<struct UIFDVLineHighlight> Highlights;
        std::vector<int> SyncLines;
        QList<QTextEdit::ExtraSelection> InlineSel;
        QList<QTextEdit::ExtraSelection> DimSel;
        QList<QAction *> ContextActions;
        bool ShowLineNumbers;
        bool HighlightCurLine;
        bool InsertSpaces;
        int IndentWidth;
        int LastBlockCount;
        bool Suppress;

        QList<QTextEdit::ExtraSelection> MakeSelections(
                const std::vector<struct UIFDVCharRange> &R,
                const QTextCharFormat &Fmt);
};

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/

#endif   /* end of "#ifndef __QT_FDTEXTEDIT_H_" */
