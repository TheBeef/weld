/*******************************************************************************
 * FILENAME:
 *    W32_Control.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Win32 version of the functions for the simple widgets
 *    (buttons, checkboxes, text inputs, etc) that are in the dialogs.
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
#include "UI/Win32/W32_Control.h"
#include "OS/Win/Win_Str.h"
#include <stdlib.h>

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/
template<class t_Ctrl>
static HWND ToWindow(t_Ctrl *Ctrl);
static void ShowCtrl(HWND Win,bool Visible);

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    ToWindow
 *
 * SYNOPSIS:
 *    template<class t_Ctrl> static HWND ToWindow(t_Ctrl *Ctrl);
 *    static void ShowCtrl(HWND Win,bool Visible);
 *
 * PARAMETERS:
 *    Ctrl [I] -- The UI handle
 *    Win [I] -- The control
 *    Visible [I] -- Show the control
 *
 * FUNCTION:
 *    ToWindow() converts a UI handle into the Win32 control.  ShowCtrl() shows
 *    or hides a control.
 *
 * RETURNS:
 *    The control (ToWindow()).
 *
 * SEE ALSO:
 *    W32_Control.h/W32Control()
 ******************************************************************************/
template<class t_Ctrl>
static HWND ToWindow(t_Ctrl *Ctrl)
{
    return reinterpret_cast<HWND>(Ctrl);
}

static void ShowCtrl(HWND Win,bool Visible)
{
    ShowWindow(Win,Visible?SW_SHOWNA:SW_HIDE);
}

/*******************************************************************************
 * NAME:
 *    UIEnableButton
 *
 * SYNOPSIS:
 *    void UIEnableButton(t_UIButtonCtrl *Bttn,bool Enable);
 *    void UIMakeButtonVisible(t_UIButtonCtrl *Bttn,bool Visible);
 *    void UIMakeLabelVisible(t_UILabelCtrl *Label,bool Visible);
 *    void UIMakeTextCtrlVisible(t_UITextInputCtrl *TextInput,bool Visible);
 *
 * PARAMETERS:
 *    Bttn [I] -- The button
 *    Label [I] -- The label
 *    TextInput [I] -- The text input
 *    Enable [I] -- Let the user use it
 *    Visible [I] -- Show it
 *
 * FUNCTION:
 *    Enables or shows / hides a widget.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    UIMakeGroupBoxVisible()
 ******************************************************************************/
void UIEnableButton(t_UIButtonCtrl *Bttn,bool Enable)
{
    HWND Ctrl=ToWindow(Bttn);

    /* The keyboard stops working if the control with the focus is disabled */
    if(!Enable && GetFocus()==Ctrl)
        SendMessageW(GetParent(Ctrl),WM_NEXTDLGCTL,0,FALSE);
    EnableWindow(Ctrl,Enable);
}

void UIMakeButtonVisible(t_UIButtonCtrl *Bttn,bool Visible)
{
    ShowCtrl(ToWindow(Bttn),Visible);
}

void UIMakeLabelVisible(t_UILabelCtrl *Label,bool Visible)
{
    ShowCtrl(ToWindow(Label),Visible);
}

void UIMakeTextCtrlVisible(t_UITextInputCtrl *TextInput,bool Visible)
{
    ShowCtrl(ToWindow(TextInput),Visible);
}

/*******************************************************************************
 * NAME:
 *    UIMakeGroupBoxVisible
 *
 * SYNOPSIS:
 *    void UIMakeGroupBoxVisible(t_UIGroupBoxCtrl *GroupBox,bool Visible);
 *
 * PARAMETERS:
 *    GroupBox [I] -- The group box
 *    Visible [I] -- Show it
 *
 * FUNCTION:
 *    Shows / hides a group box and everything that is inside it.
 *
 * RETURNS:
 *    NONE
 *
 * NOTES:
 *    To Windows a group box is just a frame, the controls inside it are not
 *    part of it.  So this finds them from where they are.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIMakeGroupBoxVisible(t_UIGroupBoxCtrl *GroupBox,bool Visible)
{
    HWND Group=ToWindow(GroupBox);
    HWND Ctrl;
    RECT Outside;
    RECT Rect;
    RECT Both;

    GetWindowRect(Group,&Outside);
    for(Ctrl=GetWindow(Group,GW_HWNDFIRST);Ctrl!=NULL;
            Ctrl=GetWindow(Ctrl,GW_HWNDNEXT))
    {
        GetWindowRect(Ctrl,&Rect);
        if(IntersectRect(&Both,&Outside,&Rect) && EqualRect(&Both,&Rect))
            ShowCtrl(Ctrl,Visible);
    }
}

/*******************************************************************************
 * NAME:
 *    UICheckCheckbox
 *
 * SYNOPSIS:
 *    void UICheckCheckbox(t_UICheckboxCtrl *Checkbox,bool Checked);
 *    bool UIGetCheckboxCheckStatus(t_UICheckboxCtrl *Checkbox);
 *
 * PARAMETERS:
 *    Checkbox [I] -- The checkbox
 *    Checked [I] -- Check it
 *
 * FUNCTION:
 *    Sets / gets if a checkbox is checked.
 *
 * RETURNS:
 *    true -- It's checked
 *    false -- It's not
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UICheckCheckbox(t_UICheckboxCtrl *Checkbox,bool Checked)
{
    SendMessageW(ToWindow(Checkbox),BM_SETCHECK,
            Checked?BST_CHECKED:BST_UNCHECKED,0);
}

bool UIGetCheckboxCheckStatus(t_UICheckboxCtrl *Checkbox)
{
    return SendMessageW(ToWindow(Checkbox),BM_GETCHECK,0,0)==BST_CHECKED;
}

/*******************************************************************************
 * NAME:
 *    UISelectRadioBttn
 *
 * SYNOPSIS:
 *    void UISelectRadioBttn(t_UIRadioBttnCtrl *RadioBttn);
 *    bool UIIsRadioBttnSelected(t_UIRadioBttnCtrl *RadioBttn);
 *
 * PARAMETERS:
 *    RadioBttn [I] -- The radio button
 *
 * FUNCTION:
 *    Selects a radio button (and unselects the others in its group) / checks
 *    if it's selected.
 *
 * RETURNS:
 *    true -- It's selected
 *    false -- It's not
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UISelectRadioBttn(t_UIRadioBttnCtrl *RadioBttn)
{
    HWND Bttn=ToWindow(RadioBttn);
    HWND Other;

    for(Other=GetNextDlgGroupItem(GetParent(Bttn),Bttn,FALSE);
            Other!=NULL && Other!=Bttn;
            Other=GetNextDlgGroupItem(GetParent(Bttn),Other,FALSE))
    {
        SendMessageW(Other,BM_SETCHECK,BST_UNCHECKED,0);
    }
    SendMessageW(Bttn,BM_SETCHECK,BST_CHECKED,0);
}

bool UIIsRadioBttnSelected(t_UIRadioBttnCtrl *RadioBttn)
{
    return SendMessageW(ToWindow(RadioBttn),BM_GETCHECK,0,0)==BST_CHECKED;
}

/*******************************************************************************
 * NAME:
 *    UIAddItem2ComboBox
 *
 * SYNOPSIS:
 *    void UIAddItem2ComboBox(t_UIComboBoxCtrl *ComboBox,
 *          const std::string &Label,uintptr_t ID);
 *    void UISetComboBoxSelectedIndex(t_UIComboBoxCtrl *ComboBox,int Index);
 *    int UIGetComboBoxSelectedIndex(t_UIComboBoxCtrl *ComboBox);
 *
 * PARAMETERS:
 *    ComboBox [I] -- The combo box
 *    Label [I] -- The text for the new item
 *    ID [I] -- The ID for the new item
 *    Index [I] -- The index of the item to select
 *
 * FUNCTION:
 *    Adds an item to a combo box / sets or gets the item that is selected.
 *    Like most of the other UI's, the first item that is added is selected.
 *
 * RETURNS:
 *    The index of the selected item (-1 for none).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIAddItem2ComboBox(t_UIComboBoxCtrl *ComboBox,const std::string &Label,
        uintptr_t ID)
{
    HWND Combo=ToWindow(ComboBox);
    LRESULT Index;

    Index=SendMessageW(Combo,CB_ADDSTRING,0,
            (LPARAM)Win_UTF8ToWide(Label).c_str());
    if(Index<0)
        return;
    SendMessageW(Combo,CB_SETITEMDATA,Index,(LPARAM)ID);
    if(Index==0)
        SendMessageW(Combo,CB_SETCURSEL,0,0);
}

void UISetComboBoxSelectedIndex(t_UIComboBoxCtrl *ComboBox,int Index)
{
    SendMessageW(ToWindow(ComboBox),CB_SETCURSEL,Index,0);
}

int UIGetComboBoxSelectedIndex(t_UIComboBoxCtrl *ComboBox)
{
    return (int)SendMessageW(ToWindow(ComboBox),CB_GETCURSEL,0,0);
}

/*******************************************************************************
 * NAME:
 *    UISetLabelText
 *
 * SYNOPSIS:
 *    void UISetLabelText(t_UILabelCtrl *Label,const char *Text);
 *
 * PARAMETERS:
 *    Label [I] -- The label
 *    Text [I] -- The new text
 *
 * FUNCTION:
 *    Changes the text of a label.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UISetLabelText(t_UILabelCtrl *Label,const char *Text)
{
    W32_SetText(ToWindow(Label),Text);
}

/*******************************************************************************
 * NAME:
 *    UISetMultiLineTextCtrlText
 *
 * SYNOPSIS:
 *    void UISetMultiLineTextCtrlText(t_UIMultiLineTextInputCtrl *TextInput,
 *          const std::string &Text);
 *    void UIGetMultiLineTextCtrlText(t_UIMultiLineTextInputCtrl *TextInput,
 *          std::string &Text);
 *
 * PARAMETERS:
 *    TextInput [I] -- The text input
 *    Text [I/O] -- The text ("\n" line endings)
 *
 * FUNCTION:
 *    Sets / gets the text in a multi line text input.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UISetMultiLineTextCtrlText(t_UIMultiLineTextInputCtrl *TextInput,
        const std::string &Text)
{
    /* Take off the 32K limit */
    SendMessageW(ToWindow(TextInput),EM_SETLIMITTEXT,0,0);
    SetWindowTextW(ToWindow(TextInput),
            W32_AddCR(Win_UTF8ToWide(Text)).c_str());
}

void UIGetMultiLineTextCtrlText(t_UIMultiLineTextInputCtrl *TextInput,
        std::string &Text)
{
    Text=Win_WideToUTF8(W32_RemoveCR(Win_UTF8ToWide(W32_GetText(
            ToWindow(TextInput)))));
}

/*******************************************************************************
 * NAME:
 *    UIEnableNumberInputCtrl
 *
 * SYNOPSIS:
 *    void UIEnableNumberInputCtrl(t_UINumberInputCtrl *NumberInput,
 *          bool Enable);
 *    void UISetNumberInputCtrlValue(t_UINumberInputCtrl *NumberInput,
 *          int Value);
 *    int UIGetNumberInputCtrlValue(t_UINumberInputCtrl *NumberInput);
 *
 * PARAMETERS:
 *    NumberInput [I] -- The number input
 *    Enable [I] -- Let the user change it
 *    Value [I] -- The new value
 *
 * FUNCTION:
 *    Number input functions.  If the user typed in a number that is outside
 *    the range then you get the closest allowed one.
 *
 * RETURNS:
 *    The value.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIEnableNumberInputCtrl(t_UINumberInputCtrl *NumberInput,bool Enable)
{
    HWND UpDown=ToWindow(NumberInput);

    EnableWindow(UpDown,Enable);
    EnableWindow((HWND)SendMessageW(UpDown,UDM_GETBUDDY,0,0),Enable);
}

void UISetNumberInputCtrlValue(t_UINumberInputCtrl *NumberInput,int Value)
{
    SendMessageW(ToWindow(NumberInput),UDM_SETPOS32,0,Value);
}

int UIGetNumberInputCtrlValue(t_UINumberInputCtrl *NumberInput)
{
    HWND UpDown=ToWindow(NumberInput);
    int Value;
    int Min;
    int Max;

    Min=0;
    Max=0;
    SendMessageW(UpDown,UDM_GETRANGE32,(WPARAM)&Min,(LPARAM)&Max);
    Value=(int)strtol(W32_GetText((HWND)SendMessageW(UpDown,UDM_GETBUDDY,0,
            0)).c_str(),NULL,10);
    if(Value<Min)
        Value=Min;
    if(Value>Max)
        Value=Max;
    return Value;
}

/*******************************************************************************
 * NAME:
 *    UITabCtrlMakeTabActiveUsingIndex
 *
 * SYNOPSIS:
 *    void UITabCtrlMakeTabActiveUsingIndex(t_UITabCtrl *TabCtrl,int Index);
 *    int UITabCtrlGetActiveTabIndex(t_UITabCtrl *TabCtrl);
 *
 * PARAMETERS:
 *    TabCtrl [I] -- The tab control
 *    Index [I] -- The tab to show
 *
 * FUNCTION:
 *    Sets / gets the tab that is showing.
 *
 * RETURNS:
 *    The index of the tab.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UITabCtrlMakeTabActiveUsingIndex(t_UITabCtrl *TabCtrl,int Index)
{
    NMHDR Info;

    /* TCM_SETCURSEL doesn't tell the dialog the tab changed, so we have to
       (it shows the right page) */
    Info.hwndFrom=ToWindow(TabCtrl);
    Info.idFrom=GetDlgCtrlID(Info.hwndFrom);
    Info.code=(UINT)TCN_SELCHANGE;
    SendMessageW(Info.hwndFrom,TCM_SETCURSEL,Index,0);
    SendMessageW(GetParent(Info.hwndFrom),WM_NOTIFY,Info.idFrom,
            (LPARAM)&Info);
}

int UITabCtrlGetActiveTabIndex(t_UITabCtrl *TabCtrl)
{
    return (int)SendMessageW(ToWindow(TabCtrl),TCM_GETCURSEL,0,0);
}

/*******************************************************************************
 * NAME:
 *    UIEnableTextCtrl
 *
 * SYNOPSIS:
 *    void UIEnableTextCtrl(t_UITextInputCtrl *TextInput,bool Enable);
 *    void UISetTextCtrlText(t_UITextInputCtrl *TextInput,
 *          const std::string &Text);
 *    void UIGetTextCtrlText(t_UITextInputCtrl *TextInput,
 *          std::string &Text);
 *
 * PARAMETERS:
 *    TextInput [I] -- The text input
 *    Enable [I] -- Let the user change it
 *    Text [I/O] -- The text
 *
 * FUNCTION:
 *    Text input functions.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIEnableTextCtrl(t_UITextInputCtrl *TextInput,bool Enable)
{
    EnableWindow(ToWindow(TextInput),Enable);
}

void UISetTextCtrlText(t_UITextInputCtrl *TextInput,const std::string &Text)
{
    W32_SetText(ToWindow(TextInput),Text);
}

void UIGetTextCtrlText(t_UITextInputCtrl *TextInput,std::string &Text)
{
    Text=W32_GetText(ToWindow(TextInput));
}
