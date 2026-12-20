/*******************************************************************************
 * FILENAME:
 *    Dialog_Prefs.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the logic for the preferences dialog.  The UI only shows
 *    the widgets and sends events to PRD_Event().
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
#include "App/Dialogs/Dialog_Prefs.h"
#include "App/Dialogs/Dialog_NewVersionCheck.h"
#include "Filters/Filters.h"
#include "UI/UIPrefsDialog.h"
#include <string>
#include <vector>

/*** DEFINES                  ***/
#define DEFAULT_FONT_SIZE           10
#define TIME_RESOLUTION_COUNT       5

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/
struct PrefsCheckbox
{
    e_UIPRD_CheckboxType BoxID;
    bool Settings::*Setting;
};

struct PrefsNewVersionRadioBttn
{
    e_UIPRD_RadioBttnType BttnID;
    e_NewVersionCheckType Setting;
};

/*** FUNCTION PROTOTYPES      ***/
static void PRD_RethinkGUI(void);
static void PRD_AddNewFilter(e_UIPRD_FilterTableType Table);
static void PRD_RemoveSelectedFilter(e_UIPRD_FilterTableType Table);
static void PRD_SetSettingsGUI(const struct Settings &Prefs);
static void PRD_GetSettingsFromGUI(struct Settings &Prefs);
static void PRD_FiltersToTable(e_UIPRD_FilterTableType Table,
        const std::vector<FilterDef> &Filters);
static void PRD_TableToFilters(e_UIPRD_FilterTableType Table,
        std::vector<FilterDef> &Filters);

/*** VARIABLE DEFINITIONS     ***/
static t_UIMainWindow *m_PRD_Win;       // The window the dialog is open over

/* The setting each checkbox changes */
static const struct PrefsCheckbox m_PRD_Checkboxes[]=
{
    {e_UIPRD_Checkbox_UseSystemFont,&Settings::UseSystemFont},
    {e_UIPRD_Checkbox_InsertSpaces,&Settings::InsertSpacesInsteadOfTabs},
    {e_UIPRD_Checkbox_ShowLineNumbers,&Settings::ShowLineNumbers},
    {e_UIPRD_Checkbox_ShowWhitespace,&Settings::ShowWhitespace},
    {e_UIPRD_Checkbox_HighlightCurrentLine,&Settings::HighlightCurrentLine},
    {e_UIPRD_Checkbox_WrapLines,&Settings::WrapLines},
    {e_UIPRD_Checkbox_ShowOverviewMap,&Settings::ShowOverviewMap},
    {e_UIPRD_Checkbox_UseSystemEditor,&Settings::UseSystemEditor},
    {e_UIPRD_Checkbox_IgnoreBlankLines,&Settings::IgnoreBlankLines},
    {e_UIPRD_Checkbox_ShallowComparison,&Settings::FolderShallowComparison},
    {e_UIPRD_Checkbox_IgnoreSymlinks,&Settings::FolderIgnoreSymlinks},
    {e_UIPRD_Checkbox_FolderFilterText,&Settings::FolderFilterText},
    {e_UIPRD_Checkbox_ShowSize,&Settings::FolderShowSize},
    {e_UIPRD_Checkbox_ShowModTime,&Settings::FolderShowModTime},
    {e_UIPRD_Checkbox_ShowPermissions,&Settings::FolderShowPermissions},
    {e_UIPRD_Checkbox_ShowCommitMargin,&Settings::VCShowCommitMargin},
    {e_UIPRD_Checkbox_BreakCommitMessage,&Settings::VCBreakCommitMessage},
};

/* The new version check setting for each radio button */
static const struct PrefsNewVersionRadioBttn m_PRD_NewVersionRadioBttns[]=
{
    {e_UIPRD_RadioBttn_NewVersion_Never,e_NewVersionCheck_Manual},
    {e_UIPRD_RadioBttn_NewVersion_OnStartup,e_NewVersionCheck_OnStartup},
    {e_UIPRD_RadioBttn_NewVersion_Daily,e_NewVersionCheck_Day},
    {e_UIPRD_RadioBttn_NewVersion_Monthly,e_NewVersionCheck_Month},
    {e_UIPRD_RadioBttn_NewVersion_Yearly,e_NewVersionCheck_Year},
};

/* The values for the timestamp resolution combo box (in ns).  Must be in
   the same order as the items in the UI. */
static const int m_PRD_TimeResolutions[TIME_RESOLUTION_COUNT]=
{
    1,
    100,
    1000000000,
    2000000000,
    -1,
};

/*******************************************************************************
 * NAME:
 *    RunPrefsDialog
 *
 * SYNOPSIS:
 *    bool RunPrefsDialog(t_UIMainWindow *Win,struct Settings &Prefs,
 *          e_UIPRD_PageType Page);
 *
 * PARAMETERS:
 *    Win [I] -- The parent window
 *    Prefs [I/O] -- The settings to edit.  Only changed if the user presses
 *                   OK.
 *    Page [I] -- The page to open the dialog to
 *
 * FUNCTION:
 *    Shows the preferences dialog.
 *
 * RETURNS:
 *    true -- The user pressed OK (Prefs has the new settings)
 *    false -- The user cancelled or there was an error
 *
 * SEE ALSO:
 *    PRD_Event()
 ******************************************************************************/
bool RunPrefsDialog(t_UIMainWindow *Win,struct Settings &Prefs,
        e_UIPRD_PageType Page)
{
    bool RetValue;

    if(!UIAlloc_PrefsDialog(Win))
        return false;
    m_PRD_Win=Win;

    PRD_SetSettingsGUI(Prefs);
    PRD_RethinkGUI();
    UIPRD_ShowPage(Page);

    RetValue=UIShow_PrefsDialog();
    if(RetValue)
        PRD_GetSettingsFromGUI(Prefs);

    UIFree_PrefsDialog();
    m_PRD_Win=NULL;

    return RetValue;
}

/*******************************************************************************
 * NAME:
 *    PRD_Event
 *
 * SYNOPSIS:
 *    bool PRD_Event(const struct PRDEvent *Event);
 *
 * PARAMETERS:
 *    Event [I] -- The event from the UI
 *
 * FUNCTION:
 *    Handles events from the UI's preferences dialog.
 *
 * RETURNS:
 *    true -- Accept the event
 *    false -- Cancel the event
 *
 * SEE ALSO:
 *    RunPrefsDialog()
 ******************************************************************************/
bool PRD_Event(const struct PRDEvent *Event)
{
    switch(Event->EventType)
    {
        case e_PRDEvent_BttnTriggered:
            switch(Event->Info.Bttn.BttnID)
            {
                case e_UIPRD_Button_FileFilterAdd:
                    PRD_AddNewFilter(e_UIPRD_FilterTable_File);
                break;
                case e_UIPRD_Button_FileFilterRemove:
                    PRD_RemoveSelectedFilter(e_UIPRD_FilterTable_File);
                break;
                case e_UIPRD_Button_TextFilterAdd:
                    PRD_AddNewFilter(e_UIPRD_FilterTable_Text);
                break;
                case e_UIPRD_Button_TextFilterRemove:
                    PRD_RemoveSelectedFilter(e_UIPRD_FilterTable_Text);
                break;
                case e_UIPRD_Button_NewVersionCheckNow:
                    RunNewVersionCheckDialog(m_PRD_Win,false);
                break;
                case e_UIPRD_ButtonMAX:
                default:
                break;
            }
        break;
        case e_PRDEvent_CheckboxChange:
            PRD_RethinkGUI();
        break;
        case e_PRDEventMAX:
        default:
        break;
    }
    return true;
}

/*******************************************************************************
 * NAME:
 *    PRD_RethinkGUI
 *
 * SYNOPSIS:
 *    static void PRD_RethinkGUI(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Turns the inputs that depend on a checkbox on / off (the custom font and
 *    the custom editor).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static void PRD_RethinkGUI(void)
{
    bool CustomFont;
    bool CustomEditor;

    CustomFont=!UIGetCheckboxCheckStatus(UIPRD_GetCheckbox(
            e_UIPRD_Checkbox_UseSystemFont));
    CustomEditor=!UIGetCheckboxCheckStatus(UIPRD_GetCheckbox(
            e_UIPRD_Checkbox_UseSystemEditor));

    UIPRD_EnableFontFamily(CustomFont);
    UIEnableNumberInputCtrl(UIPRD_GetNumberInput(
            e_UIPRD_NumberInput_FontSize),CustomFont);
    UIEnableTextCtrl(UIPRD_GetTextInput(e_UIPRD_TextInput_CustomEditor),
            CustomEditor);
}

/*******************************************************************************
 * NAME:
 *    PRD_AddNewFilter
 *
 * SYNOPSIS:
 *    static void PRD_AddNewFilter(e_UIPRD_FilterTableType Table);
 *    static void PRD_RemoveSelectedFilter(e_UIPRD_FilterTableType Table);
 *
 * PARAMETERS:
 *    Table [I] -- The filter table to change
 *
 * FUNCTION:
 *    Handles the add / remove filter buttons.  A new filter is added to the
 *    end of the table and the user starts editing its name.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static void PRD_AddNewFilter(e_UIPRD_FilterTableType Table)
{
    int Row;

    Row=UIPRD_AddFilterRow(Table,true,"New filter","");
    UIPRD_EditFilterRow(Table,Row);
}

static void PRD_RemoveSelectedFilter(e_UIPRD_FilterTableType Table)
{
    int Row;

    Row=UIPRD_GetSelectedFilterRow(Table);
    if(Row>=0)
        UIPRD_RemoveFilterRow(Table,Row);
}

/*******************************************************************************
 * NAME:
 *    PRD_SetSettingsGUI
 *
 * SYNOPSIS:
 *    static void PRD_SetSettingsGUI(const struct Settings &Prefs);
 *    static void PRD_GetSettingsFromGUI(struct Settings &Prefs);
 *
 * PARAMETERS:
 *    Prefs [I/O] -- The settings
 *
 * FUNCTION:
 *    Copies the settings into / out of the dialog.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static void PRD_SetSettingsGUI(const struct Settings &Prefs)
{
    e_NewVersionCheckType NewVersionCheck;
    std::string Family;
    unsigned int r;
    int Size;
    int Index;

    for(r=0;r<sizeof(m_PRD_Checkboxes)/sizeof(m_PRD_Checkboxes[0]);r++)
    {
        UICheckCheckbox(UIPRD_GetCheckbox(m_PRD_Checkboxes[r].BoxID),
                Prefs.*(m_PRD_Checkboxes[r].Setting));
    }

    /* Editor */
    SplitFontSetting(Prefs.CustomFont,Family,Size);
    if(Size<=0)
        Size=DEFAULT_FONT_SIZE;
    UIPRD_SetFontFamily(Family);
    UISetNumberInputCtrlValue(UIPRD_GetNumberInput(
            e_UIPRD_NumberInput_FontSize),Size);
    UISetNumberInputCtrlValue(UIPRD_GetNumberInput(
            e_UIPRD_NumberInput_TabWidth),Prefs.IndentWidth);
    UISetTextCtrlText(UIPRD_GetTextInput(e_UIPRD_TextInput_CustomEditor),
            Prefs.CustomEditorCommand);

    /* Comparison */
    Index=0;
    for(r=0;r<TIME_RESOLUTION_COUNT;r++)
        if(m_PRD_TimeResolutions[r]==Prefs.FolderTimeResolution)
            Index=r;
    UISetComboBoxSelectedIndex(UIPRD_GetComboBox(
            e_UIPRD_ComboBox_TimeResolution),Index);

    /* Version control */
    UISetComboBoxSelectedIndex(UIPRD_GetComboBox(
            e_UIPRD_ComboBox_VersionOrder),Prefs.VCLeftIsLocal?1:0);
    UISetComboBoxSelectedIndex(UIPRD_GetComboBox(
            e_UIPRD_ComboBox_MergeOrder),
            Prefs.VCMergeFileOrder==e_MergeOrder_LocalMergeRemote?1:0);
    UISetNumberInputCtrlValue(UIPRD_GetNumberInput(
            e_UIPRD_NumberInput_CommitMargin),Prefs.VCCommitMargin);

    /* Filters */
    PRD_FiltersToTable(e_UIPRD_FilterTable_File,Prefs.FilenameFilters);
    PRD_FiltersToTable(e_UIPRD_FilterTable_Text,Prefs.TextFilters);

    /* New version check.  If it hasn't been set then the user has just said
       they want automatic checks, so start on something other than never. */
    NewVersionCheck=Prefs.NewVersionCheck;
    if(NewVersionCheck==e_NewVersionCheckMAX)
        NewVersionCheck=e_NewVersionCheck_Month;
    for(r=0;r<e_UIPRD_RadioBttnMAX;r++)
    {
        if(m_PRD_NewVersionRadioBttns[r].Setting==NewVersionCheck)
        {
            UISelectRadioBttn(UIPRD_GetRadioBttn(
                    m_PRD_NewVersionRadioBttns[r].BttnID));
        }
    }
}

static void PRD_GetSettingsFromGUI(struct Settings &Prefs)
{
    std::string Family;
    unsigned int r;
    int Index;

    for(r=0;r<sizeof(m_PRD_Checkboxes)/sizeof(m_PRD_Checkboxes[0]);r++)
    {
        Prefs.*(m_PRD_Checkboxes[r].Setting)=UIGetCheckboxCheckStatus(
                UIPRD_GetCheckbox(m_PRD_Checkboxes[r].BoxID));
    }

    /* Editor */
    UIPRD_GetFontFamily(Family);
    Prefs.CustomFont=Family+", "+std::to_string(UIGetNumberInputCtrlValue(
            UIPRD_GetNumberInput(e_UIPRD_NumberInput_FontSize)));
    Prefs.IndentWidth=UIGetNumberInputCtrlValue(UIPRD_GetNumberInput(
            e_UIPRD_NumberInput_TabWidth));
    UIGetTextCtrlText(UIPRD_GetTextInput(e_UIPRD_TextInput_CustomEditor),
            Prefs.CustomEditorCommand);

    /* Comparison */
    Index=UIGetComboBoxSelectedIndex(UIPRD_GetComboBox(
            e_UIPRD_ComboBox_TimeResolution));
    if(Index>=0 && Index<TIME_RESOLUTION_COUNT)
        Prefs.FolderTimeResolution=m_PRD_TimeResolutions[Index];

    /* Version control */
    Prefs.VCLeftIsLocal=(UIGetComboBoxSelectedIndex(UIPRD_GetComboBox(
            e_UIPRD_ComboBox_VersionOrder))==1);
    Prefs.VCMergeFileOrder=(UIGetComboBoxSelectedIndex(UIPRD_GetComboBox(
            e_UIPRD_ComboBox_MergeOrder))==1)?
            e_MergeOrder_LocalMergeRemote:e_MergeOrder_RemoteMergeLocal;
    Prefs.VCCommitMargin=UIGetNumberInputCtrlValue(UIPRD_GetNumberInput(
            e_UIPRD_NumberInput_CommitMargin));

    /* Filters */
    PRD_TableToFilters(e_UIPRD_FilterTable_File,Prefs.FilenameFilters);
    PRD_TableToFilters(e_UIPRD_FilterTable_Text,Prefs.TextFilters);

    /* New version check */
    for(r=0;r<e_UIPRD_RadioBttnMAX;r++)
    {
        if(UIIsRadioBttnSelected(UIPRD_GetRadioBttn(
                m_PRD_NewVersionRadioBttns[r].BttnID)))
        {
            Prefs.NewVersionCheck=m_PRD_NewVersionRadioBttns[r].Setting;
        }
    }
}

/*******************************************************************************
 * NAME:
 *    PRD_FiltersToTable
 *
 * SYNOPSIS:
 *    static void PRD_FiltersToTable(e_UIPRD_FilterTableType Table,
 *          const std::vector<FilterDef> &Filters);
 *    static void PRD_TableToFilters(e_UIPRD_FilterTableType Table,
 *          std::vector<FilterDef> &Filters);
 *
 * PARAMETERS:
 *    Table [I] -- The filter table
 *    Filters [I/O] -- The filters
 *
 * FUNCTION:
 *    Copies filters into / out of a table.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static void PRD_FiltersToTable(e_UIPRD_FilterTableType Table,
        const std::vector<FilterDef> &Filters)
{
    unsigned int r;

    for(r=0;r<Filters.size();r++)
    {
        UIPRD_AddFilterRow(Table,Filters[r].Active,Filters[r].Label,
                Filters[r].Pattern);
    }
}

static void PRD_TableToFilters(e_UIPRD_FilterTableType Table,
        std::vector<FilterDef> &Filters)
{
    FilterDef Filter;
    int Count;
    int r;

    Filters.clear();
    Count=UIPRD_GetFilterRowCount(Table);
    for(r=0;r<Count;r++)
    {
        UIPRD_GetFilterRow(Table,r,Filter.Active,Filter.Label,
                Filter.Pattern);
        Filters.push_back(Filter);
    }
}
