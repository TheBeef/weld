/*******************************************************************************
 * FILENAME:
 *    QT_DirDiffView.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Qt version of the folder comparison view API
 *    (UIDirDiffView.h).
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
#include "UI/QT/QT_DirDiffView.h"
#include "UI/QT/QT_Icons.h"
#include "UI/QT/QT_FolderDialog.h"
#include "UI/QT/QT_Colors.h"
#include "ui_DirDiffView.h"
#include <QDateTime>
#include <QEvent>
#include <QFileDialog>
#include <QHeaderView>
#include <QInputDialog>
#include <QMenu>
#include <QScrollBar>
#include <QShortcut>
#include <QTreeWidgetItemIterator>

/*** DEFINES                  ***/
#define ROLE_ROW            (Qt::UserRole)
#define ROLE_STATE          (Qt::UserRole+1)

#define COL_NAME            0
#define COL_SIZE            1
#define COL_MTIME           2
#define COL_PERMS           3
#define COL_COUNT           4

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/
static QTDirDiffView *DDV(t_UIDirDiffView *View);
static QString FormatSize(int64_t Size);
static QString FormatPerms(uint32_t Perms);

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    DDV
 *
 * SYNOPSIS:
 *    static QTDirDiffView *DDV(t_UIDirDiffView *View);
 *
 * PARAMETERS:
 *    View [I] -- The UI handle
 *
 * FUNCTION:
 *    Converts a handle into the Qt view.
 *
 * RETURNS:
 *    The Qt view.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static QTDirDiffView *DDV(t_UIDirDiffView *View)
{
    return reinterpret_cast<QTDirDiffView *>(View);
}

/*******************************************************************************
 * NAME:
 *    QTDirDiffView::QTDirDiffView
 *
 * SYNOPSIS:
 *    QTDirDiffView::QTDirDiffView(QTMainWindow *Win,uintptr_t NewID);
 *    QTDirDiffView::~QTDirDiffView();
 *
 * PARAMETERS:
 *    Win [I] -- The main window
 *    NewID [I] -- The ID to send back with events
 *
 * FUNCTION:
 *    Makes / frees the view.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    UIDDV_Alloc()
 ******************************************************************************/
QTDirDiffView::QTDirDiffView(QTMainWindow *Win,uintptr_t NewID) :
        QWidget(nullptr),ui(new Ui::DirDiffView)
{
    int p;

    ID=NewID;
    MainWin=Win;
    LastFocus=0;
    Syncing=false;
    ui->setupUi(this);

    Tree[0]=ui->Tree0;
    Tree[1]=ui->Tree1;
    Tree[2]=ui->Tree2;
    Path[0]=ui->Path0;
    Path[1]=ui->Path1;
    Path[2]=ui->Path2;
    Browse[0]=ui->Browse0;
    Browse[1]=ui->Browse1;
    Browse[2]=ui->Browse2;
    Pane[0]=ui->Pane0;
    Pane[1]=ui->Pane1;
    Pane[2]=ui->Pane2;
    NumPanes=2;

    MsgBar=new QTMessageBar(this);
    ui->MainLayout->insertWidget(0,MsgBar);
    connect(MsgBar,&QTMessageBar::ButtonClicked,this,[this](int MsgID,
            int Button)
    {
        struct UIDDVEvent Event;
        Event.EventType=e_UIDDVEvent_MessageButton;
        Event.Pane=-1;
        Event.Info.Msg.MsgID=MsgID;
        Event.Info.Msg.Button=Button;
        SendEvent(Event);
    });

    for(p=0;p<UIDDV_MAX_PANES;p++)
        ConnectTree(p);
    SetNumPanes(2);
}

QTDirDiffView::~QTDirDiffView()
{
    int r;

    for(r=0;r<Tree[0]->topLevelItemCount();r++)
        FreeRowStructs(Tree[0]->topLevelItem(r));
    delete ui;
}

/*******************************************************************************
 * NAME:
 *    QTDirDiffView::SendEvent
 *
 * SYNOPSIS:
 *    void QTDirDiffView::SendEvent(struct UIDDVEvent &Event);
 *
 * PARAMETERS:
 *    Event [I/O] -- The event (ID and View are filled in)
 *
 * FUNCTION:
 *    Sends an event to the program.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void QTDirDiffView::SendEvent(struct UIDDVEvent &Event)
{
    Event.ID=ID;
    Event.View=reinterpret_cast<t_UIDirDiffView *>(this);
    DDV_Event(&Event);
}

/*******************************************************************************
 * NAME:
 *    QTDirDiffView::RowOf
 *
 * SYNOPSIS:
 *    struct UIDDVRow *QTDirDiffView::RowOf(QTreeWidgetItem *Item);
 *
 * PARAMETERS:
 *    Item [I] -- A tree item
 *
 * FUNCTION:
 *    Gets the row an item belongs to.
 *
 * RETURNS:
 *    The row or nullptr.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
struct UIDDVRow *QTDirDiffView::RowOf(QTreeWidgetItem *Item)
{
    if(Item==nullptr)
        return nullptr;
    return reinterpret_cast<struct UIDDVRow *>(Item->data(COL_NAME,
            ROLE_ROW).value<quintptr>());
}

/*******************************************************************************
 * NAME:
 *    QTDirDiffView::FreeRowStructs
 *
 * SYNOPSIS:
 *    void QTDirDiffView::FreeRowStructs(QTreeWidgetItem *Item);
 *
 * PARAMETERS:
 *    Item [I] -- An item in tree 0
 *
 * FUNCTION:
 *    Frees the row structs for an item and all its children (the items
 *    themselves are not freed).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void QTDirDiffView::FreeRowStructs(QTreeWidgetItem *Item)
{
    int c;

    for(c=0;c<Item->childCount();c++)
        FreeRowStructs(Item->child(c));
    delete RowOf(Item);
}

/*******************************************************************************
 * NAME:
 *    QTDirDiffView::TreeIndex
 *
 * SYNOPSIS:
 *    int QTDirDiffView::TreeIndex(QObject *Obj);
 *
 * PARAMETERS:
 *    Obj [I] -- An object (a tree or its viewport)
 *
 * FUNCTION:
 *    Works out which pane a tree is.
 *
 * RETURNS:
 *    The pane or -1.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
int QTDirDiffView::TreeIndex(QObject *Obj)
{
    int p;

    for(p=0;p<UIDDV_MAX_PANES;p++)
        if(Obj==Tree[p] || Obj==Tree[p]->viewport())
            return p;
    return -1;
}

/*******************************************************************************
 * NAME:
 *    QTDirDiffView::FocusedPane
 *
 * SYNOPSIS:
 *    int QTDirDiffView::FocusedPane(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets the tree with the keyboard focus (or the last one that had it).
 *
 * RETURNS:
 *    The pane.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
int QTDirDiffView::FocusedPane(void)
{
    int p;

    for(p=0;p<NumPanes;p++)
        if(Tree[p]->hasFocus())
            return p;
    if(LastFocus>=NumPanes)
        return 0;
    return LastFocus;
}

/*******************************************************************************
 * NAME:
 *    QTDirDiffView::eventFilter
 *
 * SYNOPSIS:
 *    bool QTDirDiffView::eventFilter(QObject *Obj,QEvent *Event);
 *
 * PARAMETERS:
 *    Obj [I] -- The object the event is for
 *    Event [I] -- The event
 *
 * FUNCTION:
 *    Watches for the trees getting the focus.
 *
 * RETURNS:
 *    false (the event is not eaten)
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool QTDirDiffView::eventFilter(QObject *Obj,QEvent *Event)
{
    struct UIDDVEvent DEvent;
    int p;

    if(Event->type()==QEvent::FocusIn)
    {
        p=TreeIndex(Obj);
        if(p>=0)
        {
            LastFocus=p;
            DEvent.EventType=e_UIDDVEvent_FocusChanged;
            DEvent.Pane=p;
            SendEvent(DEvent);
        }
    }
    return QWidget::eventFilter(Obj,Event);
}

/*******************************************************************************
 * NAME:
 *    QTDirDiffView::ConnectTree
 *
 * SYNOPSIS:
 *    void QTDirDiffView::ConnectTree(int PaneNum);
 *
 * PARAMETERS:
 *    PaneNum [I] -- The pane to connect
 *
 * FUNCTION:
 *    Connects a tree's signals so the trees stay in step and events are
 *    sent to the program.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void QTDirDiffView::ConnectTree(int PaneNum)
{
    QTreeWidget *T=Tree[PaneNum];

    T->installEventFilter(this);
    T->header()->setStretchLastSection(false);
    T->header()->setSectionResizeMode(COL_NAME,QHeaderView::Stretch);
    T->setContextMenuPolicy(Qt::CustomContextMenu);
    T->setVerticalScrollMode(QAbstractItemView::ScrollPerItem);

    connect(T,&QTreeWidget::itemExpanded,this,[this,PaneNum](
            QTreeWidgetItem *Item)
    {
        struct UIDDVRow *Row=RowOf(Item);
        int p;
        if(Syncing || Row==nullptr)
            return;
        Syncing=true;
        for(p=0;p<UIDDV_MAX_PANES;p++)
            if(p!=PaneNum)
                Row->Items[p]->setExpanded(true);
        Syncing=false;
    });
    connect(T,&QTreeWidget::itemCollapsed,this,[this,PaneNum](
            QTreeWidgetItem *Item)
    {
        struct UIDDVRow *Row=RowOf(Item);
        int p;
        if(Syncing || Row==nullptr)
            return;
        Syncing=true;
        for(p=0;p<UIDDV_MAX_PANES;p++)
            if(p!=PaneNum)
                Row->Items[p]->setExpanded(false);
        Syncing=false;
    });
    connect(T,&QTreeWidget::itemSelectionChanged,this,[this,PaneNum]()
    {
        QList<QTreeWidgetItem *> Sel;
        struct UIDDVRow *Row;
        struct UIDDVEvent Event;
        int p;
        int r;
        if(Syncing)
            return;
        Syncing=true;
        Sel=Tree[PaneNum]->selectedItems();
        for(p=0;p<UIDDV_MAX_PANES;p++)
        {
            if(p==PaneNum)
                continue;
            Tree[p]->clearSelection();
            for(r=0;r<Sel.size();r++)
            {
                Row=RowOf(Sel[r]);
                if(Row!=nullptr)
                    Row->Items[p]->setSelected(true);
            }
        }
        Row=RowOf(Tree[PaneNum]->currentItem());
        if(Row!=nullptr)
        {
            for(p=0;p<UIDDV_MAX_PANES;p++)
            {
                if(p!=PaneNum)
                {
                    Tree[p]->setCurrentItem(Row->Items[p],0,
                            QItemSelectionModel::NoUpdate);
                }
            }
        }
        Syncing=false;
        Event.EventType=e_UIDDVEvent_SelectionChanged;
        Event.Pane=PaneNum;
        SendEvent(Event);
    });
    connect(T->verticalScrollBar(),&QScrollBar::valueChanged,this,
            [this,PaneNum](int Value)
    {
        int p;
        if(Syncing)
            return;
        Syncing=true;
        for(p=0;p<UIDDV_MAX_PANES;p++)
            if(p!=PaneNum)
                Tree[p]->verticalScrollBar()->setValue(Value);
        Syncing=false;
    });
    connect(T,&QTreeWidget::itemActivated,this,[this,PaneNum](
            QTreeWidgetItem *Item,int)
    {
        struct UIDDVRow *Row=RowOf(Item);
        struct UIDDVEvent Event;
        if(Row==nullptr)
            return;
        Event.EventType=e_UIDDVEvent_RowActivated;
        Event.Pane=PaneNum;
        Event.Info.RowID=Row->RowID;
        SendEvent(Event);
    });
    connect(T,&QWidget::customContextMenuRequested,this,[this,PaneNum](
            const QPoint &Pos)
    {
        ShowContextMenu(PaneNum,Pos);
    });
    QShortcut *Del=new QShortcut(QKeySequence(Qt::Key_Delete),T);
    Del->setContext(Qt::WidgetShortcut);
    connect(Del,&QShortcut::activated,this,[this]()
    {
        struct UIDDVEvent Event;
        Event.EventType=e_UIDDVEvent_Command;
        Event.Pane=FocusedPane();
        Event.Info.Cmd=e_Cmd_FolderDelete;
        SendEvent(Event);
    });
    connect(Browse[PaneNum],&QToolButton::clicked,this,[this,PaneNum]()
    {
        struct UIDDVEvent Event;
        QString Dir;
        std::string Str;
        Dir=QTGetFolder(this,"Select Folder",Path[PaneNum]->text());
        if(Dir.isEmpty())
            return;
        Str=Dir.toStdString();
        Event.EventType=e_UIDDVEvent_PathChanged;
        Event.Pane=PaneNum;
        Event.Info.Path=Str.c_str();
        SendEvent(Event);
    });
}

/*******************************************************************************
 * NAME:
 *    QTDirDiffView::ShowContextMenu
 *
 * SYNOPSIS:
 *    void QTDirDiffView::ShowContextMenu(int PaneNum,const QPoint &Pos);
 *
 * PARAMETERS:
 *    PaneNum [I] -- The tree that was clicked
 *    Pos [I] -- Where (in the tree's viewport)
 *
 * FUNCTION:
 *    Shows the folder actions menu.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void QTDirDiffView::ShowContextMenu(int PaneNum,const QPoint &Pos)
{
    static const e_CmdType Cmds[]=
    {
        e_Cmd_FolderCompare,e_Cmd_FolderMark,e_Cmd_FolderCompareMarked,
        e_CmdMAX,
        e_Cmd_FolderCopyLeft,e_Cmd_FolderCopyRight,e_Cmd_FolderDelete,
        e_CmdMAX,
        e_Cmd_OpenExternal,e_Cmd_CopyFullPath,
        e_CmdMAX,
        e_Cmd_FolderExpandAll,e_Cmd_FolderCollapseAll,
    };
    QMenu Menu;
    unsigned int c;

    Tree[PaneNum]->setFocus(Qt::MouseFocusReason);
    LastFocus=PaneNum;
    for(c=0;c<sizeof(Cmds)/sizeof(Cmds[0]);c++)
    {
        if(Cmds[c]==e_CmdMAX)
            Menu.addSeparator();
        else if(MainWin->GetAction(Cmds[c])!=nullptr)
            Menu.addAction(MainWin->GetAction(Cmds[c]));
    }
    Menu.exec(Tree[PaneNum]->viewport()->mapToGlobal(Pos));
}

/*******************************************************************************
 * NAME:
 *    QTDirDiffView::SetNumPanes
 *
 * SYNOPSIS:
 *    void QTDirDiffView::SetNumPanes(int Panes);
 *
 * PARAMETERS:
 *    Panes [I] -- The number of folders
 *
 * FUNCTION:
 *    Shows the right number of trees.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void QTDirDiffView::SetNumPanes(int Panes)
{
    int p;

    NumPanes=qMax(1,qMin(Panes,UIDDV_MAX_PANES));
    for(p=0;p<UIDDV_MAX_PANES;p++)
        Pane[p]->setVisible(p<NumPanes);
}

/*******************************************************************************
 * NAME:
 *    QTDirDiffView::MoveToChange
 *
 * SYNOPSIS:
 *    void QTDirDiffView::MoveToChange(int Direction);
 *
 * PARAMETERS:
 *    Direction [I] -- 1 for the next changed row, -1 for the previous
 *
 * FUNCTION:
 *    Selects the next / previous row that is different.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void QTDirDiffView::MoveToChange(int Direction)
{
    QList<QTreeWidgetItem *> All;
    QTreeWidgetItem *Cur;
    QTreeWidgetItem *Up;
    int Start;
    int i;
    int State;
    int Pane;

    Pane=FocusedPane();
    for(QTreeWidgetItemIterator It(Tree[Pane]);*It;++It)
        All.append(*It);
    if(All.isEmpty())
        return;
    Cur=Tree[Pane]->currentItem();
    Start=All.indexOf(Cur);
    for(i=Start+Direction;i>=0 && i<All.size();i+=Direction)
    {
        State=All[i]->data(COL_NAME,ROLE_STATE).toInt();
        if(State==e_FileState_Normal || State==e_FileState_NoChange ||
                State==e_FileState_Empty)
        {
            continue;
        }
        for(Up=All[i]->parent();Up!=nullptr;Up=Up->parent())
            Up->setExpanded(true);
        Tree[Pane]->clearSelection();
        Tree[Pane]->setCurrentItem(All[i]);
        Tree[Pane]->scrollToItem(All[i]);
        return;
    }
    QApplication::beep();
}

/*******************************************************************************
 * NAME:
 *    QTDirDiffView::StartFind
 *
 * SYNOPSIS:
 *    void QTDirDiffView::StartFind(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Asks for a name and selects the next row that contains it.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void QTDirDiffView::StartFind(void)
{
    static QString Last;
    QList<QTreeWidgetItem *> All;
    QTreeWidgetItem *Up;
    QString Text;
    bool OK;
    int Pane;
    int Start;
    int n;
    int i;

    Text=QInputDialog::getText(this,"Find","Find file name:",
            QLineEdit::Normal,Last,&OK);
    if(!OK || Text.isEmpty())
        return;
    Last=Text;
    Pane=FocusedPane();
    for(QTreeWidgetItemIterator It(Tree[Pane]);*It;++It)
        All.append(*It);
    Start=All.indexOf(Tree[Pane]->currentItem());
    for(n=1;n<=All.size();n++)
    {
        i=(Start+n)%All.size();
        if(!All[i]->text(COL_NAME).contains(Text,Qt::CaseInsensitive))
            continue;
        for(Up=All[i]->parent();Up!=nullptr;Up=Up->parent())
            Up->setExpanded(true);
        Tree[Pane]->clearSelection();
        Tree[Pane]->setCurrentItem(All[i]);
        Tree[Pane]->scrollToItem(All[i]);
        return;
    }
    QApplication::beep();
}

/*******************************************************************************
 * NAME:
 *    UIDDV_Alloc
 *
 * SYNOPSIS:
 *    t_UIDirDiffView *UIDDV_Alloc(t_UIMainWindow *Win,uintptr_t ID);
 *    void UIDDV_Free(t_UIDirDiffView *View);
 *    t_UITabContent *UIDDV_GetTabContent(t_UIDirDiffView *View);
 *
 * PARAMETERS:
 *    Win [I] -- The main window
 *    ID [I] -- The ID to send back with events
 *    View [I] -- The view
 *
 * FUNCTION:
 *    Makes / frees a folder comparison view and gets what to put in a tab.
 *
 * RETURNS:
 *    The new view (NULL on error) / the tab content.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
t_UIDirDiffView *UIDDV_Alloc(t_UIMainWindow *Win,uintptr_t ID)
{
    QTDirDiffView *View;

    try
    {
        View=new QTDirDiffView(QTMW_FromUI(Win),ID);
    }
    catch(...)
    {
        return NULL;
    }
    return reinterpret_cast<t_UIDirDiffView *>(View);
}

void UIDDV_Free(t_UIDirDiffView *View)
{
    /* Anything the widgets send while they are being deleted must not
       reach the doc (which is being deleted too) */
    DDV(View)->ID=0;
    delete DDV(View);
}

t_UITabContent *UIDDV_GetTabContent(t_UIDirDiffView *View)
{
    return reinterpret_cast<t_UITabContent *>(static_cast<QWidget *>(
            DDV(View)));
}

/*******************************************************************************
 * NAME:
 *    UIDDV_SetNumPanes
 *
 * SYNOPSIS:
 *    void UIDDV_SetNumPanes(t_UIDirDiffView *View,int Panes);
 *    void UIDDV_SetPaneLabel(t_UIDirDiffView *View,int Pane,
 *          const char *Label);
 *    void UIDDV_SetColumns(t_UIDirDiffView *View,bool Size,bool ModTime,
 *          bool Perms);
 *    void UIDDV_ApplySettings(t_UIDirDiffView *View);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Panes [I] -- The number of folders
 *    Pane [I] -- The pane
 *    Label [I] -- The folder path to show
 *    Size [I] -- Show the size column
 *    ModTime [I] -- Show the modification time column
 *    Perms [I] -- Show the permissions column
 *
 * FUNCTION:
 *    View wide settings.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIDDV_SetNumPanes(t_UIDirDiffView *View,int Panes)
{
    DDV(View)->SetNumPanes(Panes);
}

void UIDDV_SetPaneLabel(t_UIDirDiffView *View,int Pane,const char *Label)
{
    if(Pane<0 || Pane>=UIDDV_MAX_PANES)
        return;
    DDV(View)->Path[Pane]->setText(QString::fromUtf8(Label));
    DDV(View)->Path[Pane]->setToolTip(QString::fromUtf8(Label));
}

void UIDDV_SetColumns(t_UIDirDiffView *View,bool Size,bool ModTime,
        bool Perms)
{
    int p;

    for(p=0;p<UIDDV_MAX_PANES;p++)
    {
        DDV(View)->Tree[p]->setColumnHidden(COL_SIZE,!Size);
        DDV(View)->Tree[p]->setColumnHidden(COL_MTIME,!ModTime);
        DDV(View)->Tree[p]->setColumnHidden(COL_PERMS,!Perms);
    }
}

void UIDDV_ApplySettings(t_UIDirDiffView *View)
{
    (void)View;
}

/*******************************************************************************
 * NAME:
 *    UIDDV_AddRow
 *
 * SYNOPSIS:
 *    t_UIDDVRow *UIDDV_AddRow(t_UIDirDiffView *View,t_UIDDVRow *Parent,
 *          int Index,uintptr_t RowID);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Parent [I] -- The parent row (NULL for a top level row)
 *    Index [I] -- Where to put the row among its siblings
 *    RowID [I] -- An ID to send back with events about this row
 *
 * FUNCTION:
 *    Adds a row (an item in each tree).
 *
 * RETURNS:
 *    The new row.
 *
 * SEE ALSO:
 *    UIDDV_SetRowCell(), UIDDV_RemoveRow()
 ******************************************************************************/
t_UIDDVRow *UIDDV_AddRow(t_UIDirDiffView *View,t_UIDDVRow *Parent,
        int Index,uintptr_t RowID)
{
    QTDirDiffView *V=DDV(View);
    struct UIDDVRow *Row;
    QTreeWidgetItem *Item;
    int p;

    Row=new struct UIDDVRow;
    Row->RowID=RowID;
    for(p=0;p<UIDDV_MAX_PANES;p++)
    {
        Item=new QTreeWidgetItem;
        Item->setData(COL_NAME,ROLE_ROW,QVariant::fromValue(
                (quintptr)Row));
        Item->setTextAlignment(COL_SIZE,Qt::AlignRight|Qt::AlignVCenter);
        if(Parent==NULL)
        {
            V->Tree[p]->insertTopLevelItem(qMin(Index,
                    V->Tree[p]->topLevelItemCount()),Item);
        }
        else
        {
            Parent->Items[p]->insertChild(qMin(Index,
                    Parent->Items[p]->childCount()),Item);
        }
        Row->Items[p]=Item;
    }
    return Row;
}

/*******************************************************************************
 * NAME:
 *    UIDDV_RemoveRow
 *
 * SYNOPSIS:
 *    void UIDDV_RemoveRow(t_UIDirDiffView *View,t_UIDDVRow *Row);
 *    void UIDDV_ClearRows(t_UIDirDiffView *View);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Row [I] -- The row to remove (along with its children)
 *
 * FUNCTION:
 *    Removes rows.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    UIDDV_AddRow()
 ******************************************************************************/
void UIDDV_RemoveRow(t_UIDirDiffView *View,t_UIDDVRow *Row)
{
    QTDirDiffView *V=DDV(View);
    QTreeWidgetItem *Items[UIDDV_MAX_PANES];
    int p;

    V->Syncing=true;
    for(p=0;p<UIDDV_MAX_PANES;p++)
        Items[p]=Row->Items[p];
    V->FreeRowStructs(Items[0]);
    for(p=0;p<UIDDV_MAX_PANES;p++)
        delete Items[p];
    V->Syncing=false;
}

void UIDDV_ClearRows(t_UIDirDiffView *View)
{
    QTDirDiffView *V=DDV(View);
    int r;
    int p;

    V->Syncing=true;
    for(r=0;r<V->Tree[0]->topLevelItemCount();r++)
        V->FreeRowStructs(V->Tree[0]->topLevelItem(r));
    for(p=0;p<UIDDV_MAX_PANES;p++)
        V->Tree[p]->clear();
    V->Syncing=false;
}

/*******************************************************************************
 * NAME:
 *    UIDDV_SetRowCell
 *
 * SYNOPSIS:
 *    void UIDDV_SetRowCell(t_UIDirDiffView *View,t_UIDDVRow *Row,int Pane,
 *          const struct UIDDVCell &Cell);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Row [I] -- The row
 *    Pane [I] -- The pane
 *    Cell [I] -- What to show
 *
 * FUNCTION:
 *    Sets what a row shows in one pane.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIDDV_SetRowCell(t_UIDirDiffView *View,t_UIDDVRow *Row,int Pane,
        const struct UIDDVCell &Cell)
{
    QTDirDiffView *V=DDV(View);
    QTreeWidgetItem *Item;
    QFont Font;
    QColor Color;
    QIcon Icon;
    bool HaveColor;
    int c;

    if(Pane<0 || Pane>=UIDDV_MAX_PANES)
        return;
    Item=Row->Items[Pane];
    Item->setText(COL_NAME,QString::fromStdString(Cell.Text));
    Item->setData(COL_NAME,ROLE_STATE,(int)Cell.State);
    Item->setToolTip(COL_NAME,QString::fromStdString(Cell.Text));

    if(Cell.Kind==e_UIDDVRowKind_Error && !Cell.Text.empty())
        Icon=QTIcon(e_QTIcon_Warning);
    else if(Cell.Kind!=e_UIDDVRowKind_Entry)
        Icon=QIcon();
    else if(Cell.Marked)
        Icon=QTIcon(e_QTIcon_Marked);
    else if(Cell.IsLink)
        Icon=QTIcon(e_QTIcon_Link);
    else if(Cell.IsDir)
        Icon=QTIcon(e_QTIcon_Folder);
    else if(Cell.State!=e_FileState_NonExist)
        Icon=QTIcon(e_QTIcon_File);
    Item->setIcon(COL_NAME,Icon);

    if(Cell.Kind==e_UIDDVRowKind_Entry && Cell.State!=e_FileState_NonExist)
    {
        Item->setText(COL_SIZE,(Cell.Size>=0 && !Cell.IsDir)?
                FormatSize(Cell.Size):"");
        Item->setText(COL_MTIME,Cell.MTime>0?QDateTime::fromMSecsSinceEpoch(
                (qint64)(Cell.MTime*1000)).toString("yyyy-MM-dd hh:mm:ss"):
                "");
        Item->setText(COL_PERMS,FormatPerms(Cell.Perms));
    }
    else
    {
        Item->setText(COL_SIZE,"");
        Item->setText(COL_MTIME,"");
        Item->setText(COL_PERMS,"");
    }

    Font=V->Tree[Pane]->font();
    QTColor_StateFont(Cell.State,Font);
    Color=QTColor_StateText(Cell.State,HaveColor);
    for(c=0;c<COL_COUNT;c++)
    {
        Item->setFont(c,Font);
        if(HaveColor)
            Item->setForeground(c,Color);
        else
            Item->setData(c,Qt::ForegroundRole,QVariant());
    }
}

/*******************************************************************************
 * NAME:
 *    UIDDV_ExpandRow
 *
 * SYNOPSIS:
 *    void UIDDV_ExpandRow(t_UIDirDiffView *View,t_UIDDVRow *Row,
 *          bool Expand);
 *    void UIDDV_ExpandAll(t_UIDirDiffView *View,bool Expand);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Row [I] -- The row
 *    Expand [I] -- Expand (true) or collapse (false)
 *
 * FUNCTION:
 *    Expands / collapses rows in all trees.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIDDV_ExpandRow(t_UIDirDiffView *View,t_UIDDVRow *Row,bool Expand)
{
    QTDirDiffView *V=DDV(View);
    int p;

    V->Syncing=true;
    for(p=0;p<UIDDV_MAX_PANES;p++)
        Row->Items[p]->setExpanded(Expand);
    V->Syncing=false;
}

void UIDDV_ExpandAll(t_UIDirDiffView *View,bool Expand)
{
    QTDirDiffView *V=DDV(View);
    int p;

    V->Syncing=true;
    for(p=0;p<UIDDV_MAX_PANES;p++)
    {
        if(Expand)
            V->Tree[p]->expandAll();
        else
            V->Tree[p]->collapseAll();
    }
    V->Syncing=false;
}

/*******************************************************************************
 * NAME:
 *    UIDDV_SetCurrentRow
 *
 * SYNOPSIS:
 *    void UIDDV_SetCurrentRow(t_UIDirDiffView *View,t_UIDDVRow *Row);
 *    std::vector<uintptr_t> UIDDV_GetSelectedRows(t_UIDirDiffView *View);
 *    uintptr_t UIDDV_GetCurrentRow(t_UIDirDiffView *View);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Row [I] -- The row to make current
 *
 * FUNCTION:
 *    Selection functions.  Rows are given by their RowID.
 *
 * RETURNS:
 *    The selected rows / the current row (0 for none).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIDDV_SetCurrentRow(t_UIDirDiffView *View,t_UIDDVRow *Row)
{
    QTDirDiffView *V=DDV(View);
    int Pane;

    Pane=V->FocusedPane();
    V->Tree[Pane]->setCurrentItem(Row->Items[Pane]);
}

std::vector<uintptr_t> UIDDV_GetSelectedRows(t_UIDirDiffView *View)
{
    QTDirDiffView *V=DDV(View);
    std::vector<uintptr_t> Ret;
    struct UIDDVRow *Row;
    int Pane;

    Pane=V->FocusedPane();
    for(QTreeWidgetItemIterator It(V->Tree[Pane],
            QTreeWidgetItemIterator::Selected);*It;++It)
    {
        Row=QTDirDiffView::RowOf(*It);
        if(Row!=nullptr)
            Ret.push_back(Row->RowID);
    }
    return Ret;
}

uintptr_t UIDDV_GetCurrentRow(t_UIDirDiffView *View)
{
    QTDirDiffView *V=DDV(View);
    struct UIDDVRow *Row;

    Row=QTDirDiffView::RowOf(V->Tree[V->FocusedPane()]->currentItem());
    return Row==nullptr?0:Row->RowID;
}

/*******************************************************************************
 * NAME:
 *    UIDDV_GetFocusedPane
 *
 * SYNOPSIS:
 *    int UIDDV_GetFocusedPane(t_UIDirDiffView *View);
 *    void UIDDV_FocusPane(t_UIDirDiffView *View,int Pane);
 *    void UIDDV_MoveToChange(t_UIDirDiffView *View,int Direction);
 *    void UIDDV_StartFind(t_UIDirDiffView *View);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Pane [I] -- The pane to focus
 *    Direction [I] -- 1 = next change, -1 = previous change
 *
 * FUNCTION:
 *    Focus / navigation functions.
 *
 * RETURNS:
 *    The focused pane.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
int UIDDV_GetFocusedPane(t_UIDirDiffView *View)
{
    return DDV(View)->FocusedPane();
}

void UIDDV_FocusPane(t_UIDirDiffView *View,int Pane)
{
    if(Pane<0 || Pane>=DDV(View)->NumPanes)
        return;
    DDV(View)->Tree[Pane]->setFocus();
}

void UIDDV_MoveToChange(t_UIDirDiffView *View,int Direction)
{
    DDV(View)->MoveToChange(Direction);
}

void UIDDV_StartFind(t_UIDirDiffView *View)
{
    DDV(View)->StartFind();
}

/*******************************************************************************
 * NAME:
 *    UIDDV_ShowMessage
 *
 * SYNOPSIS:
 *    void UIDDV_ShowMessage(t_UIDirDiffView *View,
 *          const struct UIMessage &Msg);
 *    void UIDDV_ClearMessage(t_UIDirDiffView *View,int MsgID);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Msg [I] -- The message to show
 *    MsgID [I] -- The message to remove
 *
 * FUNCTION:
 *    Message bar functions.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIDDV_ShowMessage(t_UIDirDiffView *View,const struct UIMessage &Msg)
{
    DDV(View)->MsgBar->ShowMessage(Msg);
}

void UIDDV_ClearMessage(t_UIDirDiffView *View,int MsgID)
{
    DDV(View)->MsgBar->ClearMessage(MsgID);
}

/*******************************************************************************
 * NAME:
 *    FormatSize
 *
 * SYNOPSIS:
 *    static QString FormatSize(int64_t Size);
 *
 * PARAMETERS:
 *    Size [I] -- A file size in bytes
 *
 * FUNCTION:
 *    Formats a size for people to read (1.2 kB, 3.4 MB...).
 *
 * RETURNS:
 *    The formatted size.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static QString FormatSize(int64_t Size)
{
    static const char *Units[]={"B","kB","MB","GB","TB"};
    double Val;
    int u;

    if(Size<1000)
        return QString("%1 B").arg(Size);
    Val=Size;
    u=0;
    while(Val>=1000 && u<4)
    {
        Val/=1000;
        u++;
    }
    return QString("%1 %2").arg(Val,0,'f',1).arg(Units[u]);
}

/*******************************************************************************
 * NAME:
 *    FormatPerms
 *
 * SYNOPSIS:
 *    static QString FormatPerms(uint32_t Perms);
 *
 * PARAMETERS:
 *    Perms [I] -- Unix permission bits
 *
 * FUNCTION:
 *    Formats permissions as "rwxr-xr-x".
 *
 * RETURNS:
 *    The formatted permissions.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static QString FormatPerms(uint32_t Perms)
{
    static const char Chars[]="rwxrwxrwx";
    QString Ret;
    int b;

    for(b=0;b<9;b++)
        Ret+=(Perms&(1<<(8-b)))?QChar(Chars[b]):QChar('-');
    return Ret;
}
