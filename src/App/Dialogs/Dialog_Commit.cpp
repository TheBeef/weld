/*******************************************************************************
 * FILENAME:
 *    Dialog_Commit.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the logic for the commit dialog.  The UI only shows the
 *    widgets and sends events to CTD_Event().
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
#include "App/Dialogs/Dialog_Commit.h"
#include "OS/OSFile.h"
#include "UI/UICommitDialog.h"
#include <stdint.h>

/*** DEFINES                  ***/
/* The item IDs in the history combo box */
#define HISTORY_ID_NONE             0
#define HISTORY_ID_FIRST            1       // + index into the history

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/
static void CTD_UseHistory(uintptr_t ItemID);

/*** VARIABLE DEFINITIONS     ***/
/* The request being filled in (NULL if the dialog isn't open) */
static struct CommitRequest *m_CTD_Req;

/*******************************************************************************
 * NAME:
 *    RunCommitDialog
 *
 * SYNOPSIS:
 *    bool RunCommitDialog(t_UIMainWindow *Win,struct CommitRequest &Req);
 *
 * PARAMETERS:
 *    Win [I] -- The parent window
 *    Req [I/O] -- The files, the starting message and history.  Message is
 *                 filled in with what the user typed.
 *
 * FUNCTION:
 *    Asks for a commit message.
 *
 * RETURNS:
 *    true -- The user pressed OK (and there is a message)
 *    false -- The user cancelled, the message was empty or there was an error
 *
 * SEE ALSO:
 *    CTD_Event()
 ******************************************************************************/
bool RunCommitDialog(t_UIMainWindow *Win,struct CommitRequest &Req)
{
    t_UIComboBoxCtrl *History;
    std::string Files;
    unsigned int r;
    bool RetValue;

    if(!UIAlloc_CommitDialog(Win))
        return false;
    m_CTD_Req=&Req;

    for(r=0;r<Req.Files.size();r++)
        Files+=OS_ToNativePath(Req.Files[r])+"\n";
    UISetMultiLineTextCtrlText(UICTD_GetMultiLineText(
            e_UICTD_MultiLineText_Files),Files);
    UISetMultiLineTextCtrlText(UICTD_GetMultiLineText(
            e_UICTD_MultiLineText_Message),Req.Message);

    /* The first item is blank (nothing picked).  The others show the first
       line of each message. */
    History=UICTD_GetComboBox(e_UICTD_ComboBox_History);
    UIAddItem2ComboBox(History,"",HISTORY_ID_NONE);
    for(r=0;r<Req.History.size();r++)
    {
        UIAddItem2ComboBox(History,Req.History[r].substr(0,
                Req.History[r].find('\n')),HISTORY_ID_FIRST+r);
    }

    if(Req.ShowMargin)
        UICTD_SetMessageMargin(Req.Margin);

    RetValue=UIShow_CommitDialog();
    if(RetValue)
    {
        UIGetMultiLineTextCtrlText(UICTD_GetMultiLineText(
                e_UICTD_MultiLineText_Message),Req.Message);
        if(Req.Message.empty())
            RetValue=false;
    }

    UIFree_CommitDialog();
    m_CTD_Req=NULL;

    return RetValue;
}

/*******************************************************************************
 * NAME:
 *    CTD_Event
 *
 * SYNOPSIS:
 *    bool CTD_Event(const struct CTDEvent *Event);
 *
 * PARAMETERS:
 *    Event [I] -- The event from the UI
 *
 * FUNCTION:
 *    Handles events from the UI's commit dialog.
 *
 * RETURNS:
 *    true -- Accept the event
 *    false -- Cancel the event
 *
 * SEE ALSO:
 *    RunCommitDialog()
 ******************************************************************************/
bool CTD_Event(const struct CTDEvent *Event)
{
    if(m_CTD_Req==NULL)
        return true;

    switch(Event->EventType)
    {
        case e_CTDEvent_ComboBoxPicked:
            switch(Event->Info.ComboBox.BoxID)
            {
                case e_UICTD_ComboBox_History:
                    CTD_UseHistory(Event->Info.ComboBox.ItemID);
                break;
                case e_UICTD_ComboBoxMAX:
                default:
                break;
            }
        break;
        case e_CTDEventMAX:
        default:
        break;
    }
    return true;
}

/*******************************************************************************
 * NAME:
 *    CTD_UseHistory
 *
 * SYNOPSIS:
 *    static void CTD_UseHistory(uintptr_t ItemID);
 *
 * PARAMETERS:
 *    ItemID [I] -- The ID of the history item the user picked
 *
 * FUNCTION:
 *    Replaces the commit message with one from the history.  Picking the blank
 *    item leaves the message alone.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static void CTD_UseHistory(uintptr_t ItemID)
{
    if(ItemID<HISTORY_ID_FIRST ||
            ItemID-HISTORY_ID_FIRST>=m_CTD_Req->History.size())
    {
        return;
    }
    UISetMultiLineTextCtrlText(UICTD_GetMultiLineText(
            e_UICTD_MultiLineText_Message),
            m_CTD_Req->History[ItemID-HISTORY_ID_FIRST]);
}
