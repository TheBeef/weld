/*******************************************************************************
 * FILENAME:
 *    DirDiff.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the folder comparison document.  It runs the folder
 *    scan, shows the results in the UI's folder view and does the folder
 *    actions (compare, copy, delete).
 *
 * COPYRIGHT:
 *    Copyright 2026 by Paul Hutchinson
 *    Derived from Meld, Copyright (C) 2002-2006 Stephen Kennedy,
 *    2009-2026 Kai Willadsen.
 *
 *    This program is free software; you can redistribute it and/or modify
 *    it under the terms of the GNU General Public License as published by
 *    the Free Software Foundation; either version 2 of the License, or (at
 *    your option) any later version.
 *
 ******************************************************************************/
#ifndef __DIRDIFF_H_
#define __DIRDIFF_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "App/Doc.h"
#include "App/MainWindow.h"
#include "DirCompare/DirCompare.h"
#include "UI/UIDirDiffView.h"
#include "UI/UISystem.h"
#include "VFS/VFS.h"
#include <map>
#include <string>
#include <vector>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/

/***  CLASS DEFINITIONS                ***/
class DirDiff : public Doc
{
    public:
        DirDiff(MainWindow *Owner,int Panes);
        ~DirDiff();
        bool Init(void);
        void SetPatch(const t_VFSHold &Folder,
                const std::vector<std::string> &Problems);
        void SetFolders(const std::vector<std::string> &Paths);
        bool HandleEvent(const struct UIDDVEvent *Event);
        void ScanStep(void);

        e_DocTypeType GetDocType(void) {return e_DocType_DirDiff;}
        t_UITabContent *GetTabContent(void);
        std::string GetLabel(void);
        std::string GetToolTip(void);
        void HandleCmd(e_CmdType Cmd);
        void UpdateCmdStates(void);
        bool RequestClose(void);
        void SettingsChanged(unsigned int What);
        void FileChanged(const std::string &Path);
        bool IsBusy(void);

    private:
        t_UIDirDiffView *View;
        int NumPanes;
        std::string Folders[DIRCMP_MAX_PANES];
        t_VFSHold Holds[DIRCMP_MAX_PANES];  // For the virtual folders
        DirNode *Root;
        DirScanner *Scanner;
        t_UITimer *ScanTimer;
        std::map<DirNode *,t_UIDDVRow *> Rows;
        std::map<DirNode *,std::vector<DirNode *> > UIChildren;
        std::vector<FilterEntry> NameFilters;
        std::vector<FilterEntry> TextFilters;
        DirCmpOptions Opts;
        DirNode *Marked;
        int MarkedPane;

        void MakeOptions(void);
        void Refresh(void);
        void StopScan(void);
        void FinishScan(void);
        void SyncNode(DirNode *Node);
        void SyncRowCells(DirNode *Node);
        void GetCell(DirNode *Node,int Pane,struct UIDDVCell &Cell);
        void ForgetUIRows(DirNode *Node);
        void RemoveUIRow(DirNode *Node);
        bool NodeExists(DirNode *Node,DirNode *Find);
        std::vector<DirNode *> SelectedNodes(void);
        void RunDiffFromNode(DirNode *Node);
        void CopySelected(int Direction);
        void RenameSelected(void);
        DirNode *AddEntryNode(DirNode *Parent,const std::string &Name);
        void DeleteSelected(void);
        void RemoveIfFiltered(DirNode *Node);
        void RescanNode(DirNode *Node);
        void MarkSelected(void);
        void CompareMarked(void);
        void OpenExternal(void);
        void ListShownNodes(DirNode *Node,std::vector<DirNode *> &List);
        void MoveToChange(int Direction);
        void FindName(void);
        void BrowseForFolder(int Pane);
        bool AskLoseChanges(int Pane);
        DirNode *FindNode(DirNode *Node,const std::string &Path);
};

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/

#endif   /* end of "#ifndef __DIRDIFF_H_" */
