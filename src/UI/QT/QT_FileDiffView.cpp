/*******************************************************************************
 * FILENAME:
 *    QT_FileDiffView.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Qt version of the file comparison view API
 *    (UIFileDiffView.h).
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
#include "UI/QT/QT_FileDiffView.h"
#include "Settings/Settings.h"
#include "ui_FileDiffView.h"
#include <QEvent>
#include <QFontDatabase>
#include <QRegularExpression>
#include <QScrollBar>
#include <QShortcut>
#include <QTextBlock>
#include <QTextDocument>

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/
static QTFileDiffView *FDV(t_UIFileDiffView *View);
static bool PaneOK(t_UIFileDiffView *View,int Pane);

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    FDV
 *
 * SYNOPSIS:
 *    static QTFileDiffView *FDV(t_UIFileDiffView *View);
 *    static bool PaneOK(t_UIFileDiffView *View,int Pane);
 *
 * PARAMETERS:
 *    View [I] -- The UI handle
 *    Pane [I] -- A pane number
 *
 * FUNCTION:
 *    FDV() converts a handle into the Qt view.  PaneOK() checks a pane
 *    number is valid.
 *
 * RETURNS:
 *    The Qt view / true if the pane is valid.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static QTFileDiffView *FDV(t_UIFileDiffView *View)
{
    return reinterpret_cast<QTFileDiffView *>(View);
}

static bool PaneOK(t_UIFileDiffView *View,int Pane)
{
    return View!=NULL && Pane>=0 && Pane<FDV(View)->NumPanes;
}

/*******************************************************************************
 * NAME:
 *    QTFileDiffView::QTFileDiffView
 *
 * SYNOPSIS:
 *    QTFileDiffView::QTFileDiffView(QTMainWindow *Win,uintptr_t NewID);
 *    QTFileDiffView::~QTFileDiffView();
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
 *    UIFDV_Alloc()
 ******************************************************************************/
QTFileDiffView::QTFileDiffView(QTMainWindow *Win,uintptr_t NewID) :
        QWidget(nullptr),ui(new Ui::FileDiffView)
{
    QList<QAction *> Ctx;
    QShortcut *Esc;
    static const e_CmdType CtxCmds[]=
    {
        e_Cmd_PushLeft,e_Cmd_PushRight,e_Cmd_PullLeft,e_Cmd_PullRight,
        e_CmdMAX,
        e_Cmd_CopyLeftUp,e_Cmd_CopyLeftDown,e_Cmd_CopyRightUp,
        e_Cmd_CopyRightDown,e_Cmd_DeleteChange,
        e_CmdMAX,
        e_Cmd_AddSyncPoint,e_Cmd_ClearSyncPoints,
        e_CmdMAX,
        e_Cmd_CopyFullPath,e_Cmd_OpenFolder,
    };
    unsigned int c;
    int p;

    ID=NewID;
    MainWin=Win;
    LastFocus=-1;
    Zoom=0;
    InScroll=false;
    ui->setupUi(this);

    Text[0]=ui->Text0;
    Text[1]=ui->Text1;
    Text[2]=ui->Text2;
    Map[0]=ui->Map0;
    Map[1]=ui->Map1;
    Map[2]=ui->Map2;
    Path[0]=ui->Path0;
    Path[1]=ui->Path1;
    Path[2]=ui->Path2;
    OpenBtn[0]=ui->Open0;
    OpenBtn[1]=ui->Open1;
    OpenBtn[2]=ui->Open2;
    SaveBtn[0]=ui->Save0;
    SaveBtn[1]=ui->Save1;
    SaveBtn[2]=ui->Save2;
    Status[0]=ui->Status0;
    Status[1]=ui->Status1;
    Status[2]=ui->Status2;
    Pane[0]=ui->Pane0;
    Pane[1]=ui->Pane1;
    Pane[2]=ui->Pane2;
    /* The link maps are the splitter's dividers (handle 0 is in front of
       the first pane and is never shown) */
    Link[0]=static_cast<QTFDLinkMap *>(ui->PanesSplitter->handle(1));
    Link[1]=static_cast<QTFDLinkMap *>(ui->PanesSplitter->handle(2));
    NumPanes=2;

    MsgBar=new QTMessageBar(this);
    ui->MainLayout->insertWidget(0,MsgBar);
    connect(MsgBar,&QTMessageBar::ButtonClicked,this,[this](int MsgID,
            int Button)
    {
        struct UIFDVEvent Event;
        Event.EventType=e_UIFDVEvent_MessageButton;
        Event.Pane=-1;
        Event.Info.Msg.MsgID=MsgID;
        Event.Info.Msg.Button=Button;
        SendEvent(Event);
    });

    for(c=0;c<sizeof(CtxCmds)/sizeof(CtxCmds[0]);c++)
    {
        if(CtxCmds[c]==e_CmdMAX)
            Ctx.append(nullptr);
        else if(Win->GetAction(CtxCmds[c])!=nullptr)
            Ctx.append(Win->GetAction(CtxCmds[c]));
    }

    for(p=0;p<UIFDV_MAX_PANES;p++)
    {
        SaveBtn[p]->setEnabled(false);
        Map[p]->SetEditor(Text[p]);
        Text[p]->SetContextActions(Ctx);
        ConnectPane(p);
    }
    Link[0]->Associate(Text[0],Text[1],0);
    Link[1]->Associate(Text[1],Text[2],1);
    for(p=0;p<UIFDV_MAX_PANES-1;p++)
    {
        connect(Link[p],&QTFDLinkMap::ChunkAction,this,[this](int FromPane,
                int ToPane,int StartA,int EndA,int StartB,int EndB,
                int Action)
        {
            struct UIFDVEvent Event;
            Event.EventType=e_UIFDVEvent_ChunkAction;
            Event.Pane=FromPane;
            Event.Info.Chunk.FromPane=FromPane;
            Event.Info.Chunk.ToPane=ToPane;
            Event.Info.Chunk.StartA=StartA;
            Event.Info.Chunk.EndA=EndA;
            Event.Info.Chunk.StartB=StartB;
            Event.Info.Chunk.EndB=EndB;
            Event.Info.Chunk.Action=(e_UIChunkActionType)Action;
            SendEvent(Event);
        });
        connect(Link[p],&QTFDLinkMap::Wheel,this,[this](int Direction)
        {
            struct UIFDVEvent Event;
            Event.EventType=e_UIFDVEvent_LinkMapWheel;
            Event.Pane=-1;
            Event.Info.Direction=Direction;
            SendEvent(Event);
        });
    }

    /* The dividers between the panes are the link maps.  Dragging a link
       map resizes the panes on either side, double clicking it makes the
       panes equal. */
    UserSizedPanes=false;
    for(p=0;p<UIFDV_MAX_PANES;p++)
        ui->PanesSplitter->setStretchFactor(p,1);
    for(p=0;p<UIFDV_MAX_PANES-1;p++)
    {
        connect(Link[p],&QTFDLinkMap::DoubleClicked,this,[this]()
        {
            EqualPaneWidths();
        });
    }
    ui->PanesSplitter->installEventFilter(this);
    connect(ui->PanesSplitter,&QSplitter::splitterMoved,this,[this]()
    {
        UserSizedPanes=true;
    });

    /* Find bar */
    ui->FindBar->hide();
    connect(ui->FindNextBtn,&QPushButton::clicked,this,[this]()
    {
        DoFind(false);
    });
    connect(ui->FindPrev,&QPushButton::clicked,this,[this]()
    {
        DoFind(true);
    });
    connect(ui->FindText,&QLineEdit::returnPressed,this,[this]()
    {
        DoFind(false);
    });
    connect(ui->ReplaceBtn,&QPushButton::clicked,this,[this]()
    {
        DoReplace(false);
    });
    connect(ui->ReplaceAllBtn,&QPushButton::clicked,this,[this]()
    {
        DoReplace(true);
    });
    connect(ui->FindClose,&QToolButton::clicked,ui->FindBar,&QWidget::hide);
    Esc=new QShortcut(QKeySequence(Qt::Key_Escape),ui->FindBar);
    Esc->setContext(Qt::WidgetWithChildrenShortcut);
    connect(Esc,&QShortcut::activated,this,[this]()
    {
        ui->FindBar->hide();
        FindTarget()->setFocus();
    });

    SetNumPanes(2);
}

QTFileDiffView::~QTFileDiffView()
{
    delete ui;
}

/*******************************************************************************
 * NAME:
 *    QTFileDiffView::SendEvent
 *
 * SYNOPSIS:
 *    void QTFileDiffView::SendEvent(struct UIFDVEvent &Event);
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
void QTFileDiffView::SendEvent(struct UIFDVEvent &Event)
{
    Event.ID=ID;
    Event.View=reinterpret_cast<t_UIFileDiffView *>(this);
    FDV_Event(&Event);
}

/*******************************************************************************
 * NAME:
 *    QTFileDiffView::ConnectPane
 *
 * SYNOPSIS:
 *    void QTFileDiffView::ConnectPane(int PaneNum);
 *
 * PARAMETERS:
 *    PaneNum [I] -- The pane to connect
 *
 * FUNCTION:
 *    Connects a pane's widgets to the event handlers.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void QTFileDiffView::ConnectPane(int PaneNum)
{
    QTFDTextEdit *Edit=Text[PaneNum];

    connect(Edit,&QTFDTextEdit::LinesChanged,this,[this,PaneNum](int Start,
            int Added,int Removed)
    {
        struct UIFDVEvent Event;
        Event.EventType=e_UIFDVEvent_TextChanged;
        Event.Pane=PaneNum;
        Event.Info.Text.StartLine=Start;
        Event.Info.Text.LinesAdded=Added;
        Event.Info.Text.LinesRemoved=Removed;
        SendEvent(Event);
    });
    connect(Edit,&QTFDTextEdit::GotFocus,this,[this,PaneNum]()
    {
        struct UIFDVEvent Event;
        LastFocus=PaneNum;
        Event.EventType=e_UIFDVEvent_FocusChanged;
        Event.Pane=PaneNum;
        SendEvent(Event);
    });
    connect(Edit,&QPlainTextEdit::cursorPositionChanged,this,[this,PaneNum]()
    {
        struct UIFDVEvent Event;
        UpdateStatus(PaneNum);
        Event.EventType=e_UIFDVEvent_CursorMoved;
        Event.Pane=PaneNum;
        SendEvent(Event);
    });
    connect(Edit->verticalScrollBar(),&QScrollBar::valueChanged,this,
            [this,PaneNum](int)
    {
        struct UIFDVEvent Event;
        Link[0]->update();
        Link[1]->update();
        if(InScroll)
            return;
        Event.EventType=e_UIFDVEvent_Scrolled;
        Event.Pane=PaneNum;
        SendEvent(Event);
    });
    connect(Edit->horizontalScrollBar(),&QScrollBar::valueChanged,this,
            [this,PaneNum](int Value)
    {
        int p;
        if(InScroll)
            return;
        InScroll=true;
        for(p=0;p<NumPanes;p++)
            if(p!=PaneNum)
                Text[p]->horizontalScrollBar()->setValue(Value);
        InScroll=false;
    });
    connect(Edit->document(),&QTextDocument::modificationChanged,this,
            [this,PaneNum](bool Modified)
    {
        struct UIFDVEvent Event;
        SaveBtn[PaneNum]->setEnabled(Modified);
        Event.EventType=e_UIFDVEvent_ModifiedChanged;
        Event.Pane=PaneNum;
        Event.Info.Modified=Modified;
        SendEvent(Event);
    });
    connect(Edit,&QTFDTextEdit::FilesDropped,this,[this,PaneNum](
            const QStringList &Files)
    {
        struct UIFDVEvent Event;
        std::string File;
        File=Files.first().toStdString();
        Event.EventType=e_UIFDVEvent_FileDropped;
        Event.Pane=PaneNum;
        Event.Info.Path=File.c_str();
        SendEvent(Event);
    });
    connect(OpenBtn[PaneNum],&QToolButton::clicked,this,[this,PaneNum]()
    {
        struct UIFDVEvent Event;
        Event.EventType=e_UIFDVEvent_OpenClicked;
        Event.Pane=PaneNum;
        SendEvent(Event);
    });
    connect(SaveBtn[PaneNum],&QToolButton::clicked,this,[this,PaneNum]()
    {
        struct UIFDVEvent Event;
        Event.EventType=e_UIFDVEvent_SaveClicked;
        Event.Pane=PaneNum;
        SendEvent(Event);
    });
}

/*******************************************************************************
 * NAME:
 *    QTFileDiffView::SetNumPanes
 *
 * SYNOPSIS:
 *    void QTFileDiffView::SetNumPanes(int Panes);
 *
 * PARAMETERS:
 *    Panes [I] -- The number of panes (1-3)
 *
 * FUNCTION:
 *    Shows the right number of panes and link maps.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void QTFileDiffView::SetNumPanes(int Panes)
{
    int p;

    if(Panes<1)
        Panes=1;
    if(Panes>UIFDV_MAX_PANES)
        Panes=UIFDV_MAX_PANES;
    NumPanes=Panes;
    /* The splitter shows / hides the link map in front of each pane */
    for(p=0;p<UIFDV_MAX_PANES;p++)
        Pane[p]->setVisible(p<NumPanes);
    EqualPaneWidths();
}

/*******************************************************************************
 * NAME:
 *    QTFileDiffView::EqualPaneWidths
 *
 * SYNOPSIS:
 *    void QTFileDiffView::EqualPaneWidths(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Moves the dividers so all the visible panes are the same width.  The
 *    panes then stay equal when the window is resized, until the user
 *    drags a divider again.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    QTFileDiffView::eventFilter()
 ******************************************************************************/
void QTFileDiffView::EqualPaneWidths(void)
{
    QSplitter *Splitter;
    QList<int> Sizes;
    int Space;
    int Each;
    int p;

    Splitter=ui->PanesSplitter;
    UserSizedPanes=false;
    if(NumPanes<1)
        return;

    /* The space left for the panes after the dividers (link maps) */
    Space=Splitter->width()-(NumPanes-1)*Splitter->handleWidth();
    Each=Space/NumPanes;
    if(Each<1)
        Each=1;

    for(p=0;p<UIFDV_MAX_PANES;p++)
        Sizes.append(p<NumPanes?Each:0);
    Splitter->setSizes(Sizes);
}

/*******************************************************************************
 * NAME:
 *    QTFileDiffView::eventFilter
 *
 * SYNOPSIS:
 *    bool QTFileDiffView::eventFilter(QObject *Obj,QEvent *Event);
 *
 * PARAMETERS:
 *    Obj [I] -- The object the event is for
 *    Event [I] -- The event
 *
 * FUNCTION:
 *    Watches the pane splitter: when it is resized the panes are kept
 *    equal, unless the user has dragged a divider.
 *
 * RETURNS:
 *    true -- The event was handled (stop it)
 *    false -- Let the event carry on
 *
 * SEE ALSO:
 *    QTFileDiffView::EqualPaneWidths()
 ******************************************************************************/
bool QTFileDiffView::eventFilter(QObject *Obj,QEvent *Event)
{
    if(Event->type()==QEvent::Resize && Obj==ui->PanesSplitter &&
            !UserSizedPanes)
    {
        /* Do it after the splitter has handled the resize */
        QMetaObject::invokeMethod(this,[this]()
        {
            if(!UserSizedPanes)
                EqualPaneWidths();
        },Qt::QueuedConnection);
    }
    return QWidget::eventFilter(Obj,Event);
}

/*******************************************************************************
 * NAME:
 *    QTFileDiffView::ApplySettings
 *
 * SYNOPSIS:
 *    void QTFileDiffView::ApplySettings(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Applies the editor settings (font, tabs, line numbers, etc) to all
 *    the panes.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void QTFileDiffView::ApplySettings(void)
{
    QFont Font;
    QTextOption Opt;
    QStringList Parts;
    int Size;
    int p;

    if(g_Settings.UseSystemFont)
    {
        Font=QFontDatabase::systemFont(QFontDatabase::FixedFont);
    }
    else
    {
        Parts=QString::fromStdString(g_Settings.CustomFont).split(',');
        Font=QFont(Parts.value(0).trimmed());
        Font.setStyleHint(QFont::Monospace);
        Size=Parts.value(1).trimmed().toInt();
        if(Size>0)
            Font.setPointSize(Size);
    }
    if(Font.pointSize()>0)
        Font.setPointSize(qMax(4,Font.pointSize()+Zoom));

    for(p=0;p<UIFDV_MAX_PANES;p++)
    {
        Text[p]->setFont(Font);
        Text[p]->setTabStopDistance(QFontMetricsF(Font).horizontalAdvance(
                ' ')*g_Settings.IndentWidth);
        Text[p]->SetShowLineNumbers(g_Settings.ShowLineNumbers);
        Text[p]->SetHighlightCurrentLine(g_Settings.HighlightCurrentLine);
        Text[p]->SetInsertSpaces(g_Settings.InsertSpacesInsteadOfTabs,
                g_Settings.IndentWidth);
        Text[p]->setLineWrapMode(g_Settings.WrapLines?
                QPlainTextEdit::WidgetWidth:QPlainTextEdit::NoWrap);
        Opt=Text[p]->document()->defaultTextOption();
        Opt.setFlags(g_Settings.ShowWhitespace?
                QTextOption::ShowTabsAndSpaces:QTextOption::Flags());
        Text[p]->document()->setDefaultTextOption(Opt);
        Map[p]->setVisible(g_Settings.ShowOverviewMap);
    }
    for(p=0;p<UIFDV_MAX_PANES-1;p++)
        Link[p]->update();
}

/*******************************************************************************
 * NAME:
 *    QTFileDiffView::UpdateStatus
 *
 * SYNOPSIS:
 *    void QTFileDiffView::UpdateStatus(int PaneNum);
 *
 * PARAMETERS:
 *    PaneNum [I] -- The pane
 *
 * FUNCTION:
 *    Updates the status line under a pane (cursor position, encoding).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void QTFileDiffView::UpdateStatus(int PaneNum)
{
    QTextCursor Cur;
    QString Msg;

    Cur=Text[PaneNum]->textCursor();
    Msg=QString("Ln %1, Col %2").arg(Cur.blockNumber()+1).
            arg(Cur.positionInBlock()+1);
    if(!Info[PaneNum].isEmpty())
        Msg+="    "+Info[PaneNum];
    if(Text[PaneNum]->isReadOnly())
        Msg+="    [Read only]";
    Status[PaneNum]->setText(Msg);
}

/*******************************************************************************
 * NAME:
 *    QTFileDiffView::FindTarget
 *
 * SYNOPSIS:
 *    QTFDTextEdit *QTFileDiffView::FindTarget(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets the pane that find / replace works on (the last focused pane).
 *
 * RETURNS:
 *    The text pane.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
QTFDTextEdit *QTFileDiffView::FindTarget(void)
{
    if(LastFocus>=0 && LastFocus<NumPanes)
        return Text[LastFocus];
    return Text[NumPanes>1?1:0];
}

/*******************************************************************************
 * NAME:
 *    QTFileDiffView::ShowFindBar
 *
 * SYNOPSIS:
 *    void QTFileDiffView::ShowFindBar(bool Replace,const QString &Initial);
 *
 * PARAMETERS:
 *    Replace [I] -- Show the replace controls
 *    Initial [I] -- Text to put in the find box ("" to keep the old text)
 *
 * FUNCTION:
 *    Shows the find bar.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void QTFileDiffView::ShowFindBar(bool Replace,const QString &Initial)
{
    ui->ReplaceLabel->setVisible(Replace);
    ui->ReplaceText->setVisible(Replace);
    ui->ReplaceBtn->setVisible(Replace);
    ui->ReplaceAllBtn->setVisible(Replace);
    ui->FindStatus->setText("");
    if(!Initial.isEmpty() && !Initial.contains(QChar::ParagraphSeparator))
        ui->FindText->setText(Initial);
    ui->FindBar->show();
    ui->FindText->setFocus();
    ui->FindText->selectAll();
}

/*******************************************************************************
 * NAME:
 *    QTFileDiffView::DoFind
 *
 * SYNOPSIS:
 *    bool QTFileDiffView::DoFind(bool Backwards);
 *
 * PARAMETERS:
 *    Backwards [I] -- Search backwards
 *
 * FUNCTION:
 *    Finds the next match in the find target pane.
 *
 * RETURNS:
 *    true -- A match was found (and selected)
 *    false -- No match
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool QTFileDiffView::DoFind(bool Backwards)
{
    QTFDTextEdit *Edit;
    QTextDocument::FindFlags Flags;
    QTextCursor Found;
    QTextCursor Start;
    QRegularExpression RE;
    QString Needle;

    Needle=ui->FindText->text();
    if(Needle.isEmpty())
        return false;
    Edit=FindTarget();
    if(Backwards)
        Flags|=QTextDocument::FindBackward;
    if(ui->MatchCase->isChecked())
        Flags|=QTextDocument::FindCaseSensitively;
    if(ui->WholeWord->isChecked())
        Flags|=QTextDocument::FindWholeWords;

    if(ui->RegEx->isChecked())
    {
        RE=QRegularExpression(Needle,ui->MatchCase->isChecked()?
                QRegularExpression::NoPatternOption:
                QRegularExpression::CaseInsensitiveOption);
        if(!RE.isValid())
        {
            ui->FindStatus->setText("Invalid regular expression");
            return false;
        }
    }

    Start=Edit->textCursor();
    if(ui->RegEx->isChecked())
        Found=Edit->document()->find(RE,Start,Flags);
    else
        Found=Edit->document()->find(Needle,Start,Flags);
    if(Found.isNull() && ui->WrapAround->isChecked())
    {
        Start=QTextCursor(Edit->document());
        if(Backwards)
            Start.movePosition(QTextCursor::End);
        if(ui->RegEx->isChecked())
            Found=Edit->document()->find(RE,Start,Flags);
        else
            Found=Edit->document()->find(Needle,Start,Flags);
        if(!Found.isNull())
            ui->FindStatus->setText("Wrapped");
    }
    else
    {
        ui->FindStatus->setText("");
    }
    if(Found.isNull())
    {
        ui->FindStatus->setText("Phrase not found");
        return false;
    }
    Edit->setTextCursor(Found);
    Edit->ensureCursorVisible();
    return true;
}

/*******************************************************************************
 * NAME:
 *    QTFileDiffView::DoReplace
 *
 * SYNOPSIS:
 *    void QTFileDiffView::DoReplace(bool All);
 *
 * PARAMETERS:
 *    All [I] -- Replace every match (otherwise just the selected one)
 *
 * FUNCTION:
 *    Replaces the selected match (and finds the next one), or replaces all
 *    matches.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    QTFileDiffView::DoFind()
 ******************************************************************************/
void QTFileDiffView::DoReplace(bool All)
{
    QTFDTextEdit *Edit;
    QTextCursor Cur;
    QString With;
    bool Wrap;
    int Count;

    Edit=FindTarget();
    if(Edit->isReadOnly())
        return;
    With=ui->ReplaceText->text();
    if(!All)
    {
        Cur=Edit->textCursor();
        if(Cur.hasSelection())
            Cur.insertText(With);
        DoFind(false);
        return;
    }

    Wrap=ui->WrapAround->isChecked();
    ui->WrapAround->setChecked(false);
    Cur=QTextCursor(Edit->document());
    Edit->setTextCursor(Cur);
    Cur.beginEditBlock();
    Count=0;
    while(DoFind(false))
    {
        Edit->textCursor().insertText(With);
        Count++;
    }
    Cur.endEditBlock();
    ui->WrapAround->setChecked(Wrap);
    ui->FindStatus->setText(QString("Replaced %1").arg(Count));
}

/*******************************************************************************
 * NAME:
 *    UIFDV_Alloc
 *
 * SYNOPSIS:
 *    t_UIFileDiffView *UIFDV_Alloc(t_UIMainWindow *Win,uintptr_t ID);
 *    void UIFDV_Free(t_UIFileDiffView *View);
 *    t_UITabContent *UIFDV_GetTabContent(t_UIFileDiffView *View);
 *
 * PARAMETERS:
 *    Win [I] -- The main window the view will be in
 *    ID [I] -- The ID to send back with events
 *    View [I] -- The view
 *
 * FUNCTION:
 *    Makes / frees a file comparison view and gets what to put in a tab.
 *
 * RETURNS:
 *    The new view (NULL on error) / the tab content.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
t_UIFileDiffView *UIFDV_Alloc(t_UIMainWindow *Win,uintptr_t ID)
{
    QTFileDiffView *View;

    try
    {
        View=new QTFileDiffView(QTMW_FromUI(Win),ID);
    }
    catch(...)
    {
        return NULL;
    }
    return reinterpret_cast<t_UIFileDiffView *>(View);
}

void UIFDV_Free(t_UIFileDiffView *View)
{
    /* Anything the widgets send while they are being deleted must not
       reach the doc (which is being deleted too) */
    FDV(View)->ID=0;
    delete FDV(View);
}

t_UITabContent *UIFDV_GetTabContent(t_UIFileDiffView *View)
{
    return reinterpret_cast<t_UITabContent *>(static_cast<QWidget *>(
            FDV(View)));
}

/*******************************************************************************
 * NAME:
 *    UIFDV_SetNumPanes
 *
 * SYNOPSIS:
 *    void UIFDV_SetNumPanes(t_UIFileDiffView *View,int Panes);
 *    void UIFDV_EqualPaneWidths(t_UIFileDiffView *View);
 *    void UIFDV_ApplySettings(t_UIFileDiffView *View);
 *    void UIFDV_Zoom(t_UIFileDiffView *View,int Delta);
 *    void UIFDV_Redraw(t_UIFileDiffView *View);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Panes [I] -- The number of panes
 *    Delta [I] -- Font size change (0 to reset)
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
void UIFDV_SetNumPanes(t_UIFileDiffView *View,int Panes)
{
    FDV(View)->SetNumPanes(Panes);
}

void UIFDV_EqualPaneWidths(t_UIFileDiffView *View)
{
    FDV(View)->EqualPaneWidths();
}

void UIFDV_ApplySettings(t_UIFileDiffView *View)
{
    FDV(View)->ApplySettings();
}

void UIFDV_Zoom(t_UIFileDiffView *View,int Delta)
{
    if(Delta==0)
        FDV(View)->Zoom=0;
    else
        FDV(View)->Zoom+=Delta;
    FDV(View)->ApplySettings();
}

void UIFDV_Redraw(t_UIFileDiffView *View)
{
    QTFileDiffView *V=FDV(View);
    int p;

    for(p=0;p<V->NumPanes;p++)
    {
        V->Text[p]->viewport()->update();
        V->Map[p]->update();
    }
    V->Link[0]->update();
    V->Link[1]->update();
}

/*******************************************************************************
 * NAME:
 *    UIFDV_SetPaneLabel
 *
 * SYNOPSIS:
 *    void UIFDV_SetPaneLabel(t_UIFileDiffView *View,int Pane,
 *          const char *Label,const char *ToolTip);
 *    void UIFDV_SetPaneInfo(t_UIFileDiffView *View,int Pane,
 *          const char *Info);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Pane [I] -- The pane
 *    Label [I] -- The label above the pane
 *    ToolTip [I] -- The tool tip for the label
 *    Info [I] -- Extra info for the status line (encoding, etc)
 *
 * FUNCTION:
 *    Sets the text around a pane.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIFDV_SetPaneLabel(t_UIFileDiffView *View,int Pane,const char *Label,
        const char *ToolTip)
{
    if(!PaneOK(View,Pane))
        return;
    FDV(View)->Path[Pane]->setText(QString::fromUtf8(Label));
    FDV(View)->Path[Pane]->setCursorPosition(0);
    FDV(View)->Path[Pane]->setToolTip(QString::fromUtf8(ToolTip));
}

void UIFDV_SetPaneInfo(t_UIFileDiffView *View,int Pane,const char *Info)
{
    if(!PaneOK(View,Pane))
        return;
    FDV(View)->Info[Pane]=QString::fromUtf8(Info);
    FDV(View)->UpdateStatus(Pane);
}

/*******************************************************************************
 * NAME:
 *    UIFDV_SetPaneReadOnly
 *
 * SYNOPSIS:
 *    void UIFDV_SetPaneReadOnly(t_UIFileDiffView *View,int Pane,
 *          bool ReadOnly);
 *    bool UIFDV_GetPaneReadOnly(t_UIFileDiffView *View,int Pane);
 *    void UIFDV_SetPaneModified(t_UIFileDiffView *View,int Pane,
 *          bool Modified);
 *    bool UIFDV_GetPaneModified(t_UIFileDiffView *View,int Pane);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Pane [I] -- The pane
 *    ReadOnly [I] -- Stop the user from editing the pane
 *    Modified [I] -- The modified flag
 *
 * FUNCTION:
 *    Pane state.
 *
 * RETURNS:
 *    The state (Get functions).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIFDV_SetPaneReadOnly(t_UIFileDiffView *View,int Pane,bool ReadOnly)
{
    if(!PaneOK(View,Pane))
        return;
    FDV(View)->Text[Pane]->setReadOnly(ReadOnly);
    FDV(View)->UpdateStatus(Pane);
    FDV(View)->Link[0]->update();
    FDV(View)->Link[1]->update();
}

bool UIFDV_GetPaneReadOnly(t_UIFileDiffView *View,int Pane)
{
    if(!PaneOK(View,Pane))
        return true;
    return FDV(View)->Text[Pane]->isReadOnly();
}

void UIFDV_SetPaneModified(t_UIFileDiffView *View,int Pane,bool Modified)
{
    if(!PaneOK(View,Pane))
        return;
    FDV(View)->Text[Pane]->document()->setModified(Modified);
    FDV(View)->SaveBtn[Pane]->setEnabled(Modified);
}

bool UIFDV_GetPaneModified(t_UIFileDiffView *View,int Pane)
{
    if(!PaneOK(View,Pane))
        return false;
    return FDV(View)->Text[Pane]->document()->isModified();
}

/*******************************************************************************
 * NAME:
 *    UIFDV_SetText
 *
 * SYNOPSIS:
 *    void UIFDV_SetText(t_UIFileDiffView *View,int Pane,
 *          const std::string &Text);
 *    void UIFDV_ReplaceAllText(t_UIFileDiffView *View,int Pane,
 *          const std::string &Text);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Pane [I] -- The pane
 *    Text [I] -- The new text
 *
 * FUNCTION:
 *    SetText() loads new text (no undo, no change event, not modified).
 *    ReplaceAllText() replaces the text as an edit that can be undone.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIFDV_SetText(t_UIFileDiffView *View,int Pane,const std::string &Text)
{
    if(!PaneOK(View,Pane))
        return;
    FDV(View)->Text[Pane]->SetTextNoEvents(QString::fromStdString(Text));
    FDV(View)->UpdateStatus(Pane);
}

void UIFDV_ReplaceAllText(t_UIFileDiffView *View,int Pane,
        const std::string &Text)
{
    QTextCursor Cur;

    if(!PaneOK(View,Pane))
        return;
    Cur=QTextCursor(FDV(View)->Text[Pane]->document());
    Cur.beginEditBlock();
    Cur.select(QTextCursor::Document);
    Cur.insertText(QString::fromStdString(Text));
    Cur.endEditBlock();
}

/*******************************************************************************
 * NAME:
 *    UIFDV_GetText
 *
 * SYNOPSIS:
 *    std::string UIFDV_GetText(t_UIFileDiffView *View,int Pane);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Pane [I] -- The pane
 *
 * FUNCTION:
 *    Gets all the text in a pane.
 *
 * RETURNS:
 *    The text (UTF-8, "\n" line endings).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
std::string UIFDV_GetText(t_UIFileDiffView *View,int Pane)
{
    QTextBlock Block;
    QString Ret;
    bool First;

    if(!PaneOK(View,Pane))
        return "";
    First=true;
    for(Block=FDV(View)->Text[Pane]->document()->begin();Block.isValid();
            Block=Block.next())
    {
        if(!First)
            Ret+='\n';
        Ret+=Block.text();
        First=false;
    }
    return Ret.toStdString();
}

/*******************************************************************************
 * NAME:
 *    UIFDV_GetLineCount
 *
 * SYNOPSIS:
 *    int UIFDV_GetLineCount(t_UIFileDiffView *View,int Pane);
 *    std::string UIFDV_GetLineText(t_UIFileDiffView *View,int Pane,
 *          int Line);
 *    std::string UIFDV_GetLinesText(t_UIFileDiffView *View,int Pane,
 *          int StartLine,int EndLine);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Pane [I] -- The pane
 *    Line [I] -- The line
 *    StartLine [I] -- The first line
 *    EndLine [I] -- One past the last line
 *
 * FUNCTION:
 *    Gets lines of text.  GetLinesText() includes the line breaks (from
 *    the start of StartLine to the start of EndLine or the end of the
 *    text).
 *
 * RETURNS:
 *    The line count / text.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
int UIFDV_GetLineCount(t_UIFileDiffView *View,int Pane)
{
    if(!PaneOK(View,Pane))
        return 0;
    return FDV(View)->Text[Pane]->document()->blockCount();
}

std::string UIFDV_GetLineText(t_UIFileDiffView *View,int Pane,int Line)
{
    if(!PaneOK(View,Pane))
        return "";
    return FDV(View)->Text[Pane]->LineText(Line).toStdString();
}

std::string UIFDV_GetLinesText(t_UIFileDiffView *View,int Pane,int StartLine,
        int EndLine)
{
    QTFDTextEdit *Edit;
    QTextCursor Cur;

    if(!PaneOK(View,Pane))
        return "";
    Edit=FDV(View)->Text[Pane];
    Cur=QTextCursor(Edit->document());
    Cur.setPosition(Edit->LineStartPos(StartLine));
    Cur.setPosition(Edit->LineStartPos(EndLine),QTextCursor::KeepAnchor);
    return Cur.selectedText().replace(QChar::ParagraphSeparator,'\n').
            toStdString();
}

/*******************************************************************************
 * NAME:
 *    UIFDV_InsertAtLine
 *
 * SYNOPSIS:
 *    void UIFDV_InsertAtLine(t_UIFileDiffView *View,int Pane,int Line,
 *          const std::string &Text);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Pane [I] -- The pane
 *    Line [I] -- The line to insert before.  If this is past the end of the
 *                text then the text is added at the end after a new line
 *                break.
 *    Text [I] -- The text to insert
 *
 * FUNCTION:
 *    Inserts text at the start of a line.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    UIFDV_DeleteLines()
 ******************************************************************************/
void UIFDV_InsertAtLine(t_UIFileDiffView *View,int Pane,int Line,
        const std::string &Text)
{
    QTFDTextEdit *Edit;
    QTextCursor Cur;
    QString Insert;

    if(!PaneOK(View,Pane))
        return;
    Edit=FDV(View)->Text[Pane];
    Insert=QString::fromStdString(Text);
    if(Line>=Edit->document()->blockCount())
        Insert="\n"+Insert;
    Cur=QTextCursor(Edit->document());
    Cur.setPosition(Edit->LineStartPos(Line));
    Cur.insertText(Insert);
}

/*******************************************************************************
 * NAME:
 *    UIFDV_DeleteLines
 *
 * SYNOPSIS:
 *    void UIFDV_DeleteLines(t_UIFileDiffView *View,int Pane,int StartLine,
 *          int EndLine,bool EatPrevNewline);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Pane [I] -- The pane
 *    StartLine [I] -- The first line to delete
 *    EndLine [I] -- One past the last line to delete
 *    EatPrevNewline [I] -- Also delete the line break before StartLine
 *                          (used when deleting the end of the text)
 *
 * FUNCTION:
 *    Deletes lines.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    UIFDV_InsertAtLine()
 ******************************************************************************/
void UIFDV_DeleteLines(t_UIFileDiffView *View,int Pane,int StartLine,
        int EndLine,bool EatPrevNewline)
{
    QTFDTextEdit *Edit;
    QTextCursor Cur;
    int Start;
    int End;

    if(!PaneOK(View,Pane))
        return;
    Edit=FDV(View)->Text[Pane];
    Start=Edit->LineStartPos(StartLine);
    End=Edit->LineStartPos(EndLine);
    if(EatPrevNewline && Start>0)
        Start--;
    if(Start>=End)
        return;
    Cur=QTextCursor(Edit->document());
    Cur.setPosition(Start);
    Cur.setPosition(End,QTextCursor::KeepAnchor);
    Cur.removeSelectedText();
}

/*******************************************************************************
 * NAME:
 *    UIFDV_BeginUserAction
 *
 * SYNOPSIS:
 *    void UIFDV_BeginUserAction(t_UIFileDiffView *View,int Pane);
 *    void UIFDV_EndUserAction(t_UIFileDiffView *View,int Pane);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Pane [I] -- The pane
 *
 * FUNCTION:
 *    Groups edits so they are undone as one step.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIFDV_BeginUserAction(t_UIFileDiffView *View,int Pane)
{
    if(!PaneOK(View,Pane))
        return;
    QTextCursor(FDV(View)->Text[Pane]->document()).beginEditBlock();
}

void UIFDV_EndUserAction(t_UIFileDiffView *View,int Pane)
{
    if(!PaneOK(View,Pane))
        return;
    QTextCursor(FDV(View)->Text[Pane]->document()).endEditBlock();
}

/*******************************************************************************
 * NAME:
 *    UIFDV_DoEditCmd
 *
 * SYNOPSIS:
 *    void UIFDV_DoEditCmd(t_UIFileDiffView *View,int Pane,
 *          e_UIEditCmdType Cmd);
 *    bool UIFDV_CanUndo(t_UIFileDiffView *View,int Pane);
 *    bool UIFDV_CanRedo(t_UIFileDiffView *View,int Pane);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Pane [I] -- The pane
 *    Cmd [I] -- The edit command
 *
 * FUNCTION:
 *    Standard edit commands.
 *
 * RETURNS:
 *    Can undo / redo.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIFDV_DoEditCmd(t_UIFileDiffView *View,int Pane,e_UIEditCmdType Cmd)
{
    QTFDTextEdit *Edit;

    if(!PaneOK(View,Pane))
        return;
    Edit=FDV(View)->Text[Pane];
    switch(Cmd)
    {
        case e_UIEditCmd_Undo:
            Edit->undo();
        break;
        case e_UIEditCmd_Redo:
            Edit->redo();
        break;
        case e_UIEditCmd_Cut:
            Edit->cut();
        break;
        case e_UIEditCmd_Copy:
            Edit->copy();
        break;
        case e_UIEditCmd_Paste:
            Edit->paste();
        break;
        case e_UIEditCmd_SelectAll:
            Edit->selectAll();
        break;
        case e_UIEditCmdMAX:
        default:
        break;
    }
}

bool UIFDV_CanUndo(t_UIFileDiffView *View,int Pane)
{
    if(!PaneOK(View,Pane))
        return false;
    return FDV(View)->Text[Pane]->document()->isUndoAvailable();
}

bool UIFDV_CanRedo(t_UIFileDiffView *View,int Pane)
{
    if(!PaneOK(View,Pane))
        return false;
    return FDV(View)->Text[Pane]->document()->isRedoAvailable();
}

/*******************************************************************************
 * NAME:
 *    UIFDV_GetFocusedPane
 *
 * SYNOPSIS:
 *    int UIFDV_GetFocusedPane(t_UIFileDiffView *View);
 *    void UIFDV_FocusPane(t_UIFileDiffView *View,int Pane);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Pane [I] -- The pane to focus
 *
 * FUNCTION:
 *    Gets / sets the pane with the keyboard focus.
 *
 * RETURNS:
 *    The focused pane or -1.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
int UIFDV_GetFocusedPane(t_UIFileDiffView *View)
{
    QTFileDiffView *V=FDV(View);
    int p;

    for(p=0;p<V->NumPanes;p++)
        if(V->Text[p]->hasFocus())
            return p;
    return -1;
}

void UIFDV_FocusPane(t_UIFileDiffView *View,int Pane)
{
    if(!PaneOK(View,Pane))
        return;
    FDV(View)->LastFocus=Pane;
    FDV(View)->Text[Pane]->setFocus();
}

/*******************************************************************************
 * NAME:
 *    UIFDV_GetCursorLine
 *
 * SYNOPSIS:
 *    int UIFDV_GetCursorLine(t_UIFileDiffView *View,int Pane);
 *    int UIFDV_GetCursorColumn(t_UIFileDiffView *View,int Pane);
 *    void UIFDV_SetCursorLine(t_UIFileDiffView *View,int Pane,int Line);
 *    std::string UIFDV_GetSelectedText(t_UIFileDiffView *View,int Pane);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Pane [I] -- The pane
 *    Line [I] -- The line to move to
 *
 * FUNCTION:
 *    Cursor functions.
 *
 * RETURNS:
 *    The line / column / selected text.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
int UIFDV_GetCursorLine(t_UIFileDiffView *View,int Pane)
{
    if(!PaneOK(View,Pane))
        return 0;
    return FDV(View)->Text[Pane]->textCursor().blockNumber();
}

int UIFDV_GetCursorColumn(t_UIFileDiffView *View,int Pane)
{
    if(!PaneOK(View,Pane))
        return 0;
    return FDV(View)->Text[Pane]->textCursor().positionInBlock();
}

void UIFDV_SetCursorLine(t_UIFileDiffView *View,int Pane,int Line)
{
    QTFDTextEdit *Edit;
    QTextCursor Cur;

    if(!PaneOK(View,Pane))
        return;
    Edit=FDV(View)->Text[Pane];
    Cur=QTextCursor(Edit->document());
    Cur.setPosition(Edit->LineStartPos(qMin(Line,
            Edit->document()->blockCount()-1)));
    Edit->setTextCursor(Cur);
}

std::string UIFDV_GetSelectedText(t_UIFileDiffView *View,int Pane)
{
    if(!PaneOK(View,Pane))
        return "";
    return FDV(View)->Text[Pane]->textCursor().selectedText().toStdString();
}

/*******************************************************************************
 * NAME:
 *    UIFDV_GetScroll
 *
 * SYNOPSIS:
 *    void UIFDV_GetScroll(t_UIFileDiffView *View,int Pane,double &TopLine,
 *          double &PageLines,double &MaxTopLine);
 *    void UIFDV_SetScroll(t_UIFileDiffView *View,int Pane,double TopLine);
 *    void UIFDV_ScrollToLine(t_UIFileDiffView *View,int Pane,int Line,
 *          bool Center);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Pane [I] -- The pane
 *    TopLine [I/O] -- The first line on screen
 *    PageLines [O] -- The number of lines on screen
 *    MaxTopLine [O] -- The largest TopLine can be
 *    Line [I] -- The line to show
 *    Center [I] -- Put the line in the middle of the screen
 *
 * FUNCTION:
 *    Scrolling functions.  SetScroll() does not send a Scrolled event.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIFDV_GetScroll(t_UIFileDiffView *View,int Pane,double &TopLine,
        double &PageLines,double &MaxTopLine)
{
    QScrollBar *Bar;

    TopLine=0;
    PageLines=1;
    MaxTopLine=0;
    if(!PaneOK(View,Pane))
        return;
    Bar=FDV(View)->Text[Pane]->verticalScrollBar();
    TopLine=Bar->value();
    PageLines=Bar->pageStep();
    MaxTopLine=Bar->maximum();
}

void UIFDV_SetScroll(t_UIFileDiffView *View,int Pane,double TopLine)
{
    QTFileDiffView *V=FDV(View);

    if(!PaneOK(View,Pane))
        return;
    V->InScroll=true;
    V->Text[Pane]->verticalScrollBar()->setValue(qRound(TopLine));
    V->InScroll=false;
}

void UIFDV_ScrollToLine(t_UIFileDiffView *View,int Pane,int Line,
        bool Center)
{
    QScrollBar *Bar;

    if(!PaneOK(View,Pane))
        return;
    Bar=FDV(View)->Text[Pane]->verticalScrollBar();
    if(Center)
    {
        Bar->setValue(Line-Bar->pageStep()/2);
        return;
    }
    if(Line<Bar->value())
        Bar->setValue(Line);
    else if(Line>=Bar->value()+Bar->pageStep())
        Bar->setValue(Line-Bar->pageStep()+1);
}

/*******************************************************************************
 * NAME:
 *    UIFDV_SetLineHighlights
 *
 * SYNOPSIS:
 *    void UIFDV_SetLineHighlights(t_UIFileDiffView *View,int Pane,
 *          const std::vector<struct UIFDVLineHighlight> &Highlights);
 *    void UIFDV_SetInlineHighlights(t_UIFileDiffView *View,int Pane,
 *          const std::vector<struct UIFDVCharRange> &Ranges);
 *    void UIFDV_SetDimmedRanges(t_UIFileDiffView *View,int Pane,
 *          const std::vector<struct UIFDVCharRange> &Ranges);
 *    void UIFDV_SetLinks(t_UIFileDiffView *View,int LinkMap,
 *          const std::vector<struct UIFDVLink> &Links);
 *    void UIFDV_SetSyncPoints(t_UIFileDiffView *View,int Pane,
 *          const std::vector<int> &Lines);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Pane [I] -- The pane
 *    LinkMap [I] -- The link map (0 = between panes 0 and 1, 1 = between
 *                   panes 1 and 2)
 *    Highlights [I] -- The chunks to draw
 *    Ranges [I] -- The char ranges
 *    Links [I] -- The chunks joining the panes
 *    Lines [I] -- The lines with sync points
 *
 * FUNCTION:
 *    Sets what to highlight.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIFDV_SetLineHighlights(t_UIFileDiffView *View,int Pane,
        const std::vector<struct UIFDVLineHighlight> &Highlights)
{
    if(!PaneOK(View,Pane))
        return;
    FDV(View)->Text[Pane]->SetLineHighlights(Highlights);
    FDV(View)->Map[Pane]->update();
}

void UIFDV_SetInlineHighlights(t_UIFileDiffView *View,int Pane,
        const std::vector<struct UIFDVCharRange> &Ranges)
{
    if(!PaneOK(View,Pane))
        return;
    FDV(View)->Text[Pane]->SetInlineRanges(Ranges);
}

void UIFDV_SetDimmedRanges(t_UIFileDiffView *View,int Pane,
        const std::vector<struct UIFDVCharRange> &Ranges)
{
    if(!PaneOK(View,Pane))
        return;
    FDV(View)->Text[Pane]->SetDimmedRanges(Ranges);
}

void UIFDV_SetLinks(t_UIFileDiffView *View,int LinkMap,
        const std::vector<struct UIFDVLink> &Links)
{
    if(LinkMap<0 || LinkMap>=UIFDV_MAX_PANES-1)
        return;
    FDV(View)->Link[LinkMap]->SetLinks(Links);
}

void UIFDV_SetSyncPoints(t_UIFileDiffView *View,int Pane,
        const std::vector<int> &Lines)
{
    if(!PaneOK(View,Pane))
        return;
    FDV(View)->Text[Pane]->SetSyncLines(Lines);
}

/*******************************************************************************
 * NAME:
 *    UIFDV_ShowMessage
 *
 * SYNOPSIS:
 *    void UIFDV_ShowMessage(t_UIFileDiffView *View,
 *          const struct UIMessage &Msg);
 *    void UIFDV_ClearMessage(t_UIFileDiffView *View,int MsgID);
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
void UIFDV_ShowMessage(t_UIFileDiffView *View,const struct UIMessage &Msg)
{
    FDV(View)->MsgBar->ShowMessage(Msg);
}

void UIFDV_ClearMessage(t_UIFileDiffView *View,int MsgID)
{
    FDV(View)->MsgBar->ClearMessage(MsgID);
}

/*******************************************************************************
 * NAME:
 *    UIFDV_ShowFindBar
 *
 * SYNOPSIS:
 *    void UIFDV_ShowFindBar(t_UIFileDiffView *View,bool Replace,
 *          const std::string &Initial);
 *    void UIFDV_FindNext(t_UIFileDiffView *View,bool Backwards);
 *
 * PARAMETERS:
 *    View [I] -- The view
 *    Replace [I] -- Show the replace controls
 *    Initial [I] -- Text to search for
 *    Backwards [I] -- Search backwards
 *
 * FUNCTION:
 *    Find functions.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIFDV_ShowFindBar(t_UIFileDiffView *View,bool Replace,
        const std::string &Initial)
{
    FDV(View)->ShowFindBar(Replace,QString::fromStdString(Initial));
}

void UIFDV_FindNext(t_UIFileDiffView *View,bool Backwards)
{
    if(FDV(View)->ui->FindBar->isHidden())
    {
        FDV(View)->ShowFindBar(false,"");
        return;
    }
    FDV(View)->DoFind(Backwards);
}
