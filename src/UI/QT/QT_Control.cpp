/*******************************************************************************
 * FILENAME:
 *    QT_Control.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Qt version of the simple widget functions (see
 *    UIControl.h).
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
#include "UI/UIControl.h"
#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QRadioButton>
#include <QSpinBox>
#include <QTabWidget>
#include <QTextEdit>

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/
template<class t_Ctrl>
static QWidget *ToWidget(t_Ctrl *Ctrl);

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    ToWidget
 *
 * SYNOPSIS:
 *    template<class t_Ctrl>
 *    static QWidget *ToWidget(t_Ctrl *Ctrl);
 *
 * PARAMETERS:
 *    Ctrl [I] -- A widget handle
 *
 * FUNCTION:
 *    Converts a widget handle into the Qt widget.
 *
 * RETURNS:
 *    The Qt widget.
 *
 * SEE ALSO:
 *    QT_Control.h/QTControl()
 ******************************************************************************/
template<class t_Ctrl>
static QWidget *ToWidget(t_Ctrl *Ctrl)
{
    return reinterpret_cast<QWidget *>(Ctrl);
}

/*******************************************************************************
 * NAME:
 *    UIEnableButton
 *
 * SYNOPSIS:
 *    void UIEnableButton(t_UIButtonCtrl *Bttn,bool Enable);
 *
 * PARAMETERS:
 *    Bttn [I] -- The button
 *    Enable [I] -- Let the user press the button
 *
 * FUNCTION:
 *    Enables / disables a button.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIEnableButton(t_UIButtonCtrl *Bttn,bool Enable)
{
    ToWidget(Bttn)->setEnabled(Enable);
}

/*******************************************************************************
 * NAME:
 *    UIMakeButtonVisible
 *
 * SYNOPSIS:
 *    void UIMakeButtonVisible(t_UIButtonCtrl *Bttn,bool Visible);
 *    void UIMakeGroupBoxVisible(t_UIGroupBoxCtrl *GroupBox,bool Visible);
 *    void UIMakeLabelVisible(t_UILabelCtrl *Label,bool Visible);
 *    void UIMakeTextCtrlVisible(t_UITextInputCtrl *TextInput,bool Visible);
 *
 * PARAMETERS:
 *    Bttn [I] -- The button
 *    GroupBox [I] -- The group box
 *    Label [I] -- The label
 *    TextInput [I] -- The text input
 *    Visible [I] -- Show (true) or hide (false) the widget
 *
 * FUNCTION:
 *    Shows / hides a widget.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIMakeButtonVisible(t_UIButtonCtrl *Bttn,bool Visible)
{
    ToWidget(Bttn)->setVisible(Visible);
}

void UIMakeGroupBoxVisible(t_UIGroupBoxCtrl *GroupBox,bool Visible)
{
    ToWidget(GroupBox)->setVisible(Visible);
}

void UIMakeLabelVisible(t_UILabelCtrl *Label,bool Visible)
{
    ToWidget(Label)->setVisible(Visible);
}

void UIMakeTextCtrlVisible(t_UITextInputCtrl *TextInput,bool Visible)
{
    ToWidget(TextInput)->setVisible(Visible);
}

/*******************************************************************************
 * NAME:
 *    UICheckCheckbox
 *
 * SYNOPSIS:
 *    void UICheckCheckbox(t_UICheckboxCtrl *Checkbox,bool Checked);
 *    bool UIGetCheckboxCheckStatus(t_UICheckboxCtrl *Checkbox);
 *    void UISelectRadioBttn(t_UIRadioBttnCtrl *RadioBttn);
 *    bool UIIsRadioBttnSelected(t_UIRadioBttnCtrl *RadioBttn);
 *
 * PARAMETERS:
 *    Checkbox [I] -- The checkbox
 *    RadioBttn [I] -- The radio button
 *    Checked [I] -- Check (true) or uncheck (false) the checkbox
 *
 * FUNCTION:
 *    Sets / gets the state of a checkbox or radio button.
 *
 * RETURNS:
 *    true -- It's checked / selected
 *    false -- It's not
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UICheckCheckbox(t_UICheckboxCtrl *Checkbox,bool Checked)
{
    static_cast<QCheckBox *>(ToWidget(Checkbox))->setChecked(Checked);
}

bool UIGetCheckboxCheckStatus(t_UICheckboxCtrl *Checkbox)
{
    return static_cast<QCheckBox *>(ToWidget(Checkbox))->isChecked();
}

void UISelectRadioBttn(t_UIRadioBttnCtrl *RadioBttn)
{
    static_cast<QRadioButton *>(ToWidget(RadioBttn))->setChecked(true);
}

bool UIIsRadioBttnSelected(t_UIRadioBttnCtrl *RadioBttn)
{
    return static_cast<QRadioButton *>(ToWidget(RadioBttn))->isChecked();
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
 *    ID [I] -- An ID to send back with events about this item
 *    Index [I] -- The item to select (0 = first)
 *
 * FUNCTION:
 *    Adds an item to a combo box / sets or gets the selected item.
 *
 * RETURNS:
 *    The selected item or -1 for none (UIGetComboBoxSelectedIndex()).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIAddItem2ComboBox(t_UIComboBoxCtrl *ComboBox,const std::string &Label,
        uintptr_t ID)
{
    static_cast<QComboBox *>(ToWidget(ComboBox))->addItem(
            QString::fromStdString(Label),QVariant::fromValue(
            (quintptr)ID));
}

void UISetComboBoxSelectedIndex(t_UIComboBoxCtrl *ComboBox,int Index)
{
    static_cast<QComboBox *>(ToWidget(ComboBox))->setCurrentIndex(Index);
}

int UIGetComboBoxSelectedIndex(t_UIComboBoxCtrl *ComboBox)
{
    return static_cast<QComboBox *>(ToWidget(ComboBox))->currentIndex();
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
 *    Text [I] -- The new text (a '&' marks the shortcut key)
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
    static_cast<QLabel *>(ToWidget(Label))->setText(QString::fromUtf8(Text));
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
 *    Text [I/O] -- The text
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
    QWidget *Widget=ToWidget(TextInput);
    QTextEdit *Edit;
    QPlainTextEdit *PlainEdit;

    /* Qt has 2 multi line text widgets and the dialogs use both */
    Edit=qobject_cast<QTextEdit *>(Widget);
    PlainEdit=qobject_cast<QPlainTextEdit *>(Widget);
    if(Edit!=nullptr)
        Edit->setPlainText(QString::fromStdString(Text));
    else if(PlainEdit!=nullptr)
        PlainEdit->setPlainText(QString::fromStdString(Text));
}

void UIGetMultiLineTextCtrlText(t_UIMultiLineTextInputCtrl *TextInput,
        std::string &Text)
{
    QWidget *Widget=ToWidget(TextInput);
    QTextEdit *Edit;
    QPlainTextEdit *PlainEdit;

    Text="";
    Edit=qobject_cast<QTextEdit *>(Widget);
    PlainEdit=qobject_cast<QPlainTextEdit *>(Widget);
    if(Edit!=nullptr)
        Text=Edit->toPlainText().toStdString();
    else if(PlainEdit!=nullptr)
        Text=PlainEdit->toPlainText().toStdString();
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
 *    Enable [I] -- Let the user change the number
 *    Value [I] -- The new number
 *
 * FUNCTION:
 *    Number input functions.
 *
 * RETURNS:
 *    The number (UIGetNumberInputCtrlValue()).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIEnableNumberInputCtrl(t_UINumberInputCtrl *NumberInput,bool Enable)
{
    ToWidget(NumberInput)->setEnabled(Enable);
}

void UISetNumberInputCtrlValue(t_UINumberInputCtrl *NumberInput,int Value)
{
    static_cast<QSpinBox *>(ToWidget(NumberInput))->setValue(Value);
}

int UIGetNumberInputCtrlValue(t_UINumberInputCtrl *NumberInput)
{
    return static_cast<QSpinBox *>(ToWidget(NumberInput))->value();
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
 *    Index [I] -- The tab to show (0 = first)
 *
 * FUNCTION:
 *    Sets / gets the tab that is being shown.
 *
 * RETURNS:
 *    The tab being shown (UITabCtrlGetActiveTabIndex()).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UITabCtrlMakeTabActiveUsingIndex(t_UITabCtrl *TabCtrl,int Index)
{
    static_cast<QTabWidget *>(ToWidget(TabCtrl))->setCurrentIndex(Index);
}

int UITabCtrlGetActiveTabIndex(t_UITabCtrl *TabCtrl)
{
    return static_cast<QTabWidget *>(ToWidget(TabCtrl))->currentIndex();
}

/*******************************************************************************
 * NAME:
 *    UIEnableTextCtrl
 *
 * SYNOPSIS:
 *    void UIEnableTextCtrl(t_UITextInputCtrl *TextInput,bool Enable);
 *    void UISetTextCtrlText(t_UITextInputCtrl *TextInput,
 *          const std::string &Text);
 *    void UIGetTextCtrlText(t_UITextInputCtrl *TextInput,std::string &Text);
 *
 * PARAMETERS:
 *    TextInput [I] -- The text input
 *    Enable [I] -- Let the user change the text
 *    Text [I/O] -- The text
 *
 * FUNCTION:
 *    Single line text input functions.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIEnableTextCtrl(t_UITextInputCtrl *TextInput,bool Enable)
{
    ToWidget(TextInput)->setEnabled(Enable);
}

void UISetTextCtrlText(t_UITextInputCtrl *TextInput,const std::string &Text)
{
    static_cast<QLineEdit *>(ToWidget(TextInput))->setText(
            QString::fromStdString(Text));
}

void UIGetTextCtrlText(t_UITextInputCtrl *TextInput,std::string &Text)
{
    Text=static_cast<QLineEdit *>(ToWidget(TextInput))->text().toStdString();
}
