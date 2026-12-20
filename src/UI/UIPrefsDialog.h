/*******************************************************************************
 * FILENAME:
 *    UIPrefsDialog.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the API for the preferences dialog.  The dialog only shows
 *    the widgets, the program decides what they do.
 *
 *    The UI sends events to the program by calling PRD_Event().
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
#ifndef __UIPREFSDIALOG_H_
#define __UIPREFSDIALOG_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/UIControl.h"
#include "UI/UIMainWindow.h"
#include <string>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
typedef enum
{
    e_UIPRD_Button_FileFilterAdd=0,
    e_UIPRD_Button_FileFilterRemove,
    e_UIPRD_Button_TextFilterAdd,
    e_UIPRD_Button_TextFilterRemove,
    e_UIPRD_Button_NewVersionCheckNow,
    e_UIPRD_ButtonMAX
} e_UIPRD_ButtonType;

typedef enum
{
    e_UIPRD_Checkbox_UseSystemFont=0,
    e_UIPRD_Checkbox_InsertSpaces,
    e_UIPRD_Checkbox_ShowLineNumbers,
    e_UIPRD_Checkbox_ShowWhitespace,
    e_UIPRD_Checkbox_HighlightCurrentLine,
    e_UIPRD_Checkbox_WrapLines,
    e_UIPRD_Checkbox_ShowOverviewMap,
    e_UIPRD_Checkbox_UseSystemEditor,
    e_UIPRD_Checkbox_IgnoreBlankLines,
    e_UIPRD_Checkbox_ShallowComparison,
    e_UIPRD_Checkbox_IgnoreSymlinks,
    e_UIPRD_Checkbox_FolderFilterText,
    e_UIPRD_Checkbox_ShowSize,
    e_UIPRD_Checkbox_ShowModTime,
    e_UIPRD_Checkbox_ShowPermissions,
    e_UIPRD_Checkbox_ShowCommitMargin,
    e_UIPRD_Checkbox_BreakCommitMessage,
    e_UIPRD_CheckboxMAX
} e_UIPRD_CheckboxType;

typedef enum
{
    e_UIPRD_ComboBox_TimeResolution=0,
    e_UIPRD_ComboBox_VersionOrder,
    e_UIPRD_ComboBox_MergeOrder,
    e_UIPRD_ComboBoxMAX
} e_UIPRD_ComboBoxType;

typedef enum
{
    e_UIPRD_NumberInput_FontSize=0,
    e_UIPRD_NumberInput_TabWidth,
    e_UIPRD_NumberInput_CommitMargin,
    e_UIPRD_NumberInputMAX
} e_UIPRD_NumberInputType;

typedef enum
{
    e_UIPRD_RadioBttn_NewVersion_Never=0,
    e_UIPRD_RadioBttn_NewVersion_OnStartup,
    e_UIPRD_RadioBttn_NewVersion_Daily,
    e_UIPRD_RadioBttn_NewVersion_Monthly,
    e_UIPRD_RadioBttn_NewVersion_Yearly,
    e_UIPRD_RadioBttnMAX
} e_UIPRD_RadioBttnType;

/* The pages the dialog can be opened to */
typedef enum
{
    e_UIPRD_Page_Editor=0,
    e_UIPRD_Page_NewVersion,
    e_UIPRD_PageMAX
} e_UIPRD_PageType;

typedef enum
{
    e_UIPRD_TextInput_CustomEditor=0,
    e_UIPRD_TextInputMAX
} e_UIPRD_TextInputType;

typedef enum
{
    e_UIPRD_FilterTable_File=0,
    e_UIPRD_FilterTable_Text,
    e_UIPRD_FilterTableMAX
} e_UIPRD_FilterTableType;

typedef enum
{
    e_PRDEvent_BttnTriggered=0,     // A button was clicked
    e_PRDEvent_CheckboxChange,      // A checkbox was checked / unchecked
    e_PRDEventMAX
} e_PRDEventType;

struct PRDEventDataBttn
{
    e_UIPRD_ButtonType BttnID;
};

struct PRDEventDataCheckbox
{
    e_UIPRD_CheckboxType BoxID;
    bool Checked;
};

union PRDEventData
{
    struct PRDEventDataBttn Bttn;
    struct PRDEventDataCheckbox Checkbox;
};

struct PRDEvent
{
    e_PRDEventType EventType;
    union PRDEventData Info;
};

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
bool UIAlloc_PrefsDialog(t_UIMainWindow *Win);
bool UIShow_PrefsDialog(void);
void UIFree_PrefsDialog(void);
t_UICheckboxCtrl *UIPRD_GetCheckbox(e_UIPRD_CheckboxType UIObj);
t_UIComboBoxCtrl *UIPRD_GetComboBox(e_UIPRD_ComboBoxType UIObj);
t_UINumberInputCtrl *UIPRD_GetNumberInput(e_UIPRD_NumberInputType UIObj);
t_UIRadioBttnCtrl *UIPRD_GetRadioBttn(e_UIPRD_RadioBttnType UIObj);
t_UITextInputCtrl *UIPRD_GetTextInput(e_UIPRD_TextInputType UIObj);
void UIPRD_ShowPage(e_UIPRD_PageType Page);

/* The font picker */
void UIPRD_EnableFontFamily(bool Enable);
void UIPRD_SetFontFamily(const std::string &Family);
void UIPRD_GetFontFamily(std::string &Family);

/* The filter tables */
int UIPRD_AddFilterRow(e_UIPRD_FilterTableType Table,bool Active,
        const std::string &Label,const std::string &Pattern);
void UIPRD_RemoveFilterRow(e_UIPRD_FilterTableType Table,int Row);
int UIPRD_GetFilterRowCount(e_UIPRD_FilterTableType Table);
void UIPRD_GetFilterRow(e_UIPRD_FilterTableType Table,int Row,bool &Active,
        std::string &Label,std::string &Pattern);
int UIPRD_GetSelectedFilterRow(e_UIPRD_FilterTableType Table);
void UIPRD_EditFilterRow(e_UIPRD_FilterTableType Table,int Row);

/* Provided by the program (not the UI) */
bool PRD_Event(const struct PRDEvent *Event);

#endif   /* end of "#ifndef __UIPREFSDIALOG_H_" */
