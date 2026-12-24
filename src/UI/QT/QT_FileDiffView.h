/*******************************************************************************
 * FILENAME:
 *    QT_FileDiffView.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Qt file comparison view class.  The layout comes
 *    from Forms/FileDiffView.ui.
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
#ifndef __QT_FILEDIFFVIEW_H_
#define __QT_FILEDIFFVIEW_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/QT/QT_FDChunkMap.h"
#include "UI/QT/QT_FDLinkMap.h"
#include "UI/QT/QT_FDTextEdit.h"
#include "UI/QT/QT_MainWindow.h"
#include "UI/QT/QT_MessageBar.h"
#include "UI/UIFileDiffView.h"
#include <QLabel>
#include <QLineEdit>
#include <QToolButton>
#include <QWidget>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
namespace Ui
{
    class FileDiffView;
}

/***  CLASS DEFINITIONS                ***/
class QTFileDiffView : public QWidget
{
    Q_OBJECT

    public:
        Ui::FileDiffView *ui;
        uintptr_t ID;
        int NumPanes;
        QTFDTextEdit *Text[UIFDV_MAX_PANES];
        QTFDChunkMap *Map[UIFDV_MAX_PANES];
        QLineEdit *Path[UIFDV_MAX_PANES];
        QToolButton *OpenBtn[UIFDV_MAX_PANES];
        QToolButton *SaveBtn[UIFDV_MAX_PANES];
        QLabel *Status[UIFDV_MAX_PANES];
        QWidget *Pane[UIFDV_MAX_PANES];
        QTFDLinkMap *Link[UIFDV_MAX_PANES-1];
        QTMessageBar *MsgBar;
        QTMainWindow *MainWin;
        QString Info[UIFDV_MAX_PANES];
        QString Label[UIFDV_MAX_PANES]; // What 'Path' shows when not editing
        struct UIFDVSettings Settings;  // The last settings we were given
        int Zoom;
        bool InScroll;
        bool UserSizedPanes;    // The user dragged a divider (keep it)

        QTFileDiffView(QTMainWindow *Win,uintptr_t NewID);
        ~QTFileDiffView();
        void SetNumPanes(int Panes);
        void ApplySettings(void);
        void SendEvent(struct UIFDVEvent &Event);
        void UpdateStatus(int PaneNum);
        void ShowFindBar(bool Replace,const QString &Initial);
        void EqualPaneWidths(void);

    protected:
        bool eventFilter(QObject *Obj,QEvent *Event) override;

    private:
        void ConnectPane(int PaneNum);
        void ConnectFindBar(void);
        void SendFindBarEvent(e_UIFDVFindBarType What);
};

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/

#endif   /* end of "#ifndef __QT_FILEDIFFVIEW_H_" */
