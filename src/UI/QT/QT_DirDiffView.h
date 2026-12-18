/*******************************************************************************
 * FILENAME:
 *    QT_DirDiffView.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Qt folder comparison view class.  The layout comes
 *    from Forms/DirDiffView.ui.  Each row has an item in each of the trees
 *    and the trees are kept in step (expansion, selection and scrolling).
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
#ifndef __QT_DIRDIFFVIEW_H_
#define __QT_DIRDIFFVIEW_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/QT/QT_MainWindow.h"
#include "UI/QT/QT_MessageBar.h"
#include "UI/UIDirDiffView.h"
#include <QLineEdit>
#include <QToolButton>
#include <QTreeWidget>
#include <QWidget>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
namespace Ui
{
    class DirDiffView;
}

/* One row (an item in each tree) */
struct UIDDVRow
{
    QTreeWidgetItem *Items[UIDDV_MAX_PANES];
    uintptr_t RowID;
};

/***  CLASS DEFINITIONS                ***/
class QTDirDiffView : public QWidget
{
    Q_OBJECT

    public:
        Ui::DirDiffView *ui;
        uintptr_t ID;
        int NumPanes;
        QTreeWidget *Tree[UIDDV_MAX_PANES];
        QLineEdit *Path[UIDDV_MAX_PANES];
        QToolButton *Browse[UIDDV_MAX_PANES];
        QWidget *Pane[UIDDV_MAX_PANES];
        QTMessageBar *MsgBar;
        QTMainWindow *MainWin;
        int LastFocus;
        bool Syncing;

        QTDirDiffView(QTMainWindow *Win,uintptr_t NewID);
        ~QTDirDiffView();
        void SetNumPanes(int Panes);
        void SendEvent(struct UIDDVEvent &Event);
        static struct UIDDVRow *RowOf(QTreeWidgetItem *Item);
        void FreeRowStructs(QTreeWidgetItem *Item);
        int TreeIndex(QObject *Obj);
        int FocusedPane(void);
        void MoveToChange(int Direction);
        void StartFind(void);

    protected:
        bool eventFilter(QObject *Obj,QEvent *Event) override;

    private:
        void ConnectTree(int PaneNum);
        void ShowContextMenu(int PaneNum,const QPoint &Pos);
};

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/

#endif   /* end of "#ifndef __QT_DIRDIFFVIEW_H_" */
