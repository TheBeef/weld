/*******************************************************************************
 * FILENAME:
 *    W32_FilterTable.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the table for editing the filters in the preferences
 *    dialog.  The Windows list control can only edit the first column, so
 *    this adds editing to the others.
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
#ifndef __W32_FILTERTABLE_H_
#define __W32_FILTERTABLE_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/Win32/W32_Common.h"
#include <string>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/

/***  CLASS DEFINITIONS                ***/
class W32FilterTable
{
    public:
        W32FilterTable();
        void Attach(HWND NewList);
        int AddRow(bool Active,const std::string &Label,
                const std::string &Pattern);
        void RemoveRow(int Row);
        int GetRowCount(void);
        void GetRow(int Row,bool &Active,std::string &Label,
                std::string &Pattern);
        int GetSelectedRow(void);
        void EditRow(int Row);
        bool OnNotify(NMHDR *Info);

    private:
        HWND List;
        HWND EditBox;           // NULL if a cell isn't being edited
        int EditingRow;
        int EditingCol;

        static LRESULT CALLBACK ListProc(HWND Win,UINT Msg,WPARAM wParam,
                LPARAM lParam,UINT_PTR ID,DWORD_PTR This);
        static LRESULT CALLBACK EditProc(HWND Win,UINT Msg,WPARAM wParam,
                LPARAM lParam,UINT_PTR ID,DWORD_PTR This);
        void StartEdit(int Row,int Col);
        void EndEdit(bool Save);
        std::string GetCell(int Row,int Col);
        void SetCell(int Row,int Col,const std::string &Text);
        void SelectRow(int Row);
};

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/

#endif   /* end of "#ifndef __W32_FILTERTABLE_H_" */
