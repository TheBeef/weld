/*******************************************************************************
 * FILENAME:
 *    UINewDiffDialog.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the API for the new comparison dialog.  The dialog only
 *    shows the widgets, the program decides what they do.
 *
 *    The UI sends events to the program by calling NDD_Event().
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
#ifndef __UINEWDIFFDIALOG_H_
#define __UINEWDIFFDIALOG_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/UIControl.h"
#include "UI/UIMainWindow.h"

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
/* The type of comparison (must match the order of the tabs in the UI) */
typedef enum
{
    e_UINDD_Page_File=0,
    e_UINDD_Page_Folder,
    e_UINDD_Page_VC,
    e_UINDD_Page_Patch,
    e_UINDD_PageMAX
} e_UINDD_PageType;

typedef enum
{
    e_UINDD_Button_FileBrowse0=0,
    e_UINDD_Button_FileBrowse1,
    e_UINDD_Button_FileBrowse2,
    e_UINDD_Button_FolderBrowse0,
    e_UINDD_Button_FolderBrowse1,
    e_UINDD_Button_FolderBrowse2,
    e_UINDD_Button_VCBrowse,
    e_UINDD_Button_PatchFolderBrowse,
    e_UINDD_Button_PatchFileBrowse,
    e_UINDD_ButtonMAX
} e_UINDD_ButtonType;

typedef enum
{
    e_UINDD_Checkbox_FileThreeWay=0,
    e_UINDD_Checkbox_FolderThreeWay,
    e_UINDD_CheckboxMAX
} e_UINDD_CheckboxType;

typedef enum
{
    e_UINDD_TextInput_File0=0,
    e_UINDD_TextInput_File1,
    e_UINDD_TextInput_File2,
    e_UINDD_TextInput_Folder0,
    e_UINDD_TextInput_Folder1,
    e_UINDD_TextInput_Folder2,
    e_UINDD_TextInput_VCFolder,
    e_UINDD_TextInput_PatchFolder,
    e_UINDD_TextInput_PatchFile,
    e_UINDD_TextInputMAX
} e_UINDD_TextInputType;

typedef enum
{
    e_UINDD_Label_File1=0,
    e_UINDD_Label_File2,
    e_UINDD_Label_Folder1,
    e_UINDD_Label_Folder2,
    e_UINDD_LabelMAX
} e_UINDD_LabelType;

typedef enum
{
    e_NDDEvent_BttnTriggered=0,     // A button was clicked
    e_NDDEvent_CheckboxChange,      // A checkbox was checked / unchecked
    e_NDDEvent_OkPressed,           // OK was pressed (false = stay open)
    e_NDDEventMAX
} e_NDDEventType;

struct NDDEventDataBttn
{
    e_UINDD_ButtonType BttnID;
};

struct NDDEventDataCheckbox
{
    e_UINDD_CheckboxType BoxID;
    bool Checked;
};

union NDDEventData
{
    struct NDDEventDataBttn Bttn;
    struct NDDEventDataCheckbox Checkbox;
};

struct NDDEvent
{
    e_NDDEventType EventType;
    union NDDEventData Info;
};

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
bool UIAlloc_NewDiffDialog(t_UIMainWindow *Win);
bool UIShow_NewDiffDialog(void);
void UIFree_NewDiffDialog(void);
t_UITabCtrl *UINDD_GetPageTabs(void);
t_UIButtonCtrl *UINDD_GetButton(e_UINDD_ButtonType UIObj);
t_UICheckboxCtrl *UINDD_GetCheckbox(e_UINDD_CheckboxType UIObj);
t_UITextInputCtrl *UINDD_GetTextInput(e_UINDD_TextInputType UIObj);
t_UILabelCtrl *UINDD_GetLabel(e_UINDD_LabelType UIObj);

/* Provided by the program (not the UI) */
bool NDD_Event(const struct NDDEvent *Event);

#endif   /* end of "#ifndef __UINEWDIFFDIALOG_H_" */
