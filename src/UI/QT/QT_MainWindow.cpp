/*******************************************************************************
 * FILENAME:
 *    QT_MainWindow.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Qt version of the main window API (UIMainWindow.h).
 *    The menus, tool bar and actions are in Forms/MainWindow.ui.  Each
 *    action is matched to a command by its object name ("act_" + the
 *    command name).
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
#include "UI/QT/QT_MainWindow.h"
#include "ui_MainWindow.h"
#include <QApplication>
#include <QCloseEvent>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QTabBar>
#include <QUrl>

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/
struct CmdActionMap
{
    e_CmdType Cmd;
    const char *ActionName;
};


struct ExtraShortcut
{
    e_CmdType Cmd;
    const char *Keys;
};

/*** FUNCTION PROTOTYPES      ***/

/*** VARIABLE DEFINITIONS     ***/
static const struct CmdActionMap m_CmdActionMap[]=
{
    {e_Cmd_NewComparison,"act_NewComparison"},
    {e_Cmd_Save,"act_Save"},
    {e_Cmd_SaveAs,"act_SaveAs"},
    {e_Cmd_SaveAll,"act_SaveAll"},
    {e_Cmd_Revert,"act_Revert"},
    {e_Cmd_OpenExternal,"act_OpenExternal"},
    {e_Cmd_FormatAsPatch,"act_FormatAsPatch"},
    {e_Cmd_CloseTab,"act_CloseTab"},
    {e_Cmd_Quit,"act_Quit"},
    {e_Cmd_Undo,"act_Undo"},
    {e_Cmd_Redo,"act_Redo"},
    {e_Cmd_Cut,"act_Cut"},
    {e_Cmd_Copy,"act_Copy"},
    {e_Cmd_Paste,"act_Paste"},
    {e_Cmd_SelectAll,"act_SelectAll"},
    {e_Cmd_Find,"act_Find"},
    {e_Cmd_FindNext,"act_FindNext"},
    {e_Cmd_FindPrevious,"act_FindPrevious"},
    {e_Cmd_Replace,"act_Replace"},
    {e_Cmd_GoToLine,"act_GoToLine"},
    {e_Cmd_Preferences,"act_Preferences"},
    {e_Cmd_ShowToolbar,"act_ShowToolbar"},
    {e_Cmd_ShowStatusbar,"act_ShowStatusbar"},
    {e_Cmd_Fullscreen,"act_Fullscreen"},
    {e_Cmd_ShowOverviewMap,"act_ShowOverviewMap"},
    {e_Cmd_ShowLineNumbers,"act_ShowLineNumbers"},
    {e_Cmd_ShowWhitespace,"act_ShowWhitespace"},
    {e_Cmd_HighlightCurrentLine,"act_HighlightCurrentLine"},
    {e_Cmd_WrapLines,"act_WrapLines"},
    {e_Cmd_LockScrolling,"act_LockScrolling"},
    {e_Cmd_ZoomIn,"act_ZoomIn"},
    {e_Cmd_ZoomOut,"act_ZoomOut"},
    {e_Cmd_ZoomReset,"act_ZoomReset"},
    {e_Cmd_IgnoreBlankLines,"act_IgnoreBlankLines"},
    {e_Cmd_FolderShowSame,"act_FolderShowSame"},
    {e_Cmd_FolderShowNew,"act_FolderShowNew"},
    {e_Cmd_FolderShowNewLeft,"act_FolderShowNewLeft"},
    {e_Cmd_FolderShowNewMiddle,"act_FolderShowNewMiddle"},
    {e_Cmd_FolderShowNewRight,"act_FolderShowNewRight"},
    {e_Cmd_FolderShowModified,"act_FolderShowModified"},
    {e_Cmd_FolderIgnoreCase,"act_FolderIgnoreCase"},
    {e_Cmd_VCShowModified,"act_VCShowModified"},
    {e_Cmd_VCShowNormal,"act_VCShowNormal"},
    {e_Cmd_VCShowUnversioned,"act_VCShowUnversioned"},
    {e_Cmd_VCShowIgnored,"act_VCShowIgnored"},
    {e_Cmd_VCFlatten,"act_VCFlatten"},
    {e_Cmd_VCConsole,"act_VCConsole"},
    {e_Cmd_PrevChange,"act_PrevChange"},
    {e_Cmd_NextChange,"act_NextChange"},
    {e_Cmd_PrevConflict,"act_PrevConflict"},
    {e_Cmd_NextConflict,"act_NextConflict"},
    {e_Cmd_PushLeft,"act_PushLeft"},
    {e_Cmd_PushRight,"act_PushRight"},
    {e_Cmd_PullLeft,"act_PullLeft"},
    {e_Cmd_PullRight,"act_PullRight"},
    {e_Cmd_CopyLeftUp,"act_CopyLeftUp"},
    {e_Cmd_CopyLeftDown,"act_CopyLeftDown"},
    {e_Cmd_CopyRightUp,"act_CopyRightUp"},
    {e_Cmd_CopyRightDown,"act_CopyRightDown"},
    {e_Cmd_DeleteChange,"act_DeleteChange"},
    {e_Cmd_MergeAllLeft,"act_MergeAllLeft"},
    {e_Cmd_MergeAllRight,"act_MergeAllRight"},
    {e_Cmd_MergeAll,"act_MergeAll"},
    {e_Cmd_PrevPane,"act_PrevPane"},
    {e_Cmd_NextPane,"act_NextPane"},
    {e_Cmd_SwapPanes,"act_SwapPanes"},
    {e_Cmd_EqualPaneWidths,"act_EqualPaneWidths"},
    {e_Cmd_AddSyncPoint,"act_AddSyncPoint"},
    {e_Cmd_ClearSyncPoints,"act_ClearSyncPoints"},
    {e_Cmd_CopyFullPath,"act_CopyFullPath"},
    {e_Cmd_OpenFolder,"act_OpenFolder"},
    {e_Cmd_Refresh,"act_Refresh"},
    {e_Cmd_Stop,"act_Stop"},
    {e_Cmd_FolderCompare,"act_FolderCompare"},
    {e_Cmd_FolderMark,"act_FolderMark"},
    {e_Cmd_FolderCompareMarked,"act_FolderCompareMarked"},
    {e_Cmd_FolderCopyLeft,"act_FolderCopyLeft"},
    {e_Cmd_FolderCopyRight,"act_FolderCopyRight"},
    {e_Cmd_FolderRename,"act_FolderRename"},
    {e_Cmd_FolderDelete,"act_FolderDelete"},
    {e_Cmd_FolderExpandAll,"act_FolderExpandAll"},
    {e_Cmd_FolderCollapseAll,"act_FolderCollapseAll"},
    {e_Cmd_VCCompare,"act_VCCompare"},
    {e_Cmd_VCCommit,"act_VCCommit"},
    {e_Cmd_VCUpdate,"act_VCUpdate"},
    {e_Cmd_VCPush,"act_VCPush"},
    {e_Cmd_VCAdd,"act_VCAdd"},
    {e_Cmd_VCRemove,"act_VCRemove"},
    {e_Cmd_VCRevert,"act_VCRevert"},
    {e_Cmd_VCResolve,"act_VCResolve"},
    {e_Cmd_VCUnstage,"act_VCUnstage"},
    {e_Cmd_PrevTab,"act_PrevTab"},
    {e_Cmd_NextTab,"act_NextTab"},
    {e_Cmd_NewVersionCheck,"act_NewVersionCheck"},
    {e_Cmd_About,"act_About"},
};


/* Extra keyboard shortcuts (the .ui file can only hold one per action) */
static const struct ExtraShortcut m_ExtraShortcuts[]=
{
    {e_Cmd_FindNext,"F3"},
    {e_Cmd_FindPrevious,"Shift+F3"},
    {e_Cmd_Refresh,"F5"},
    {e_Cmd_NextChange,"Ctrl+D"},
    {e_Cmd_PrevChange,"Ctrl+E"},
    {e_Cmd_ZoomIn,"Ctrl+="},
};

/*******************************************************************************
 * NAME:
 *    QTMW_FromUI
 *
 * SYNOPSIS:
 *    QTMainWindow *QTMW_FromUI(t_UIMainWindow *Win);
 *
 * PARAMETERS:
 *    Win [I] -- The UI handle
 *
 * FUNCTION:
 *    Converts a UI handle into the Qt main window.
 *
 * RETURNS:
 *    The Qt main window.
 *
 * SEE ALSO:
 *    
 ******************************************************************************/
QTMainWindow *QTMW_FromUI(t_UIMainWindow *Win)
{
    return reinterpret_cast<QTMainWindow *>(Win);
}

/*******************************************************************************
 * NAME:
 *    QTMainWindow::QTMainWindow
 *
 * SYNOPSIS:
 *    QTMainWindow::QTMainWindow(uintptr_t NewID);
 *    QTMainWindow::~QTMainWindow();
 *
 * PARAMETERS:
 *    NewID [I] -- The ID to send back with events
 *
 * FUNCTION:
 *    Makes / frees the main window.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    UIMW_AllocMainWindow()
 ******************************************************************************/
QTMainWindow::QTMainWindow(uintptr_t NewID) : QMainWindow(nullptr),
        ui(new Ui::MainWindow)
{
    ID=NewID;
    AllowClose=false;
    ui->setupUi(this);
    setAcceptDrops(true);

    StatusLabel=new QLabel(this);
    ui->statusbar->addWidget(StatusLabel,1);
    Busy=new QProgressBar(this);
    Busy->setRange(0,0);
    Busy->setMaximumWidth(120);
    Busy->hide();
    ui->statusbar->addPermanentWidget(Busy);

    SetupActions();

    connect(ui->TabWidget,&QTabWidget::currentChanged,this,
            &QTMainWindow::OnTabChanged);
    connect(ui->TabWidget,&QTabWidget::tabCloseRequested,this,
            &QTMainWindow::OnTabCloseRequested);
}

QTMainWindow::~QTMainWindow()
{
    /* The tab widget is deleted after us (by ~QWidget()) and removing its
       tabs sends currentChanged.  Stop that from calling OnTabChanged()
       once 'ui' is gone. */
    disconnect(ui->TabWidget,nullptr,this,nullptr);
    delete ui;
}

/*******************************************************************************
 * NAME:
 *    QTMainWindow::SetupActions
 *
 * SYNOPSIS:
 *    void QTMainWindow::SetupActions(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Finds the action for each command, adds fall back icons and extra
 *    shortcuts and connects them to the program.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    
 ******************************************************************************/
void QTMainWindow::SetupActions(void)
{
    QList<QKeySequence> Keys;
    QAction *Act;
    unsigned int r;
    int c;

    for(c=0;c<e_CmdMAX;c++)
        CmdActions[c]=nullptr;

    for(r=0;r<sizeof(m_CmdActionMap)/sizeof(m_CmdActionMap[0]);r++)
    {
        Act=findChild<QAction *>(m_CmdActionMap[r].ActionName);
        if(Act==nullptr)
            continue;
        CmdActions[m_CmdActionMap[r].Cmd]=Act;

        e_CmdType Cmd=m_CmdActionMap[r].Cmd;
        connect(Act,&QAction::triggered,this,[this,Cmd]()
        {
            SendCmd(Cmd);
        });
    }

    for(r=0;r<sizeof(m_ExtraShortcuts)/sizeof(m_ExtraShortcuts[0]);r++)
    {
        Act=CmdActions[m_ExtraShortcuts[r].Cmd];
        if(Act==nullptr)
            continue;
        Keys=Act->shortcuts();
        Keys.append(QKeySequence(m_ExtraShortcuts[r].Keys));
        Act->setShortcuts(Keys);
    }

}

/*******************************************************************************
 * NAME:
 *    QTMainWindow::SendCmd
 *
 * SYNOPSIS:
 *    void QTMainWindow::SendCmd(e_CmdType Cmd);
 *
 * PARAMETERS:
 *    Cmd [I] -- The command
 *
 * FUNCTION:
 *    Sends a command event to the program.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    
 ******************************************************************************/
void QTMainWindow::SendCmd(e_CmdType Cmd)
{
    struct UIMWEvent Event;

    Event.EventType=e_UIMWEvent_Command;
    Event.ID=ID;
    Event.Win=reinterpret_cast<t_UIMainWindow *>(this);
    Event.Info.Cmd.Cmd=Cmd;
    MW_Event(&Event);
}

/*******************************************************************************
 * NAME:
 *    QTMainWindow::GetAction
 *
 * SYNOPSIS:
 *    QAction *QTMainWindow::GetAction(e_CmdType Cmd);
 *
 * PARAMETERS:
 *    Cmd [I] -- The command
 *
 * FUNCTION:
 *    Gets the action for a command (used to build context menus).
 *
 * RETURNS:
 *    The action or nullptr.
 *
 * SEE ALSO:
 *    
 ******************************************************************************/
QAction *QTMainWindow::GetAction(e_CmdType Cmd)
{
    if(Cmd<0 || Cmd>=e_CmdMAX)
        return nullptr;
    return CmdActions[Cmd];
}

/*******************************************************************************
 * NAME:
 *    QTMainWindow::SetDynMenu
 *
 * SYNOPSIS:
 *    void QTMainWindow::SetDynMenu(e_DynMenuType Menu,
 *          const std::vector<struct UIDynMenuItem> &Items);
 *
 * PARAMETERS:
 *    Menu [I] -- The menu to fill in
 *    Items [I] -- The items
 *
 * FUNCTION:
 *    Fills in one of the menus that are built at run time (the filters).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    
 ******************************************************************************/
void QTMainWindow::SetDynMenu(e_DynMenuType Menu,
        const std::vector<struct UIDynMenuItem> &Items)
{
    QMenu *Target;
    QAction *Act;
    unsigned int r;
    int c;

    if(Menu==e_DynMenu_TextFilters)
        Target=ui->menuTextFilters;
    else
        Target=ui->menuFileFilters;

    for(c=0;c<DynActions[Menu].size();c++)
        delete DynActions[Menu][c];
    DynActions[Menu].clear();

    for(r=0;r<Items.size();r++)
    {
        Act=Target->addAction(QString::fromStdString(Items[r].Label));
        Act->setCheckable(true);
        Act->setChecked(Items[r].Checked);
        Act->setEnabled(Items[r].Enabled);
        DynActions[Menu].append(Act);
        int Index=r;
        connect(Act,&QAction::toggled,this,[this,Menu,Index](bool Checked)
        {
            struct UIMWEvent Event;

            Event.EventType=e_UIMWEvent_DynMenuToggled;
            Event.ID=ID;
            Event.Win=reinterpret_cast<t_UIMainWindow *>(this);
            Event.Info.DynMenu.Menu=Menu;
            Event.Info.DynMenu.Index=Index;
            Event.Info.DynMenu.Checked=Checked;
            MW_Event(&Event);
        });
    }
}

/*******************************************************************************
 * NAME:
 *    QTMainWindow::SetStatusText
 *
 * SYNOPSIS:
 *    void QTMainWindow::SetStatusText(const QString &Text);
 *    void QTMainWindow::SetBusy(bool Busy);
 *
 * PARAMETERS:
 *    Text [I] -- The text to show
 *    Busy [I] -- Show the busy indicator
 *
 * FUNCTION:
 *    Status bar helpers.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    
 ******************************************************************************/
void QTMainWindow::SetStatusText(const QString &Text)
{
    StatusLabel->setText(Text);
}

void QTMainWindow::SetBusy(bool IsBusy)
{
    Busy->setVisible(IsBusy);
    if(IsBusy)
        QApplication::setOverrideCursor(Qt::WaitCursor);
    else
        QApplication::restoreOverrideCursor();
}

/*******************************************************************************
 * NAME:
 *    QTMainWindow::OnTabChanged
 *
 * SYNOPSIS:
 *    void QTMainWindow::OnTabChanged(int Index);
 *    void QTMainWindow::OnTabCloseRequested(int Index);
 *
 * PARAMETERS:
 *    Index [I] -- The tab index
 *
 * FUNCTION:
 *    Tells the program the tab changed / the user wants to close a tab.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    
 ******************************************************************************/
void QTMainWindow::OnTabChanged(int Index)
{
    struct UIMWEvent Event;

    Event.EventType=e_UIMWEvent_TabChanged;
    Event.ID=ID;
    Event.Win=reinterpret_cast<t_UIMainWindow *>(this);
    Event.Info.Tab.Content=reinterpret_cast<t_UITabContent *>(
            ui->TabWidget->widget(Index));
    MW_Event(&Event);
}

void QTMainWindow::OnTabCloseRequested(int Index)
{
    struct UIMWEvent Event;

    Event.EventType=e_UIMWEvent_TabCloseRequest;
    Event.ID=ID;
    Event.Win=reinterpret_cast<t_UIMainWindow *>(this);
    Event.Info.Tab.Content=reinterpret_cast<t_UITabContent *>(
            ui->TabWidget->widget(Index));
    MW_Event(&Event);
}

/*******************************************************************************
 * NAME:
 *    QTMainWindow::closeEvent
 *
 * SYNOPSIS:
 *    void QTMainWindow::closeEvent(QCloseEvent *Event);
 *
 * PARAMETERS:
 *    Event [I] -- The close event
 *
 * FUNCTION:
 *    Asks the program if the window can close.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    
 ******************************************************************************/
void QTMainWindow::closeEvent(QCloseEvent *Event)
{
    struct UIMWEvent MWEvent;

    if(AllowClose)
    {
        Event->accept();
        return;
    }
    MWEvent.EventType=e_UIMWEvent_CloseRequest;
    MWEvent.ID=ID;
    MWEvent.Win=reinterpret_cast<t_UIMainWindow *>(this);
    if(MW_Event(&MWEvent))
        Event->accept();
    else
        Event->ignore();
}

/*******************************************************************************
 * NAME:
 *    QTMainWindow::dragEnterEvent
 *
 * SYNOPSIS:
 *    void QTMainWindow::dragEnterEvent(QDragEnterEvent *Event);
 *    void QTMainWindow::dropEvent(QDropEvent *Event);
 *
 * PARAMETERS:
 *    Event [I] -- The drag / drop event
 *
 * FUNCTION:
 *    Dropping files on the window opens a comparison of them.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    
 ******************************************************************************/
void QTMainWindow::dragEnterEvent(QDragEnterEvent *Event)
{
    if(Event->mimeData()->hasUrls())
        Event->acceptProposedAction();
}

void QTMainWindow::dropEvent(QDropEvent *Event)
{
    std::vector<std::string> Paths;
    struct UIMWEvent MWEvent;
    int r;

    for(r=0;r<Event->mimeData()->urls().size();r++)
    {
        if(Event->mimeData()->urls()[r].isLocalFile())
        {
            Paths.push_back(Event->mimeData()->urls()[r].toLocalFile().
                    toStdString());
        }
    }
    if(Paths.empty())
        return;
    MWEvent.EventType=e_UIMWEvent_FilesDropped;
    MWEvent.ID=ID;
    MWEvent.Win=reinterpret_cast<t_UIMainWindow *>(this);
    MWEvent.Info.Files.Paths=&Paths;
    MW_Event(&MWEvent);
    Event->acceptProposedAction();
}

/*******************************************************************************
 * NAME:
 *    UIMW_AllocMainWindow
 *
 * SYNOPSIS:
 *    t_UIMainWindow *UIMW_AllocMainWindow(uintptr_t ID);
 *    void UIMW_FreeMainWindow(t_UIMainWindow *Win);
 *
 * PARAMETERS:
 *    ID [I] -- The ID to send back with events
 *    Win [I] -- The window to free
 *
 * FUNCTION:
 *    Makes / frees the main window.
 *
 * RETURNS:
 *    The new window or NULL on error.
 *
 * SEE ALSO:
 *    UIMW_Show()
 ******************************************************************************/
t_UIMainWindow *UIMW_AllocMainWindow(uintptr_t ID)
{
    QTMainWindow *Win;

    try
    {
        Win=new QTMainWindow(ID);
    }
    catch(...)
    {
        return NULL;
    }
    return reinterpret_cast<t_UIMainWindow *>(Win);
}

void UIMW_FreeMainWindow(t_UIMainWindow *Win)
{
    delete QTMW_FromUI(Win);
}

/*******************************************************************************
 * NAME:
 *    UIMW_Show
 *
 * SYNOPSIS:
 *    void UIMW_Show(t_UIMainWindow *Win);
 *    void UIMW_SetTitle(t_UIMainWindow *Win,const char *Title);
 *    void UIMW_SetFullscreen(t_UIMainWindow *Win,bool Fullscreen);
 *    void UIMW_ShowToolbar(t_UIMainWindow *Win,bool Show);
 *    void UIMW_ShowStatusbar(t_UIMainWindow *Win,bool Show);
 *    void UIMW_SetStatusText(t_UIMainWindow *Win,const char *Text);
 *    void UIMW_SetBusy(t_UIMainWindow *Win,bool Busy);
 *
 * PARAMETERS:
 *    Win [I] -- The window
 *    Title [I] -- The window title
 *    Fullscreen [I] -- Go full screen
 *    Show [I] -- Show the bar
 *    Text [I] -- The status text
 *    Busy [I] -- Show the busy indicator
 *
 * FUNCTION:
 *    Simple window functions.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    
 ******************************************************************************/
void UIMW_Show(t_UIMainWindow *Win)
{
    QTMW_FromUI(Win)->show();
}

void UIMW_SetTitle(t_UIMainWindow *Win,const char *Title)
{
    QTMW_FromUI(Win)->setWindowTitle(QString::fromUtf8(Title));
}

void UIMW_SetFullscreen(t_UIMainWindow *Win,bool Fullscreen)
{
    if(Fullscreen)
        QTMW_FromUI(Win)->showFullScreen();
    else
        QTMW_FromUI(Win)->showNormal();
}

void UIMW_ShowToolbar(t_UIMainWindow *Win,bool Show)
{
    QTMW_FromUI(Win)->ui->MainToolBar->setVisible(Show);
}

void UIMW_ShowStatusbar(t_UIMainWindow *Win,bool Show)
{
    QTMW_FromUI(Win)->ui->statusbar->setVisible(Show);
}

void UIMW_SetStatusText(t_UIMainWindow *Win,const char *Text)
{
    QTMW_FromUI(Win)->SetStatusText(QString::fromUtf8(Text));
}

void UIMW_SetBusy(t_UIMainWindow *Win,bool Busy)
{
    QTMW_FromUI(Win)->SetBusy(Busy);
}

/*******************************************************************************
 * NAME:
 *    UIMW_SetGeometry
 *
 * SYNOPSIS:
 *    void UIMW_SetGeometry(t_UIMainWindow *Win,int Width,int Height,
 *          bool Maximized);
 *    void UIMW_GetGeometry(t_UIMainWindow *Win,int &Width,int &Height,
 *          bool &Maximized);
 *
 * PARAMETERS:
 *    Win [I] -- The window
 *    Width [I/O] -- The width (-1 for the default)
 *    Height [I/O] -- The height (-1 for the default)
 *    Maximized [I/O] -- Is the window maximized
 *
 * FUNCTION:
 *    Sets / gets the window size.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    
 ******************************************************************************/
void UIMW_SetGeometry(t_UIMainWindow *Win,int Width,int Height,
        bool Maximized)
{
    if(Width>0 && Height>0)
        QTMW_FromUI(Win)->resize(Width,Height);
    if(Maximized)
        QTMW_FromUI(Win)->setWindowState(Qt::WindowMaximized);
}

void UIMW_GetGeometry(t_UIMainWindow *Win,int &Width,int &Height,
        bool &Maximized)
{
    QTMainWindow *QWin=QTMW_FromUI(Win);

    Maximized=QWin->isMaximized();
    if(!Maximized && !QWin->isFullScreen())
    {
        Width=QWin->width();
        Height=QWin->height();
    }
}

/*******************************************************************************
 * NAME:
 *    UIMW_EnableCmd
 *
 * SYNOPSIS:
 *    void UIMW_EnableCmd(t_UIMainWindow *Win,e_CmdType Cmd,bool Enable);
 *    void UIMW_CheckCmd(t_UIMainWindow *Win,e_CmdType Cmd,bool Checked);
 *    void UIMW_ShowCmd(t_UIMainWindow *Win,e_CmdType Cmd,bool Show);
 *
 * PARAMETERS:
 *    Win [I] -- The window
 *    Cmd [I] -- The command
 *    Enable [I] -- Enable the command
 *    Checked [I] -- Check the command
 *    Show [I] -- Show the command
 *
 * FUNCTION:
 *    Changes the state of a command's menu item / tool bar button.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    
 ******************************************************************************/
void UIMW_EnableCmd(t_UIMainWindow *Win,e_CmdType Cmd,bool Enable)
{
    QAction *Act=QTMW_FromUI(Win)->GetAction(Cmd);

    if(Act!=nullptr)
        Act->setEnabled(Enable);
}

void UIMW_CheckCmd(t_UIMainWindow *Win,e_CmdType Cmd,bool Checked)
{
    QAction *Act=QTMW_FromUI(Win)->GetAction(Cmd);

    if(Act!=nullptr && Act->isChecked()!=Checked)
    {
        Act->blockSignals(true);
        Act->setChecked(Checked);
        Act->blockSignals(false);
    }
}

void UIMW_ShowCmd(t_UIMainWindow *Win,e_CmdType Cmd,bool Show)
{
    QAction *Act=QTMW_FromUI(Win)->GetAction(Cmd);

    if(Act!=nullptr)
        Act->setVisible(Show);
}

/*******************************************************************************
 * NAME:
 *    UIMW_SetDynMenu
 *
 * SYNOPSIS:
 *    void UIMW_SetDynMenu(t_UIMainWindow *Win,e_DynMenuType Menu,
 *          const std::vector<struct UIDynMenuItem> &Items);
 *
 * PARAMETERS:
 *    Win [I] -- The window
 *    Menu [I] -- The menu
 *    Items [I] -- The items to put in the menu
 *
 * FUNCTION:
 *    Fills in a menu that is built at run time.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    
 ******************************************************************************/
void UIMW_SetDynMenu(t_UIMainWindow *Win,e_DynMenuType Menu,
        const std::vector<struct UIDynMenuItem> &Items)
{
    QTMW_FromUI(Win)->SetDynMenu(Menu,Items);
}

/*******************************************************************************
 * NAME:
 *    UIMW_AddTab
 *
 * SYNOPSIS:
 *    void UIMW_AddTab(t_UIMainWindow *Win,t_UITabContent *Content,
 *          const char *Label);
 *    void UIMW_RemoveTab(t_UIMainWindow *Win,t_UITabContent *Content);
 *    void UIMW_SetTabLabel(t_UIMainWindow *Win,t_UITabContent *Content,
 *          const char *Label,const char *ToolTip);
 *    void UIMW_SetCurrentTab(t_UIMainWindow *Win,t_UITabContent *Content);
 *    t_UITabContent *UIMW_GetCurrentTab(t_UIMainWindow *Win);
 *    void UIMW_SwitchTab(t_UIMainWindow *Win,int Delta);
 *
 * PARAMETERS:
 *    Win [I] -- The window
 *    Content [I] -- The tab content (a view's widget)
 *    Label [I] -- The tab label
 *    ToolTip [I] -- The tab tool tip
 *    Delta [I] -- How many tabs to move (-1 = previous, 1 = next)
 *
 * FUNCTION:
 *    Tab functions.
 *
 * RETURNS:
 *    UIMW_GetCurrentTab() returns the current tab content or NULL.
 *
 * SEE ALSO:
 *    
 ******************************************************************************/
void UIMW_AddTab(t_UIMainWindow *Win,t_UITabContent *Content,
        const char *Label)
{
    QTMainWindow *QWin=QTMW_FromUI(Win);

    QWin->ui->TabWidget->blockSignals(true);
    QWin->ui->TabWidget->addTab(reinterpret_cast<QWidget *>(Content),
            QString::fromUtf8(Label));
    QWin->ui->TabWidget->blockSignals(false);
}

void UIMW_RemoveTab(t_UIMainWindow *Win,t_UITabContent *Content)
{
    QTMainWindow *QWin=QTMW_FromUI(Win);
    int Index;

    Index=QWin->ui->TabWidget->indexOf(reinterpret_cast<QWidget *>(Content));
    if(Index>=0)
        QWin->ui->TabWidget->removeTab(Index);
}

void UIMW_SetTabLabel(t_UIMainWindow *Win,t_UITabContent *Content,
        const char *Label,const char *ToolTip)
{
    QTMainWindow *QWin=QTMW_FromUI(Win);
    int Index;

    Index=QWin->ui->TabWidget->indexOf(reinterpret_cast<QWidget *>(Content));
    if(Index<0)
        return;
    QWin->ui->TabWidget->setTabText(Index,QString::fromUtf8(Label).
            replace("&","&&"));
    QWin->ui->TabWidget->setTabToolTip(Index,QString::fromUtf8(ToolTip));
}

void UIMW_SetCurrentTab(t_UIMainWindow *Win,t_UITabContent *Content)
{
    QTMainWindow *QWin=QTMW_FromUI(Win);

    QWin->ui->TabWidget->blockSignals(true);
    QWin->ui->TabWidget->setCurrentWidget(reinterpret_cast<QWidget *>(
            Content));
    QWin->ui->TabWidget->blockSignals(false);
}

t_UITabContent *UIMW_GetCurrentTab(t_UIMainWindow *Win)
{
    return reinterpret_cast<t_UITabContent *>(
            QTMW_FromUI(Win)->ui->TabWidget->currentWidget());
}

void UIMW_SwitchTab(t_UIMainWindow *Win,int Delta)
{
    QTabWidget *Tabs=QTMW_FromUI(Win)->ui->TabWidget;
    int Count;

    Count=Tabs->count();
    if(Count<2)
        return;
    Tabs->setCurrentIndex(((Tabs->currentIndex()+Delta)%Count+Count)%Count);
}
