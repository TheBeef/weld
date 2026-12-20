/*******************************************************************************
 * FILENAME:
 *    UIControl.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the API for the simple widgets (buttons, checkboxes, text
 *    inputs, etc) that are in the dialogs.  The program gets a handle to a
 *    widget from the dialog it is in (for example UINDD_GetCheckbox()) and
 *    then uses these functions to read / change it.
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
#ifndef __UICONTROL_H_
#define __UICONTROL_H_

/***  HEADER FILES TO INCLUDE          ***/
#include <stdint.h>
#include <string>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
/* Opaque handles for each type of widget */
struct UIButton;
typedef struct UIButton t_UIButtonCtrl;

struct UICheckbox;
typedef struct UICheckbox t_UICheckboxCtrl;

struct UIComboBox;
typedef struct UIComboBox t_UIComboBoxCtrl;

struct UIGroupBox;
typedef struct UIGroupBox t_UIGroupBoxCtrl;

struct UILabel;
typedef struct UILabel t_UILabelCtrl;

struct UIMultiLineTextInput;
typedef struct UIMultiLineTextInput t_UIMultiLineTextInputCtrl;

struct UINumberInput;
typedef struct UINumberInput t_UINumberInputCtrl;

struct UIRadioBttn;
typedef struct UIRadioBttn t_UIRadioBttnCtrl;

struct UITabCtrl;
typedef struct UITabCtrl t_UITabCtrl;

struct UITextInput;
typedef struct UITextInput t_UITextInputCtrl;

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
/* Button */
void UIEnableButton(t_UIButtonCtrl *Bttn,bool Enable);
void UIMakeButtonVisible(t_UIButtonCtrl *Bttn,bool Visible);

/* Checkbox */
void UICheckCheckbox(t_UICheckboxCtrl *Checkbox,bool Checked);
bool UIGetCheckboxCheckStatus(t_UICheckboxCtrl *Checkbox);

/* ComboBox */
void UIAddItem2ComboBox(t_UIComboBoxCtrl *ComboBox,const std::string &Label,
        uintptr_t ID);
void UISetComboBoxSelectedIndex(t_UIComboBoxCtrl *ComboBox,int Index);
int UIGetComboBoxSelectedIndex(t_UIComboBoxCtrl *ComboBox);

/* GroupBox */
void UIMakeGroupBoxVisible(t_UIGroupBoxCtrl *GroupBox,bool Visible);

/* Label */
void UISetLabelText(t_UILabelCtrl *Label,const char *Text);
void UIMakeLabelVisible(t_UILabelCtrl *Label,bool Visible);

/* MultiLineTextInput */
void UISetMultiLineTextCtrlText(t_UIMultiLineTextInputCtrl *TextInput,
        const std::string &Text);
void UIGetMultiLineTextCtrlText(t_UIMultiLineTextInputCtrl *TextInput,
        std::string &Text);

/* NumberInput */
void UIEnableNumberInputCtrl(t_UINumberInputCtrl *NumberInput,bool Enable);
void UISetNumberInputCtrlValue(t_UINumberInputCtrl *NumberInput,int Value);
int UIGetNumberInputCtrlValue(t_UINumberInputCtrl *NumberInput);

/* RadioBttn */
void UISelectRadioBttn(t_UIRadioBttnCtrl *RadioBttn);
bool UIIsRadioBttnSelected(t_UIRadioBttnCtrl *RadioBttn);

/* TabCtrl */
void UITabCtrlMakeTabActiveUsingIndex(t_UITabCtrl *TabCtrl,int Index);
int UITabCtrlGetActiveTabIndex(t_UITabCtrl *TabCtrl);

/* TextInput */
void UIEnableTextCtrl(t_UITextInputCtrl *TextInput,bool Enable);
void UISetTextCtrlText(t_UITextInputCtrl *TextInput,const std::string &Text);
void UIGetTextCtrlText(t_UITextInputCtrl *TextInput,std::string &Text);
void UIMakeTextCtrlVisible(t_UITextInputCtrl *TextInput,bool Visible);

#endif   /* end of "#ifndef __UICONTROL_H_" */
