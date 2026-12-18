/*******************************************************************************
 * FILENAME:
 *    Doc.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the base class for the documents that live in the main
 *    window's tabs (file comparisons, folder comparisons and version
 *    control views).
 *
 * COPYRIGHT:
 *    Copyright 2026 by Paul Hutchinson
 *    Derived from Meld, Copyright (C) 2002-2006 Stephen Kennedy,
 *    2010-2026 Kai Willadsen.
 *
 *    This program is free software; you can redistribute it and/or modify
 *    it under the terms of the GNU General Public License as published by
 *    the Free Software Foundation; either version 2 of the License, or (at
 *    your option) any later version.
 *
 ******************************************************************************/
#ifndef __DOC_H_
#define __DOC_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/UICommands.h"
#include "UI/UIMainWindow.h"
#include <string>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
typedef enum
{
    e_DocType_FileDiff=0,
    e_DocType_DirDiff,
    e_DocType_VCView,
    e_DocTypeMAX
} e_DocTypeType;

class MainWindow;

/***  CLASS DEFINITIONS                ***/
class Doc
{
    public:
        Doc(MainWindow *Owner);
        virtual ~Doc();

        virtual e_DocTypeType GetDocType(void)=0;
        virtual t_UITabContent *GetTabContent(void)=0;
        virtual std::string GetLabel(void)=0;
        virtual std::string GetToolTip(void)=0;
        virtual void HandleCmd(e_CmdType Cmd)=0;
        virtual void UpdateCmdStates(void)=0;
        virtual bool RequestClose(void)=0;
        virtual void SettingsChanged(unsigned int What)=0;
        virtual void FileChanged(const std::string &Path);
        virtual void Activated(void);
        virtual bool IsBusy(void);

    protected:
        MainWindow *MW;

        void EnableCmd(e_CmdType Cmd,bool Enable);
        void CheckCmd(e_CmdType Cmd,bool Checked);
        void LabelChanged(void);
        void CmdStatesChanged(void);
};

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/

#endif   /* end of "#ifndef __DOC_H_" */
