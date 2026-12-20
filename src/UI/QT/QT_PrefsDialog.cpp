/*******************************************************************************
 * FILENAME:
 *    QT_PrefsDialog.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Qt version of the preferences dialog.  It only sends
 *    events to the program (PRD_Event()) and gives the program access to the
 *    widgets.  What the widgets do is in App/Dialogs/Dialog_Prefs.cpp.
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
#include "UI/QT/QT_PrefsDialog.h"
#include "UI/QT/QT_Control.h"
#include "UI/QT/QT_MainWindow.h"
#include "ui_PrefsDialog.h"
#include <QTableWidget>

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/
static QTableWidget *FilterTable(e_UIPRD_FilterTableType Table);

/*** VARIABLE DEFINITIONS     ***/
static QTPrefsDialog *m_PrefsDialog;

/*******************************************************************************
 * NAME:
 *    QTPrefsDialog::QTPrefsDialog
 *
 * SYNOPSIS:
 *    QTPrefsDialog::QTPrefsDialog(QWidget *Parent);
 *    QTPrefsDialog::~QTPrefsDialog();
 *
 * PARAMETERS:
 *    Parent [I] -- The window the dialog is for
 *
 * FUNCTION:
 *    Makes / frees the dialog.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    UIAlloc_PrefsDialog()
 ******************************************************************************/
QTPrefsDialog::QTPrefsDialog(QWidget *Parent) : QDialog(Parent),
        ui(new Ui::PrefsDialog)
{
    DoingEvent=false;
    ui->setupUi(this);

    ConnectButton(ui->FileFilterAdd,e_UIPRD_Button_FileFilterAdd);
    ConnectButton(ui->FileFilterRemove,e_UIPRD_Button_FileFilterRemove);
    ConnectButton(ui->TextFilterAdd,e_UIPRD_Button_TextFilterAdd);
    ConnectButton(ui->TextFilterRemove,e_UIPRD_Button_TextFilterRemove);
    ConnectButton(ui->NewVersionCheckNow,e_UIPRD_Button_NewVersionCheckNow);

    ConnectCheckbox(ui->UseSystemFont,e_UIPRD_Checkbox_UseSystemFont);
    ConnectCheckbox(ui->InsertSpaces,e_UIPRD_Checkbox_InsertSpaces);
    ConnectCheckbox(ui->ShowLineNumbers,e_UIPRD_Checkbox_ShowLineNumbers);
    ConnectCheckbox(ui->ShowWhitespace,e_UIPRD_Checkbox_ShowWhitespace);
    ConnectCheckbox(ui->HighlightCurrentLine,
            e_UIPRD_Checkbox_HighlightCurrentLine);
    ConnectCheckbox(ui->WrapLines,e_UIPRD_Checkbox_WrapLines);
    ConnectCheckbox(ui->ShowOverviewMap,e_UIPRD_Checkbox_ShowOverviewMap);
    ConnectCheckbox(ui->UseSystemEditor,e_UIPRD_Checkbox_UseSystemEditor);
    ConnectCheckbox(ui->IgnoreBlankLines,e_UIPRD_Checkbox_IgnoreBlankLines);
    ConnectCheckbox(ui->ShallowComparison,e_UIPRD_Checkbox_ShallowComparison);
    ConnectCheckbox(ui->IgnoreSymlinks,e_UIPRD_Checkbox_IgnoreSymlinks);
    ConnectCheckbox(ui->FolderFilterText,e_UIPRD_Checkbox_FolderFilterText);
    ConnectCheckbox(ui->ShowSize,e_UIPRD_Checkbox_ShowSize);
    ConnectCheckbox(ui->ShowModTime,e_UIPRD_Checkbox_ShowModTime);
    ConnectCheckbox(ui->ShowPermissions,e_UIPRD_Checkbox_ShowPermissions);
    ConnectCheckbox(ui->ShowCommitMargin,e_UIPRD_Checkbox_ShowCommitMargin);
    ConnectCheckbox(ui->BreakCommitMessage,e_UIPRD_Checkbox_BreakCommitMessage);
}

QTPrefsDialog::~QTPrefsDialog()
{
    delete ui;
}

/*******************************************************************************
 * NAME:
 *    QTPrefsDialog::SendEvent
 *
 * SYNOPSIS:
 *    bool QTPrefsDialog::SendEvent(e_PRDEventType EventType,
 *          const union PRDEventData *Info);
 *
 * PARAMETERS:
 *    EventType [I] -- The event to send (see UIPrefsDialog.h)
 *    Info [I] -- Extra info to send with the event (nullptr for none)
 *
 * FUNCTION:
 *    Sends an event to the program.  Changes the program makes to the widgets
 *    while it is handling an event do not send more events.
 *
 * RETURNS:
 *    true -- Accept the event
 *    false -- Cancel the event
 *
 * SEE ALSO:
 *    PRD_Event()
 ******************************************************************************/
bool QTPrefsDialog::SendEvent(e_PRDEventType EventType,
        const union PRDEventData *Info)
{
    struct PRDEvent Event;
    bool RetValue;

    if(DoingEvent)
        return true;

    Event.EventType=EventType;
    if(Info!=nullptr)
        Event.Info=*Info;

    DoingEvent=true;
    RetValue=PRD_Event(&Event);
    DoingEvent=false;

    return RetValue;
}

/*******************************************************************************
 * NAME:
 *    QTPrefsDialog::ConnectButton
 *
 * SYNOPSIS:
 *    void QTPrefsDialog::ConnectButton(QAbstractButton *Bttn,
 *          e_UIPRD_ButtonType BttnID);
 *    void QTPrefsDialog::ConnectCheckbox(QCheckBox *Checkbox,
 *          e_UIPRD_CheckboxType BoxID);
 *
 * PARAMETERS:
 *    Bttn [I] -- The button
 *    BttnID [I] -- The button's ID
 *    Checkbox [I] -- The checkbox
 *    BoxID [I] -- The checkbox's ID
 *
 * FUNCTION:
 *    Sends an event to the program when a widget is used.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    QTPrefsDialog::SendEvent()
 ******************************************************************************/
void QTPrefsDialog::ConnectButton(QAbstractButton *Bttn,
        e_UIPRD_ButtonType BttnID)
{
    connect(Bttn,&QAbstractButton::clicked,this,[this,BttnID]()
    {
        union PRDEventData Info;

        Info.Bttn.BttnID=BttnID;
        SendEvent(e_PRDEvent_BttnTriggered,&Info);
    });
}

void QTPrefsDialog::ConnectCheckbox(QCheckBox *Checkbox,
        e_UIPRD_CheckboxType BoxID)
{
    connect(Checkbox,&QCheckBox::toggled,this,[this,BoxID](bool Checked)
    {
        union PRDEventData Info;

        Info.Checkbox.BoxID=BoxID;
        Info.Checkbox.Checked=Checked;
        SendEvent(e_PRDEvent_CheckboxChange,&Info);
    });
}

/*******************************************************************************
 * NAME:
 *    UIAlloc_PrefsDialog
 *
 * SYNOPSIS:
 *    bool UIAlloc_PrefsDialog(t_UIMainWindow *Win);
 *    void UIFree_PrefsDialog(void);
 *
 * PARAMETERS:
 *    Win [I] -- The parent window
 *
 * FUNCTION:
 *    Makes / frees the preferences dialog.
 *    There can only be one at a time.
 *
 * RETURNS:
 *    true -- The dialog was made
 *    false -- There was an error
 *
 * SEE ALSO:
 *    UIShow_PrefsDialog()
 ******************************************************************************/
bool UIAlloc_PrefsDialog(t_UIMainWindow *Win)
{
    try
    {
        m_PrefsDialog=new QTPrefsDialog(QTMW_FromUI(Win));
    }
    catch(...)
    {
        m_PrefsDialog=nullptr;
        return false;
    }
    return true;
}

void UIFree_PrefsDialog(void)
{
    delete m_PrefsDialog;
    m_PrefsDialog=nullptr;
}

/*******************************************************************************
 * NAME:
 *    UIShow_PrefsDialog
 *
 * SYNOPSIS:
 *    bool UIShow_PrefsDialog(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Shows the dialog and waits for the user to close it.
 *
 * RETURNS:
 *    true -- The user pressed OK
 *    false -- The user cancelled
 *
 * SEE ALSO:
 *    UIAlloc_PrefsDialog()
 ******************************************************************************/
bool UIShow_PrefsDialog(void)
{
    QTableWidget *Widget;
    int t;

    /* Size the columns now that the filters have been added */
    for(t=0;t<e_UIPRD_FilterTableMAX;t++)
    {
        Widget=FilterTable((e_UIPRD_FilterTableType)t);
        Widget->resizeColumnToContents(0);
        Widget->setColumnWidth(1,180);
    }
    return m_PrefsDialog->exec()==QDialog::Accepted;
}

/*******************************************************************************
 * NAME:
 *    UIPRD_GetCheckbox
 *
 * SYNOPSIS:
 *    t_UICheckboxCtrl *UIPRD_GetCheckbox(e_UIPRD_CheckboxType UIObj);
 *    t_UIComboBoxCtrl *UIPRD_GetComboBox(e_UIPRD_ComboBoxType UIObj);
 *    t_UINumberInputCtrl *UIPRD_GetNumberInput(e_UIPRD_NumberInputType UIObj);
 *    t_UIRadioBttnCtrl *UIPRD_GetRadioBttn(e_UIPRD_RadioBttnType UIObj);
 *    t_UITextInputCtrl *UIPRD_GetTextInput(e_UIPRD_TextInputType UIObj);
 *
 * PARAMETERS:
 *    UIObj [I] -- The widget to get
 *
 * FUNCTION:
 *    Gets the handle for a widget in the dialog.
 *
 * RETURNS:
 *    The handle or NULL if the widget is unknown.
 *
 * SEE ALSO:
 *    UI/UIControl.h
 ******************************************************************************/
t_UICheckboxCtrl *UIPRD_GetCheckbox(e_UIPRD_CheckboxType UIObj)
{
    switch(UIObj)
    {
        case e_UIPRD_Checkbox_UseSystemFont:
            return QTControl<t_UICheckboxCtrl>(
                    m_PrefsDialog->ui->UseSystemFont);
        case e_UIPRD_Checkbox_InsertSpaces:
            return QTControl<t_UICheckboxCtrl>(m_PrefsDialog->ui->InsertSpaces);
        case e_UIPRD_Checkbox_ShowLineNumbers:
            return QTControl<t_UICheckboxCtrl>(
                    m_PrefsDialog->ui->ShowLineNumbers);
        case e_UIPRD_Checkbox_ShowWhitespace:
            return QTControl<t_UICheckboxCtrl>(
                    m_PrefsDialog->ui->ShowWhitespace);
        case e_UIPRD_Checkbox_HighlightCurrentLine:
            return QTControl<t_UICheckboxCtrl>(
                    m_PrefsDialog->ui->HighlightCurrentLine);
        case e_UIPRD_Checkbox_WrapLines:
            return QTControl<t_UICheckboxCtrl>(m_PrefsDialog->ui->WrapLines);
        case e_UIPRD_Checkbox_ShowOverviewMap:
            return QTControl<t_UICheckboxCtrl>(
                    m_PrefsDialog->ui->ShowOverviewMap);
        case e_UIPRD_Checkbox_UseSystemEditor:
            return QTControl<t_UICheckboxCtrl>(
                    m_PrefsDialog->ui->UseSystemEditor);
        case e_UIPRD_Checkbox_IgnoreBlankLines:
            return QTControl<t_UICheckboxCtrl>(
                    m_PrefsDialog->ui->IgnoreBlankLines);
        case e_UIPRD_Checkbox_ShallowComparison:
            return QTControl<t_UICheckboxCtrl>(
                    m_PrefsDialog->ui->ShallowComparison);
        case e_UIPRD_Checkbox_IgnoreSymlinks:
            return QTControl<t_UICheckboxCtrl>(
                    m_PrefsDialog->ui->IgnoreSymlinks);
        case e_UIPRD_Checkbox_FolderFilterText:
            return QTControl<t_UICheckboxCtrl>(
                    m_PrefsDialog->ui->FolderFilterText);
        case e_UIPRD_Checkbox_ShowSize:
            return QTControl<t_UICheckboxCtrl>(m_PrefsDialog->ui->ShowSize);
        case e_UIPRD_Checkbox_ShowModTime:
            return QTControl<t_UICheckboxCtrl>(m_PrefsDialog->ui->ShowModTime);
        case e_UIPRD_Checkbox_ShowPermissions:
            return QTControl<t_UICheckboxCtrl>(
                    m_PrefsDialog->ui->ShowPermissions);
        case e_UIPRD_Checkbox_ShowCommitMargin:
            return QTControl<t_UICheckboxCtrl>(
                    m_PrefsDialog->ui->ShowCommitMargin);
        case e_UIPRD_Checkbox_BreakCommitMessage:
            return QTControl<t_UICheckboxCtrl>(
                    m_PrefsDialog->ui->BreakCommitMessage);
        case e_UIPRD_CheckboxMAX:
        default:
        break;
    }
    return NULL;
}

t_UIComboBoxCtrl *UIPRD_GetComboBox(e_UIPRD_ComboBoxType UIObj)
{
    switch(UIObj)
    {
        case e_UIPRD_ComboBox_TimeResolution:
            return QTControl<t_UIComboBoxCtrl>(
                    m_PrefsDialog->ui->TimeResolution);
        case e_UIPRD_ComboBox_VersionOrder:
            return QTControl<t_UIComboBoxCtrl>(m_PrefsDialog->ui->VersionOrder);
        case e_UIPRD_ComboBox_MergeOrder:
            return QTControl<t_UIComboBoxCtrl>(m_PrefsDialog->ui->MergeOrder);
        case e_UIPRD_ComboBoxMAX:
        default:
        break;
    }
    return NULL;
}

t_UINumberInputCtrl *UIPRD_GetNumberInput(e_UIPRD_NumberInputType UIObj)
{
    switch(UIObj)
    {
        case e_UIPRD_NumberInput_FontSize:
            return QTControl<t_UINumberInputCtrl>(m_PrefsDialog->ui->FontSize);
        case e_UIPRD_NumberInput_TabWidth:
            return QTControl<t_UINumberInputCtrl>(m_PrefsDialog->ui->TabWidth);
        case e_UIPRD_NumberInput_CommitMargin:
            return QTControl<t_UINumberInputCtrl>(
                    m_PrefsDialog->ui->CommitMargin);
        case e_UIPRD_NumberInputMAX:
        default:
        break;
    }
    return NULL;
}

t_UIRadioBttnCtrl *UIPRD_GetRadioBttn(e_UIPRD_RadioBttnType UIObj)
{
    switch(UIObj)
    {
        case e_UIPRD_RadioBttn_NewVersion_Never:
            return QTControl<t_UIRadioBttnCtrl>(
                    m_PrefsDialog->ui->NewVersionNever);
        case e_UIPRD_RadioBttn_NewVersion_OnStartup:
            return QTControl<t_UIRadioBttnCtrl>(
                    m_PrefsDialog->ui->NewVersionOnStartup);
        case e_UIPRD_RadioBttn_NewVersion_Daily:
            return QTControl<t_UIRadioBttnCtrl>(
                    m_PrefsDialog->ui->NewVersionDaily);
        case e_UIPRD_RadioBttn_NewVersion_Monthly:
            return QTControl<t_UIRadioBttnCtrl>(
                    m_PrefsDialog->ui->NewVersionMonthly);
        case e_UIPRD_RadioBttn_NewVersion_Yearly:
            return QTControl<t_UIRadioBttnCtrl>(
                    m_PrefsDialog->ui->NewVersionYearly);
        case e_UIPRD_RadioBttnMAX:
        default:
        break;
    }
    return NULL;
}

t_UITextInputCtrl *UIPRD_GetTextInput(e_UIPRD_TextInputType UIObj)
{
    switch(UIObj)
    {
        case e_UIPRD_TextInput_CustomEditor:
            return QTControl<t_UITextInputCtrl>(
                    m_PrefsDialog->ui->CustomEditor);
        case e_UIPRD_TextInputMAX:
        default:
        break;
    }
    return NULL;
}

/*******************************************************************************
 * NAME:
 *    UIPRD_EnableFontFamily
 *
 * SYNOPSIS:
 *    void UIPRD_EnableFontFamily(bool Enable);
 *    void UIPRD_SetFontFamily(const std::string &Family);
 *    void UIPRD_GetFontFamily(std::string &Family);
 *
 * PARAMETERS:
 *    Enable [I] -- Let the user pick a font
 *    Family [I/O] -- The name of the font
 *
 * FUNCTION:
 *    Font picker functions.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIPRD_EnableFontFamily(bool Enable)
{
    m_PrefsDialog->ui->FontFamily->setEnabled(Enable);
}

void UIPRD_SetFontFamily(const std::string &Family)
{
    m_PrefsDialog->ui->FontFamily->setCurrentFont(QFont(
            QString::fromStdString(Family)));
}

void UIPRD_GetFontFamily(std::string &Family)
{
    Family=m_PrefsDialog->ui->FontFamily->currentFont().family().
            toStdString();
}

/*******************************************************************************
 * NAME:
 *    FilterTable
 *
 * SYNOPSIS:
 *    static QTableWidget *FilterTable(e_UIPRD_FilterTableType Table);
 *
 * PARAMETERS:
 *    Table [I] -- The filter table
 *
 * FUNCTION:
 *    Gets the Qt widget for a filter table.
 *
 * RETURNS:
 *    The table.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static QTableWidget *FilterTable(e_UIPRD_FilterTableType Table)
{
    if(Table==e_UIPRD_FilterTable_File)
        return m_PrefsDialog->ui->FileFilters;
    return m_PrefsDialog->ui->TextFilters;
}

/*******************************************************************************
 * NAME:
 *    UIPRD_AddFilterRow
 *
 * SYNOPSIS:
 *    int UIPRD_AddFilterRow(e_UIPRD_FilterTableType Table,bool Active,
 *          const std::string &Label,const std::string &Pattern);
 *    void UIPRD_RemoveFilterRow(e_UIPRD_FilterTableType Table,int Row);
 *    int UIPRD_GetFilterRowCount(e_UIPRD_FilterTableType Table);
 *    void UIPRD_GetFilterRow(e_UIPRD_FilterTableType Table,int Row,
 *          bool &Active,std::string &Label,std::string &Pattern);
 *    int UIPRD_GetSelectedFilterRow(e_UIPRD_FilterTableType Table);
 *    void UIPRD_EditFilterRow(e_UIPRD_FilterTableType Table,int Row);
 *
 * PARAMETERS:
 *    Table [I] -- The filter table
 *    Active [I/O] -- Is the filter turned on
 *    Label [I/O] -- The name of the filter
 *    Pattern [I/O] -- The filter's pattern
 *    Row [I] -- The row
 *
 * FUNCTION:
 *    Filter table functions.  UIPRD_AddFilterRow() adds a row to the end of
 *    the table.  UIPRD_EditFilterRow() starts the user editing the name of
 *    the filter.
 *
 * RETURNS:
 *    UIPRD_AddFilterRow() -- The new row
 *    UIPRD_GetFilterRowCount() -- The number of rows
 *    UIPRD_GetSelectedFilterRow() -- The selected row or -1 for none
 *
 * SEE ALSO:
 *
 ******************************************************************************/
int UIPRD_AddFilterRow(e_UIPRD_FilterTableType Table,bool Active,
        const std::string &Label,const std::string &Pattern)
{
    QTableWidget *Widget=FilterTable(Table);
    QTableWidgetItem *Item;
    int Row;

    Row=Widget->rowCount();
    Widget->insertRow(Row);
    Item=new QTableWidgetItem;
    Item->setFlags(Qt::ItemIsUserCheckable|Qt::ItemIsEnabled|
            Qt::ItemIsSelectable);
    Item->setCheckState(Active?Qt::Checked:Qt::Unchecked);
    Widget->setItem(Row,0,Item);
    Widget->setItem(Row,1,new QTableWidgetItem(QString::fromStdString(
            Label)));
    Widget->setItem(Row,2,new QTableWidgetItem(QString::fromStdString(
            Pattern)));
    return Row;
}

void UIPRD_RemoveFilterRow(e_UIPRD_FilterTableType Table,int Row)
{
    FilterTable(Table)->removeRow(Row);
}

int UIPRD_GetFilterRowCount(e_UIPRD_FilterTableType Table)
{
    return FilterTable(Table)->rowCount();
}

void UIPRD_GetFilterRow(e_UIPRD_FilterTableType Table,int Row,bool &Active,
        std::string &Label,std::string &Pattern)
{
    QTableWidget *Widget=FilterTable(Table);

    Active=Widget->item(Row,0)->checkState()==Qt::Checked;
    Label=Widget->item(Row,1)->text().toStdString();
    Pattern=Widget->item(Row,2)->text().toStdString();
}

int UIPRD_GetSelectedFilterRow(e_UIPRD_FilterTableType Table)
{
    return FilterTable(Table)->currentRow();
}

void UIPRD_EditFilterRow(e_UIPRD_FilterTableType Table,int Row)
{
    QTableWidget *Widget=FilterTable(Table);

    Widget->editItem(Widget->item(Row,1));
}

/*******************************************************************************
 * NAME:
 *    UIPRD_ShowPage
 *
 * SYNOPSIS:
 *    void UIPRD_ShowPage(e_UIPRD_PageType Page);
 *
 * PARAMETERS:
 *    Page [I] -- The page to show
 *
 * FUNCTION:
 *    Changes what page (tab) of the dialog is being shown.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIPRD_ShowPage(e_UIPRD_PageType Page)
{
    switch(Page)
    {
        case e_UIPRD_Page_NewVersion:
            m_PrefsDialog->ui->Tabs->setCurrentWidget(
                    m_PrefsDialog->ui->NewVersionTab);
        break;
        case e_UIPRD_Page_Editor:
        case e_UIPRD_PageMAX:
        default:
            m_PrefsDialog->ui->Tabs->setCurrentWidget(
                    m_PrefsDialog->ui->EditorTab);
        break;
    }
}
