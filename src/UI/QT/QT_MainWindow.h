/*******************************************************************************
 * FILENAME:
 *    QT_MainWindow.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Qt main window class.  The layout, menus, tool bar
 *    and actions come from Forms/MainWindow.ui.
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
#ifndef __QT_MAINWINDOW_H_
#define __QT_MAINWINDOW_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/UIMainWindow.h"
#include <QAction>
#include <QLabel>
#include <QList>
#include <QMainWindow>
#include <QProgressBar>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
namespace Ui
{
    class MainWindow;
}

/***  CLASS DEFINITIONS                ***/
class QTMainWindow : public QMainWindow
{
    Q_OBJECT

    public:
        Ui::MainWindow *ui;

        QTMainWindow(uintptr_t NewID);
        ~QTMainWindow();
        QAction *GetAction(e_CmdType Cmd);
        void SetDynMenu(e_DynMenuType Menu,
                const std::vector<struct UIDynMenuItem> &Items);
        void SetStatusText(const QString &Text);
        void SetBusy(bool Busy);
        bool AllowClose;

    protected:
        void closeEvent(QCloseEvent *Event) override;
        void dragEnterEvent(QDragEnterEvent *Event) override;
        void dropEvent(QDropEvent *Event) override;

    private slots:
        void OnTabChanged(int Index);
        void OnTabCloseRequested(int Index);

    private:
        uintptr_t ID;
        QAction *CmdActions[e_CmdMAX];
        QList<QAction *> DynActions[e_DynMenuMAX];
        QLabel *StatusLabel;
        QProgressBar *Busy;

        void SetupActions(void);
        void SendCmd(e_CmdType Cmd);
};

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
QTMainWindow *QTMW_FromUI(t_UIMainWindow *Win);

#endif   /* end of "#ifndef __QT_MAINWINDOW_H_" */
