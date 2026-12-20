/*******************************************************************************
 * FILENAME:
 *    UINewVersionCheckDialog.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the API for the check for a new version dialog.  The
 *    dialog only shows the widgets, the program decides what they do.
 *
 *    The UI sends events to the program by calling NVC_Event().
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
#ifndef __UINEWVERSIONCHECKDIALOG_H_
#define __UINEWVERSIONCHECKDIALOG_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/UIControl.h"
#include "UI/UIMainWindow.h"

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
/* The list of things being done (in order) */
typedef enum
{
    e_UINVC_Step_Connect=0,
    e_UINVC_Step_Reading,
    e_UINVC_Step_Check,
    e_UINVC_StepMAX
} e_UINVC_StepType;

typedef enum
{
    e_UINVC_StepMode_Clear=0,       // Not started
    e_UINVC_StepMode_Doing,
    e_UINVC_StepMode_Done,
    e_UINVC_StepModeMAX
} e_UINVC_StepModeType;

typedef enum
{
    e_UINVC_Button_GotoDownloadPage=0,
    e_UINVC_Button_Ok,              // Doesn't send events, closes the dialog
    e_UINVC_ButtonMAX
} e_UINVC_ButtonType;

typedef enum
{
    e_UINVC_Label_Result=0,
    e_UINVC_LabelMAX
} e_UINVC_LabelType;

typedef enum
{
    e_NVCEvent_BttnTriggered=0,     // A button was clicked
    e_NVCEventMAX
} e_NVCEventType;

struct NVCEventDataBttn
{
    e_UINVC_ButtonType BttnID;
};

union NVCEventData
{
    struct NVCEventDataBttn Bttn;
};

struct NVCEvent
{
    e_NVCEventType EventType;
    union NVCEventData Info;
};

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
bool UIAlloc_NewVersionCheckDialog(t_UIMainWindow *Win);
void UIShow_NewVersionCheckDialog(void);
void UIFree_NewVersionCheckDialog(void);
t_UIButtonCtrl *UINVC_GetButton(e_UINVC_ButtonType UIObj);
t_UILabelCtrl *UINVC_GetLabel(e_UINVC_LabelType UIObj);
void UINVC_SetStepMode(e_UINVC_StepType Step,e_UINVC_StepModeType Mode);

/* Provided by the program (not the UI) */
bool NVC_Event(const struct NVCEvent *Event);

#endif   /* end of "#ifndef __UINEWVERSIONCHECKDIALOG_H_" */
