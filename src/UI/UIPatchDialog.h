/*******************************************************************************
 * FILENAME:
 *    UIPatchDialog.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the API for the "Format as Patch" dialog.  The dialog only
 *    shows the widgets, the program decides what they do.
 *
 *    The UI sends events to the program by calling PTD_Event().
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
#ifndef __UIPATCHDIALOG_H_
#define __UIPATCHDIALOG_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/UIControl.h"
#include "UI/UIMainWindow.h"

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
typedef enum
{
    e_UIPTD_Button_Copy=0,
    e_UIPTD_Button_Save,
    e_UIPTD_ButtonMAX
} e_UIPTD_ButtonType;

typedef enum
{
    e_UIPTD_Checkbox_Reverse=0,
    e_UIPTD_CheckboxMAX
} e_UIPTD_CheckboxType;

typedef enum
{
    e_UIPTD_RadioBttn_LeftSide=0,
    e_UIPTD_RadioBttn_RightSide,
    e_UIPTD_RadioBttnMAX
} e_UIPTD_RadioBttnType;

typedef enum
{
    e_UIPTD_GroupBox_Side=0,
    e_UIPTD_GroupBoxMAX
} e_UIPTD_GroupBoxType;

typedef enum
{
    e_UIPTD_MultiLineText_Patch=0,
    e_UIPTD_MultiLineTextMAX
} e_UIPTD_MultiLineTextType;

typedef enum
{
    e_PTDEvent_BttnTriggered=0,     // A button was clicked
    e_PTDEvent_CheckboxChange,      // A checkbox was checked / unchecked
    e_PTDEvent_RadioBttnSelected,   // A radio button was selected
    e_PTDEventMAX
} e_PTDEventType;

struct PTDEventDataBttn
{
    e_UIPTD_ButtonType BttnID;
};

struct PTDEventDataCheckbox
{
    e_UIPTD_CheckboxType BoxID;
    bool Checked;
};

struct PTDEventDataRadioBttn
{
    e_UIPTD_RadioBttnType BttnID;
};

union PTDEventData
{
    struct PTDEventDataBttn Bttn;
    struct PTDEventDataCheckbox Checkbox;
    struct PTDEventDataRadioBttn RadioBttn;
};

struct PTDEvent
{
    e_PTDEventType EventType;
    union PTDEventData Info;
};

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
bool UIAlloc_PatchDialog(t_UIMainWindow *Win);
void UIShow_PatchDialog(void);
void UIClose_PatchDialog(void);
void UIFree_PatchDialog(void);
t_UICheckboxCtrl *UIPTD_GetCheckbox(e_UIPTD_CheckboxType UIObj);
t_UIRadioBttnCtrl *UIPTD_GetRadioBttn(e_UIPTD_RadioBttnType UIObj);
t_UIGroupBoxCtrl *UIPTD_GetGroupBox(e_UIPTD_GroupBoxType UIObj);
t_UIMultiLineTextInputCtrl *UIPTD_GetMultiLineText(
        e_UIPTD_MultiLineTextType UIObj);

/* Provided by the program (not the UI) */
bool PTD_Event(const struct PTDEvent *Event);

#endif   /* end of "#ifndef __UIPATCHDIALOG_H_" */
