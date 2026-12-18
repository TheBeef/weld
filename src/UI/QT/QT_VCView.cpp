/*******************************************************************************
 * FILENAME:
 *    QT_VCView.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Qt version of the version control view API
 *    (UIVCView.h).  The layout comes from Forms/VCView.ui.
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
#include "UI/QT/QT_VCView.h"
#include "UI/QT/QT_Icons.h"
#include "UI/QT/QT_FolderDialog.h"
#include "UI/QT/QT_Colors.h"
#include "ui_VCView.h"
#include <QApplication>
#include <QFileDialog>
#include <QHeaderView>
#include <QMenu>
#include <QScrollBar>
#include <QTreeWidgetItemIterator>

/*** DEFINES                  ***/
#define ROLE_ROW            (Qt::UserRole)
#define ROLE_STATE          (Qt::UserRole+1)

#define COL_NAME            0
#define COL_LOCATION        1
#define COL_STATUS          2
#define COL_EXTRA           3
#define COL_COUNT           4

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/
struct UIVCVRow
{
    QTreeWidgetItem *Item;
};

/*** FUNCTION PROTOTYPES      ***/
static QTVCView *VCV(t_UIVCView *View);
static uintptr_t RowIDOf(QTreeWidgetItem *Item);

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    VCV
 *
 * SYNOPSIS:
 *    static QTVCView *VCV(t_UIVCView *View);
 *    static uintptr_t RowIDOf(QTreeWidgetItem *Item);
 *
 * PARAMETERS:
 *    View [I] -- The UI handle
 *    Item [I] -- A tree item
 *
 * FUNCTION:
 *    VCV() converts a handle into the Qt view.  RowIDOf() gets the row ID
 *    stored in an item.
 *
 * RETURNS:
 *    The Qt view / the row ID (0 for none).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static QTVCView *VCV(t_UIVCView *View)
{
    return reinterpret_cast<QTVCView *>(View);
}

static uintptr_t RowIDOf(QTreeWidgetItem *Item)
{
    if(Item==nullptr)
        return 0;
    return Item->data(COL_NAME,ROLE_ROW).value<quintptr>();
}

/*******************************************************************************
 * NAME:
 *    QTVCView::QTVCView
 *
 * SYNOPSIS:
 *    QTVCView::QTVCView(QTMainWindow *Win,uintptr_t NewID);
 *    QTVCView::~QTVCView();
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
 *    UIVCV_Alloc()
 ******************************************************************************/
QTVCView::QTVCView(QTMainWindow *Win,uintptr_t NewID) : QWidget(nullptr),
        ui(new Ui::VCView)
{
    ID=NewID;
    MainWin=Win;
    Updating=false;
    ui->setupUi(this);

    MsgBar=new QTMessageBar(this);
    ui->MainLayout->insertWidget(1,MsgBar);
    connect(MsgBar,&QTMessageBar::ButtonClicked,this,[this](int MsgID,
            int Button)
    {
        struct UIVCVEvent Event;
        Event.EventType=e_UIVCVEvent_MessageButton;
        Event.Info.Msg.MsgID=MsgID;
        Event.Info.Msg.Button=Button;
        SendEvent(Event);
    });

    ui->Tree->header()->setStretchLastSection(true);
    ui->Tree->header()->setSectionResizeMode(COL_NAME,
            QHeaderView::Interactive);
    ui->Tree->setColumnWidth(COL_NAME,300);
    ui->Tree->setContextMenuPolicy(Qt::CustomContextMenu);
    ui->Splitter->setStretchFactor(0,3);
    ui->Splitter->setStretchFactor(1,1);
    ui->Console->setFont(QFont("Monospace"));

    connect(ui->Tree,&QTreeWidget::itemActivated,this,[this](
            QTreeWidgetItem *Item,int)
    {
        struct UIVCVEvent Event;
        Event.EventType=e_UIVCVEvent_RowActivated;
        Event.Info.RowID=RowIDOf(Item);
        SendEvent(Event);
    });
    connect(ui->Tree,&QTreeWidget::itemSelectionChanged,this,[this]()
    {
        struct UIVCVEvent Event;
        Event.EventType=e_UIVCVEvent_SelectionChanged;
        SendEvent(Event);
    });
    connect(ui->Tree,&QWidget::customContextMenuRequested,this,
            [this](const QPoint &Pos)
    {
        static const e_CmdType Cmds[]=
        {
            e_Cmd_VCCompare,e_CmdMAX,e_Cmd_VCCommit,e_Cmd_VCUpdate,
            e_Cmd_VCPush,e_CmdMAX,e_Cmd_VCAdd,e_Cmd_VCRemove,
            e_Cmd_VCRevert,e_Cmd_VCResolve,e_Cmd_VCUnstage,e_CmdMAX,
            e_Cmd_OpenExternal,e_Cmd_CopyFullPath,
        };
        QMenu Menu;
        unsigned int c;
        for(c=0;c<sizeof(Cmds)/sizeof(Cmds[0]);c++)
        {
            if(Cmds[c]==e_CmdMAX)
                Menu.addSeparator();
            else if(MainWin->GetAction(Cmds[c])!=nullptr)
                Menu.addAction(MainWin->GetAction(Cmds[c]));
        }
        Menu.exec(ui->Tree->viewport()->mapToGlobal(Pos));
    });
    connect(ui->Browse,&QToolButton::clicked,this,[this]()
    {
        struct UIVCVEvent Event;
        QString Dir;
        std::string Str;
        Dir=QTGetFolder(this,"Select Folder",ui->Location->text());
        if(Dir.isEmpty())
            return;
        Str=Dir.toStdString();
        Event.EventType=e_UIVCVEvent_LocationChanged;
        Event.Info.Text=Str.c_str();
        SendEvent(Event);
    });
    connect(ui->VCCombo,&QComboBox::currentTextChanged,this,[this](
            const QString &Text)
    {
        struct UIVCVEvent Event;
        std::string Str;
        if(Updating || Text.isEmpty())
            return;
        Str=Text.toStdString();
        Event.EventType=e_UIVCVEvent_VCChanged;
        Event.Info.Text=Str.c_str();
        SendEvent(Event);
    });
}

QTVCView::~QTVCView()
{
    ClearRows();
    delete ui;
}

/*******************************************************************************
 * NAME:
 *    QTVCView::SendEvent
 *
 * SYNOPSIS:
 *    void QTVCView::SendEvent(struct UIVCVEvent &Event);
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
void QTVCView::SendEvent(struct UIVCVEvent &Event)
{
    Event.ID=ID;
    Event.View=reinterpret_cast<t_UIVCView *>(this);
    VCV_Event(&Event);
}

/*******************************************************************************
 * NAME:
 *    QTVCView::ClearRows
 *
 * SYNOPSIS:
 *    void QTVCView::ClearRows(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Removes all the rows.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void QTVCView::ClearRows(void)
{
    int r;

    ui->Tree->blockSignals(true);
    ui->Tree->clear();
    ui->Tree->blockSignals(false);
    for(r=0;r<Rows.size();r++)
        delete Rows[r];
    Rows.clear();
}

/*******************************************************************************
 * NAME:
 *    UIVCV_Alloc
 *
 * SYNOPSIS:
 *    t_UIVCView *UIVCV_Alloc(t_UIMainWindow *Win,uintptr_t ID);
 *    void UIVCV_Free(t_UIVCView *View);
 *    t_UITabContent *UIVCV_GetTabContent(t_UIVCView *View);
 *
 * PARAMETERS:
 *    Win [I] -- The main window
 *    ID [I] -- The ID to send back with events
 *    View [I] -- The view
 *
 * FUNCTION:
 *    Makes / frees a version control view and gets what to put in a tab.
 *
 * RETURNS:
 *    The new view (NULL on error) / the tab content.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
t_UIVCView *UIVCV_Alloc(t_UIMainWindow *Win,uintptr_t ID)
{
    QTVCView *View;

    try
    {
        View=new QTVCView(QTMW_FromUI(Win),ID);
    }
    catch(...)
    {
        return NULL;
    }
    return reinterpret_cast<t_UIVCView *>(View);
}

void UIVCV_Free(t_UIVCView *View)
{
    /* Anything the widgets send while they are being deleted must not
       reach the doc (which is being deleted too) */
    VCV(View)->ID=0;
    delete VCV(View);
}

t_UITabContent *UIVCV_GetTabContent(t_UIVCView *View)
{
    return reinterpret_cast<t_UITabContent *>(static_cast<QWidget *>(
            VCV(View)));
}

/*******************************************************************************
 * NAME:
 *    UIVCV_SetLocation
 *
 * SYNOPSIS:
 *    void UIVCV_SetLocation(t_UIVCView *View,const char *Location);
 *    void UIVCV_SetVCList(t_UIVCView *View,
 *          const std::vector<std::string> &Names,int Current);
 *    void UIVCV_ShowConsole(t_UIVCView *View,bool Show);
 *    void UIVCV_AddConsoleText(t_UIVCView *View,e_UIVCVConsoleType Type,
 *          const std::string &Text);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Location [I] -- The folder being shown
 *    Names [I] -- The version control systems that can be used here
 *    Current [I] -- The one being used (-1 for none)
 *    Show [I] -- Show the console
 *    Type [I] -- The type of console text (changes the colour)
 *    Text [I] -- The text to add
 *
 * FUNCTION:
 *    Header / console functions.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIVCV_SetLocation(t_UIVCView *View,const char *Location)
{
    VCV(View)->ui->Location->setText(QString::fromUtf8(Location));
}

void UIVCV_SetVCList(t_UIVCView *View,const std::vector<std::string> &Names,
        int Current)
{
    QTVCView *V=VCV(View);
    unsigned int r;

    V->Updating=true;
    V->ui->VCCombo->clear();
    for(r=0;r<Names.size();r++)
        V->ui->VCCombo->addItem(QString::fromStdString(Names[r]));
    V->ui->VCCombo->setCurrentIndex(Current);
    V->Updating=false;
}

void UIVCV_ShowConsole(t_UIVCView *View,bool Show)
{
    VCV(View)->ui->Console->setVisible(Show);
}

void UIVCV_AddConsoleText(t_UIVCView *View,e_UIVCVConsoleType Type,
        const std::string &Text)
{
    QPlainTextEdit *Con=VCV(View)->ui->Console;
    QTextCursor Cur(Con->document());
    QTextCharFormat Fmt;

    switch(Type)
    {
        case e_UIVCVConsole_Command:
            Fmt.setFontWeight(QFont::Bold);
        break;
        case e_UIVCVConsole_Error:
            Fmt.setForeground(QColor(0xcc,0x00,0x00));
        break;
        case e_UIVCVConsole_Output:
        case e_UIVCVConsoleMAX:
        default:
        break;
    }
    Cur.movePosition(QTextCursor::End);
    Cur.insertText(QString::fromStdString(Text),Fmt);
    Con->verticalScrollBar()->setValue(Con->verticalScrollBar()->maximum());
}

/*******************************************************************************
 * NAME:
 *    UIVCV_AddRow
 *
 * SYNOPSIS:
 *    t_UIVCVRow *UIVCV_AddRow(t_UIVCView *View,t_UIVCVRow *Parent,
 *          uintptr_t RowID);
 *    void UIVCV_SetRow(t_UIVCView *View,t_UIVCVRow *Row,
 *          const struct UIVCVRowInfo &Info);
 *    void UIVCV_ClearRows(t_UIVCView *View);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Parent [I] -- The parent row (NULL for a top level row)
 *    RowID [I] -- An ID to send back with events about this row
 *    Row [I] -- The row
 *    Info [I] -- What to show
 *
 * FUNCTION:
 *    Row functions.
 *
 * RETURNS:
 *    The new row (UIVCV_AddRow()).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
t_UIVCVRow *UIVCV_AddRow(t_UIVCView *View,t_UIVCVRow *Parent,
        uintptr_t RowID)
{
    QTVCView *V=VCV(View);
    struct UIVCVRow *Row;

    Row=new struct UIVCVRow;
    Row->Item=new QTreeWidgetItem;
    Row->Item->setData(COL_NAME,ROLE_ROW,QVariant::fromValue(
            (quintptr)RowID));
    if(Parent==NULL)
        V->ui->Tree->addTopLevelItem(Row->Item);
    else
        Parent->Item->addChild(Row->Item);
    V->Rows.append(Row);
    return Row;
}

void UIVCV_SetRow(t_UIVCView *View,t_UIVCVRow *Row,
        const struct UIVCVRowInfo &Info)
{
    QTVCView *V=VCV(View);
    QTreeWidgetItem *Item=Row->Item;
    QFont Font;
    QColor Color;
    bool HaveColor;
    int c;

    Item->setText(COL_NAME,QString::fromStdString(Info.Name));
    Item->setText(COL_LOCATION,QString::fromStdString(Info.Location));
    Item->setText(COL_STATUS,QString::fromStdString(Info.Status));
    Item->setText(COL_EXTRA,QString::fromStdString(Info.Extra));
    Item->setData(COL_NAME,ROLE_STATE,(int)Info.State);
    if(Info.IsPlaceholder)
        Item->setIcon(COL_NAME,QIcon());
    else if(Info.IsDir)
        Item->setIcon(COL_NAME,QTIcon(e_QTIcon_Folder));
    else
        Item->setIcon(COL_NAME,QTIcon(e_QTIcon_File));

    Font=V->ui->Tree->font();
    QTColor_StateFont(Info.State,Font);
    Color=QTColor_StateText(Info.State,HaveColor);
    for(c=0;c<COL_COUNT;c++)
    {
        Item->setFont(c,Font);
        if(HaveColor)
            Item->setForeground(c,Color);
    }
}

void UIVCV_ClearRows(t_UIVCView *View)
{
    VCV(View)->ClearRows();
}

/*******************************************************************************
 * NAME:
 *    UIVCV_ExpandRow
 *
 * SYNOPSIS:
 *    void UIVCV_ExpandRow(t_UIVCView *View,t_UIVCVRow *Row,bool Expand);
 *    void UIVCV_SetCurrentRow(t_UIVCView *View,t_UIVCVRow *Row);
 *    std::vector<uintptr_t> UIVCV_GetSelectedRows(t_UIVCView *View);
 *    uintptr_t UIVCV_GetCurrentRow(t_UIVCView *View);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Row [I] -- The row
 *    Expand [I] -- Expand (true) or collapse (false)
 *
 * FUNCTION:
 *    Tree navigation / selection functions.
 *
 * RETURNS:
 *    The selected rows / current row (0 for none).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIVCV_ExpandRow(t_UIVCView *View,t_UIVCVRow *Row,bool Expand)
{
    QTreeWidgetItem *Up;

    (void)View;
    Row->Item->setExpanded(Expand);
    if(Expand)
        for(Up=Row->Item->parent();Up!=nullptr;Up=Up->parent())
            Up->setExpanded(true);
}

void UIVCV_SetCurrentRow(t_UIVCView *View,t_UIVCVRow *Row)
{
    VCV(View)->ui->Tree->setCurrentItem(Row->Item);
}

std::vector<uintptr_t> UIVCV_GetSelectedRows(t_UIVCView *View)
{
    std::vector<uintptr_t> Ret;

    for(QTreeWidgetItemIterator It(VCV(View)->ui->Tree,
            QTreeWidgetItemIterator::Selected);*It;++It)
    {
        Ret.push_back(RowIDOf(*It));
    }
    return Ret;
}

uintptr_t UIVCV_GetCurrentRow(t_UIVCView *View)
{
    return RowIDOf(VCV(View)->ui->Tree->currentItem());
}

/*******************************************************************************
 * NAME:
 *    UIVCV_MoveToChange
 *
 * SYNOPSIS:
 *    void UIVCV_MoveToChange(t_UIVCView *View,int Direction);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Direction [I] -- 1 = next change, -1 = previous change
 *
 * FUNCTION:
 *    Selects the next / previous file that has a version control change.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIVCV_MoveToChange(t_UIVCView *View,int Direction)
{
    QTreeWidget *Tree=VCV(View)->ui->Tree;
    QList<QTreeWidgetItem *> All;
    QTreeWidgetItem *Up;
    int State;
    int i;

    for(QTreeWidgetItemIterator It(Tree);*It;++It)
        All.append(*It);
    for(i=All.indexOf(Tree->currentItem())+Direction;i>=0 && i<All.size();
            i+=Direction)
    {
        State=All[i]->data(COL_NAME,ROLE_STATE).toInt();
        if(State<e_FileState_New)
            continue;
        for(Up=All[i]->parent();Up!=nullptr;Up=Up->parent())
            Up->setExpanded(true);
        Tree->clearSelection();
        Tree->setCurrentItem(All[i]);
        Tree->scrollToItem(All[i]);
        return;
    }
    QApplication::beep();
}

/*******************************************************************************
 * NAME:
 *    UIVCV_ShowMessage
 *
 * SYNOPSIS:
 *    void UIVCV_ShowMessage(t_UIVCView *View,const struct UIMessage &Msg);
 *    void UIVCV_ClearMessage(t_UIVCView *View,int MsgID);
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
void UIVCV_ShowMessage(t_UIVCView *View,const struct UIMessage &Msg)
{
    VCV(View)->MsgBar->ShowMessage(Msg);
}

void UIVCV_ClearMessage(t_UIVCView *View,int MsgID)
{
    VCV(View)->MsgBar->ClearMessage(MsgID);
}
