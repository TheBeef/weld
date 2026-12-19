/*******************************************************************************
 * FILENAME:
 *    UICommitDialog.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the API for the commit dialog.  The dialog only shows the
 *    widgets, the program decides what they do.
 *
 *    The UI sends events to the program by calling CTD_Event().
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
#ifndef __UICOMMITDIALOG_H_
#define __UICOMMITDIALOG_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/UIControl.h"
#include "UI/UIMainWindow.h"
#include <stdint.h>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
typedef enum
{
    e_UICTD_ComboBox_History=0,
    e_UICTD_ComboBoxMAX
} e_UICTD_ComboBoxType;

typedef enum
{
    e_UICTD_MultiLineText_Files=0,
    e_UICTD_MultiLineText_Message,
    e_UICTD_MultiLineTextMAX
} e_UICTD_MultiLineTextType;

typedef enum
{
    e_CTDEvent_ComboBoxPicked=0,    // The user picked an item
    e_CTDEventMAX
} e_CTDEventType;

struct CTDEventDataComboBox
{
    e_UICTD_ComboBoxType BoxID;
    uintptr_t ItemID;       // The ID given to UIAddItem2ComboBox()
};

union CTDEventData
{
    struct CTDEventDataComboBox ComboBox;
};

struct CTDEvent
{
    e_CTDEventType EventType;
    union CTDEventData Info;
};

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
bool UIAlloc_CommitDialog(t_UIMainWindow *Win);
bool UIShow_CommitDialog(void);
void UIFree_CommitDialog(void);
t_UIComboBoxCtrl *UICTD_GetComboBox(e_UICTD_ComboBoxType UIObj);
t_UIMultiLineTextInputCtrl *UICTD_GetMultiLineText(
        e_UICTD_MultiLineTextType UIObj);
void UICTD_SetMessageMargin(int Column);

/* Provided by the program (not the UI) */
bool CTD_Event(const struct CTDEvent *Event);

#endif   /* end of "#ifndef __UICOMMITDIALOG_H_" */
