/*******************************************************************************
 * FILENAME:
 *    Doc.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the common parts of the document base class.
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
#include "App/Doc.h"
#include "App/MainWindow.h"

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    Doc::Doc
 *
 * SYNOPSIS:
 *    Doc::Doc(MainWindow *Owner);
 *    Doc::~Doc();
 *
 * PARAMETERS:
 *    Owner [I] -- The main window this document is in
 *
 * FUNCTION:
 *    Constructor / destructor.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
Doc::Doc(MainWindow *Owner)
{
    MW=Owner;
}

Doc::~Doc()
{
}

/*******************************************************************************
 * NAME:
 *    Doc::FileChanged
 *
 * SYNOPSIS:
 *    void Doc::FileChanged(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The file that changed
 *
 * FUNCTION:
 *    Called when another document saved a file.  The default does nothing.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    MainWindow::NotifyFileChanged()
 ******************************************************************************/
void Doc::FileChanged(const std::string &Path)
{
    (void)Path;
}

/*******************************************************************************
 * NAME:
 *    Doc::Activated
 *
 * SYNOPSIS:
 *    void Doc::Activated(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Called when this document's tab becomes the current tab.  The default
 *    does nothing.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void Doc::Activated(void)
{
}

/*******************************************************************************
 * NAME:
 *    Doc::IsBusy
 *
 * SYNOPSIS:
 *    bool Doc::IsBusy(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Checks if the document is doing a long job (enables Stop).
 *
 * RETURNS:
 *    true -- The document is busy
 *    false -- The document is idle
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool Doc::IsBusy(void)
{
    return false;
}

/*******************************************************************************
 * NAME:
 *    Doc::EnableCmd
 *
 * SYNOPSIS:
 *    void Doc::EnableCmd(e_CmdType Cmd,bool Enable);
 *    void Doc::CheckCmd(e_CmdType Cmd,bool Checked);
 *
 * PARAMETERS:
 *    Cmd [I] -- The command
 *    Enable [I] -- Enable the command
 *    Checked [I] -- Check the command
 *
 * FUNCTION:
 *    Helpers to change the state of the main window's commands.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void Doc::EnableCmd(e_CmdType Cmd,bool Enable)
{
    UIMW_EnableCmd(MW->GetUIWindow(),Cmd,Enable);
}

void Doc::CheckCmd(e_CmdType Cmd,bool Checked)
{
    UIMW_CheckCmd(MW->GetUIWindow(),Cmd,Checked);
}

/*******************************************************************************
 * NAME:
 *    Doc::LabelChanged
 *
 * SYNOPSIS:
 *    void Doc::LabelChanged(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Tells the main window this document's label changed.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void Doc::LabelChanged(void)
{
    MW->UpdateTabLabel(this);
}

/*******************************************************************************
 * NAME:
 *    Doc::CmdStatesChanged
 *
 * SYNOPSIS:
 *    void Doc::CmdStatesChanged(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Asks the main window to update the command states (if this document
 *    is the current one).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void Doc::CmdStatesChanged(void)
{
    if(MW->GetCurrentDoc()==this)
        MW->UpdateCmdStates();
}
