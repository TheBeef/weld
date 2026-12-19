/*******************************************************************************
 * FILENAME:
 *    VCView.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the version control document.  It shows the state of
 *    the files in a working copy and runs version control commands.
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
#ifndef __VCVIEW_H_
#define __VCVIEW_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "App/Doc.h"
#include "App/MainWindow.h"
#include "UI/UIVCView.h"
#include "VC/VC.h"
#include <string>
#include <vector>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/

/***  CLASS DEFINITIONS                ***/
class VCView : public Doc
{
    public:
        VCView(MainWindow *Owner);
        ~VCView();
        bool Init(void);
        void SetLocation(const std::string &Path);
        void RunDiff(const std::string &Path);
        void ResolveConflict(const std::string &Path);
        bool HandleEvent(const struct UIVCVEvent *Event);

        e_DocTypeType GetDocType(void) {return e_DocType_VCView;}
        t_UITabContent *GetTabContent(void);
        std::string GetLabel(void);
        std::string GetToolTip(void);
        void HandleCmd(e_CmdType Cmd);
        void UpdateCmdStates(void);
        bool RequestClose(void);
        void SettingsChanged(unsigned int What);
        void FileChanged(const std::string &Path);

    private:
        struct VCNode
        {
            VCEntry Entry;
            bool Placeholder;
            t_UIVCVRow *Row;
        };

        t_UIVCView *View;
        VCBase *VC;
        std::string Location;
        std::vector<std::string> VCNames;
        std::vector<VCNode *> Nodes;    // In the order the rows are shown
        std::vector<std::string> TempFiles;

        void ClearNodes(void);
        void Refresh(void);
        void Populate(void);
        t_UIVCVRow *AddNodeRow(t_UIVCVRow *Parent,const VCEntry &Entry,
                bool Placeholder,const std::string &Root);
        bool PassesFilters(const VCEntry &Entry);
        std::vector<VCNode *> SelectedNodes(void);
        std::vector<std::string> SelectedPaths(void);
        void RunCommands(const std::vector<VCCommand> &Cmds);
        void DoAction(e_VCActionType Action);
        void DoCommit(void);
        void UseVC(const std::string &Name);
        void MoveToChange(int Direction);
        void BrowseForLocation(void);
};

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/

#endif   /* end of "#ifndef __VCVIEW_H_" */
