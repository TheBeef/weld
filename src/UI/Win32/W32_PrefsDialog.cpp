/*******************************************************************************
 * FILENAME:
 *    W32_PrefsDialog.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Win32 version of the preferences dialog.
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
#include "UI/Win32/W32_PrefsDialog.h"
#include "OS/Win/Win_Str.h"
#include "UI/Win32/W32_Control.h"
#include "UI/Win32/W32_Resource.h"
#include <string.h>

/*** DEFINES                  ***/
/* The tabs (in the order they are added) */
#define TAB_EDITOR              0
#define TAB_NEW_VERSION         5

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/
static int CALLBACK AddFontCallback(const LOGFONTW *Font,
        const TEXTMETRICW *Metrics,DWORD Type,LPARAM lParam);

/*** VARIABLE DEFINITIONS     ***/
static W32PrefsDialog *m_PrefsDialog;

/* The controls (in the same order as the enums in UIPrefsDialog.h) */
static const int m_ButtonIDs[e_UIPRD_ButtonMAX]=
{
    IDC_PREFS_FILE_FILTER_ADD,
    IDC_PREFS_FILE_FILTER_REMOVE,
    IDC_PREFS_TEXT_FILTER_ADD,
    IDC_PREFS_TEXT_FILTER_REMOVE,
    IDC_PREFS_NEWVER_CHECK_NOW,
};
static const int m_CheckboxIDs[e_UIPRD_CheckboxMAX]=
{
    IDC_PREFS_SYSTEM_FONT,
    IDC_PREFS_INSERT_SPACES,
    IDC_PREFS_LINE_NUMBERS,
    IDC_PREFS_WHITESPACE,
    IDC_PREFS_CURRENT_LINE,
    IDC_PREFS_WRAP_LINES,
    IDC_PREFS_OVERVIEW_MAP,
    IDC_PREFS_SYSTEM_EDITOR,
    IDC_PREFS_BLANK_LINES,
    IDC_PREFS_SHALLOW,
    IDC_PREFS_SYMLINKS,
    IDC_PREFS_FILTER_TEXT,
    IDC_PREFS_SHOW_SIZE,
    IDC_PREFS_SHOW_TIME,
    IDC_PREFS_SHOW_PERMS,
    IDC_PREFS_SHOW_MARGIN,
    IDC_PREFS_BREAK_MESSAGE,
};
static const int m_ComboBoxIDs[e_UIPRD_ComboBoxMAX]=
{
    IDC_PREFS_TIME_RESOLUTION,
    IDC_PREFS_VERSION_ORDER,
    IDC_PREFS_MERGE_ORDER,
};
static const int m_NumberInputIDs[e_UIPRD_NumberInputMAX]=
{
    IDC_PREFS_FONT_SIZE,
    IDC_PREFS_TAB_WIDTH,
    IDC_PREFS_MARGIN,
};
static const int m_RadioBttnIDs[e_UIPRD_RadioBttnMAX]=
{
    IDC_PREFS_NEWVER_NEVER,
    IDC_PREFS_NEWVER_STARTUP,
    IDC_PREFS_NEWVER_DAILY,
    IDC_PREFS_NEWVER_MONTHLY,
    IDC_PREFS_NEWVER_YEARLY,
};
static const int m_TextInputIDs[e_UIPRD_TextInputMAX]=
{
    IDC_PREFS_CUSTOM_EDITOR,
};

/* The items in the combo boxes.  The program uses the index of these. */
static const wchar_t *const m_TimeResolutions[]=
{
    L"1ns (ext4)",
    L"100ns (NTFS)",
    L"1s (ext2/ext3)",
    L"2s (VFAT)",
    L"Ignore timestamps",
};
static const wchar_t *const m_VersionOrders[]=
{
    L"Left is remote, right is local",
    L"Left is local, right is remote",
};
static const wchar_t *const m_MergeOrders[]=
{
    L"Remote, merge, local",
    L"Local, merge, remote",
};

/*******************************************************************************
 * NAME:
 *    AddFontCallback
 *
 * SYNOPSIS:
 *    static int CALLBACK AddFontCallback(const LOGFONTW *Font,
 *          const TEXTMETRICW *Metrics,DWORD Type,LPARAM lParam);
 *
 * PARAMETERS:
 *    Font [I] -- The font that was found
 *    Metrics [I] -- The size of the font
 *    Type [I] -- The type of font
 *    lParam [I] -- The combo box to add to
 *
 * FUNCTION:
 *    Windows calls this for every font.  The fixed width ones are added to the
 *    combo box.
 *
 * RETURNS:
 *    1 -- Keep going
 *
 * SEE ALSO:
 *    W32PrefsDialog::Init()
 ******************************************************************************/
static int CALLBACK AddFontCallback(const LOGFONTW *Font,
        const TEXTMETRICW *Metrics,DWORD Type,LPARAM lParam)
{
    HWND Combo=(HWND)lParam;

    (void)Metrics;
    (void)Type;
    /* The ones that start with @ are for writing down the page.  You get the
       same font more than once if it has more than one character set. */
    if((Font->lfPitchAndFamily&3)==FIXED_PITCH && Font->lfFaceName[0]!=L'@' &&
            SendMessageW(Combo,CB_FINDSTRINGEXACT,(WPARAM)-1,
            (LPARAM)Font->lfFaceName)==CB_ERR)
    {
        SendMessageW(Combo,CB_ADDSTRING,0,(LPARAM)Font->lfFaceName);
    }
    return 1;
}

/*******************************************************************************
 * NAME:
 *    W32PrefsDialog::W32PrefsDialog
 *
 * SYNOPSIS:
 *    W32PrefsDialog::W32PrefsDialog();
 *    bool W32PrefsDialog::Init(void);
 *    void W32PrefsDialog::SetRange(int ID,int Min,int Max);
 *    void W32PrefsDialog::AddItems(int ID,const wchar_t *const *Items,
 *          int Count);
 *
 * PARAMETERS:
 *    ID [I] -- The control ID
 *    Min [I] -- The smallest number allowed
 *    Max [I] -- The largest number allowed
 *    Items [I] -- The text for each item
 *    Count [I] -- The number of items
 *
 * FUNCTION:
 *    Sets up / makes the dialog.  SetRange() sets the range of a number input
 *    and AddItems() fills in a combo box.
 *
 * RETURNS:
 *    true -- The dialog was made
 *    false -- There was an error
 *
 * SEE ALSO:
 *    UIAlloc_PrefsDialog()
 ******************************************************************************/
W32PrefsDialog::W32PrefsDialog()
{
    DoingEvent=false;
}

bool W32PrefsDialog::Init(void)
{
    LOGFONTW Find;
    HDC DC;

    if(!Create(IDD_PREFS) ||
            !AddPage(IDC_PREFS_TABS,IDD_PREFS_EDITOR,L"Editor") ||
            !AddPage(IDC_PREFS_TABS,IDD_PREFS_COMPARISON,L"Comparison") ||
            !AddPage(IDC_PREFS_TABS,IDD_PREFS_VC,L"Version Control") ||
            !AddPage(IDC_PREFS_TABS,IDD_PREFS_FILTERS_FILE,
            L"File Filters") ||
            !AddPage(IDC_PREFS_TABS,IDD_PREFS_FILTERS_TEXT,
            L"Text Filters") ||
            !AddPage(IDC_PREFS_TABS,IDD_PREFS_NEWVERSION,L"New Version"))
    {
        return false;
    }

    memset(&Find,0,sizeof(Find));
    Find.lfCharSet=DEFAULT_CHARSET;
    DC=GetDC(NULL);
    EnumFontFamiliesExW(DC,&Find,AddFontCallback,
            (LPARAM)GetCtrl(IDC_PREFS_FONT),0);
    ReleaseDC(NULL,DC);

    SetRange(IDC_PREFS_FONT_SIZE,4,72);
    SetRange(IDC_PREFS_TAB_WIDTH,1,32);
    SetRange(IDC_PREFS_MARGIN,20,200);
    AddItems(IDC_PREFS_TIME_RESOLUTION,m_TimeResolutions,
            sizeof(m_TimeResolutions)/sizeof(m_TimeResolutions[0]));
    AddItems(IDC_PREFS_VERSION_ORDER,m_VersionOrders,
            sizeof(m_VersionOrders)/sizeof(m_VersionOrders[0]));
    AddItems(IDC_PREFS_MERGE_ORDER,m_MergeOrders,
            sizeof(m_MergeOrders)/sizeof(m_MergeOrders[0]));
    SendMessageW(GetCtrl(IDC_PREFS_CUSTOM_EDITOR),EM_SETCUEBANNER,TRUE,
            (LPARAM)L"notepad++ -n{line} {file}");

    Filters[e_UIPRD_FilterTable_File].Attach(GetCtrl(
            IDC_PREFS_FILE_FILTERS));
    Filters[e_UIPRD_FilterTable_Text].Attach(GetCtrl(
            IDC_PREFS_TEXT_FILTERS));
    return true;
}

void W32PrefsDialog::SetRange(int ID,int Min,int Max)
{
    SendMessageW(GetCtrl(ID),UDM_SETRANGE32,Min,Max);
}

void W32PrefsDialog::AddItems(int ID,const wchar_t *const *Items,int Count)
{
    int r;

    for(r=0;r<Count;r++)
        SendMessageW(GetCtrl(ID),CB_ADDSTRING,0,(LPARAM)Items[r]);
    SendMessageW(GetCtrl(ID),CB_SETCURSEL,0,0);
}

/*******************************************************************************
 * NAME:
 *    W32PrefsDialog::SendEvent
 *
 * SYNOPSIS:
 *    bool W32PrefsDialog::SendEvent(e_PRDEventType EventType,
 *          const union PRDEventData *Info);
 *
 * PARAMETERS:
 *    EventType [I] -- The event to send
 *    Info [I] -- The info for the event (NULL for none)
 *
 * FUNCTION:
 *    Sends an event to the program.  Events that are caused by the program
 *    changing things while it's handling an event are not sent.
 *
 * RETURNS:
 *    What the program returned (true if the event wasn't sent).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool W32PrefsDialog::SendEvent(e_PRDEventType EventType,
        const union PRDEventData *Info)
{
    struct PRDEvent Event;
    bool RetValue;

    if(DoingEvent)
        return true;

    Event.EventType=EventType;
    if(Info!=NULL)
        Event.Info=*Info;

    DoingEvent=true;
    RetValue=PRD_Event(&Event);
    DoingEvent=false;

    return RetValue;
}

/*******************************************************************************
 * NAME:
 *    W32PrefsDialog::OnCommand
 *
 * SYNOPSIS:
 *    void W32PrefsDialog::OnCommand(int ID,int Code,HWND Ctrl);
 *    void W32PrefsDialog::OnNotify(NMHDR *Info);
 *    void W32PrefsDialog::ShowPageType(e_UIPRD_PageType Page);
 *
 * PARAMETERS:
 *    ID [I] -- The control ID
 *    Code [I] -- What happened
 *    Ctrl [I] -- The control
 *    Info [I] -- What happened
 *    Page [I] -- The page to show
 *
 * FUNCTION:
 *    Handles the buttons, check boxes, tabs, and filter tables.
 *    ShowPageType() changes to one of the pages the program knows about.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void W32PrefsDialog::OnCommand(int ID,int Code,HWND Ctrl)
{
    union PRDEventData Info;
    int r;

    if(Code!=BN_CLICKED)
        return;
    for(r=0;r<e_UIPRD_ButtonMAX;r++)
    {
        if(m_ButtonIDs[r]==ID)
        {
            Info.Bttn.BttnID=(e_UIPRD_ButtonType)r;
            SendEvent(e_PRDEvent_BttnTriggered,&Info);
        }
    }
    for(r=0;r<e_UIPRD_CheckboxMAX;r++)
    {
        if(m_CheckboxIDs[r]==ID)
        {
            Info.Checkbox.BoxID=(e_UIPRD_CheckboxType)r;
            Info.Checkbox.Checked=
                    SendMessageW(Ctrl,BM_GETCHECK,0,0)==BST_CHECKED;
            SendEvent(e_PRDEvent_CheckboxChange,&Info);
        }
    }
}

void W32PrefsDialog::OnNotify(NMHDR *Info)
{
    int r;

    if(Info->idFrom==IDC_PREFS_TABS && Info->code==(UINT)TCN_SELCHANGE)
    {
        ShowPage(IDC_PREFS_TABS,(int)SendMessageW(Info->hwndFrom,
                TCM_GETCURSEL,0,0));
        return;
    }
    for(r=0;r<e_UIPRD_FilterTableMAX;r++)
        if(Filters[r].OnNotify(Info))
            return;
}

void W32PrefsDialog::ShowPageType(e_UIPRD_PageType Page)
{
    ShowPage(IDC_PREFS_TABS,Page==e_UIPRD_Page_NewVersion?TAB_NEW_VERSION:
            TAB_EDITOR);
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
    (void)Win;      // The dialogs find what to open over
    m_PrefsDialog=new W32PrefsDialog;
    if(!m_PrefsDialog->Init())
    {
        delete m_PrefsDialog;
        m_PrefsDialog=NULL;
        return false;
    }
    return true;
}

void UIFree_PrefsDialog(void)
{
    delete m_PrefsDialog;
    m_PrefsDialog=NULL;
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
    return m_PrefsDialog->Run();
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
    if(UIObj<0 || UIObj>=e_UIPRD_CheckboxMAX)
        return NULL;
    return W32Control<t_UICheckboxCtrl>(
            m_PrefsDialog->GetCtrl(m_CheckboxIDs[UIObj]));
}

t_UIComboBoxCtrl *UIPRD_GetComboBox(e_UIPRD_ComboBoxType UIObj)
{
    if(UIObj<0 || UIObj>=e_UIPRD_ComboBoxMAX)
        return NULL;
    return W32Control<t_UIComboBoxCtrl>(
            m_PrefsDialog->GetCtrl(m_ComboBoxIDs[UIObj]));
}

t_UINumberInputCtrl *UIPRD_GetNumberInput(e_UIPRD_NumberInputType UIObj)
{
    if(UIObj<0 || UIObj>=e_UIPRD_NumberInputMAX)
        return NULL;
    return W32Control<t_UINumberInputCtrl>(
            m_PrefsDialog->GetCtrl(m_NumberInputIDs[UIObj]));
}

t_UIRadioBttnCtrl *UIPRD_GetRadioBttn(e_UIPRD_RadioBttnType UIObj)
{
    if(UIObj<0 || UIObj>=e_UIPRD_RadioBttnMAX)
        return NULL;
    return W32Control<t_UIRadioBttnCtrl>(
            m_PrefsDialog->GetCtrl(m_RadioBttnIDs[UIObj]));
}

t_UITextInputCtrl *UIPRD_GetTextInput(e_UIPRD_TextInputType UIObj)
{
    if(UIObj<0 || UIObj>=e_UIPRD_TextInputMAX)
        return NULL;
    return W32Control<t_UITextInputCtrl>(
            m_PrefsDialog->GetCtrl(m_TextInputIDs[UIObj]));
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
    EnableWindow(m_PrefsDialog->GetCtrl(IDC_PREFS_FONT),Enable);
}

void UIPRD_SetFontFamily(const std::string &Family)
{
    std::wstring Name;
    LRESULT Index;
    HWND Combo;

    Combo=m_PrefsDialog->GetCtrl(IDC_PREFS_FONT);
    Name=Win_UTF8ToWide(Family);
    Index=SendMessageW(Combo,CB_FINDSTRINGEXACT,(WPARAM)-1,
            (LPARAM)Name.c_str());
    /* If the font isn't installed then add it anyway, or just opening and
       closing the preferences would change the setting */
    if(Index==CB_ERR)
        Index=SendMessageW(Combo,CB_ADDSTRING,0,(LPARAM)Name.c_str());
    SendMessageW(Combo,CB_SETCURSEL,Index,0);
}

void UIPRD_GetFontFamily(std::string &Family)
{
    Family=W32_GetText(m_PrefsDialog->GetCtrl(IDC_PREFS_FONT));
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
    return m_PrefsDialog->Filters[Table].AddRow(Active,Label,Pattern);
}

void UIPRD_RemoveFilterRow(e_UIPRD_FilterTableType Table,int Row)
{
    m_PrefsDialog->Filters[Table].RemoveRow(Row);
}

int UIPRD_GetFilterRowCount(e_UIPRD_FilterTableType Table)
{
    return m_PrefsDialog->Filters[Table].GetRowCount();
}

void UIPRD_GetFilterRow(e_UIPRD_FilterTableType Table,int Row,bool &Active,
        std::string &Label,std::string &Pattern)
{
    m_PrefsDialog->Filters[Table].GetRow(Row,Active,Label,Pattern);
}

int UIPRD_GetSelectedFilterRow(e_UIPRD_FilterTableType Table)
{
    return m_PrefsDialog->Filters[Table].GetSelectedRow();
}

void UIPRD_EditFilterRow(e_UIPRD_FilterTableType Table,int Row)
{
    m_PrefsDialog->Filters[Table].EditRow(Row);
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
    m_PrefsDialog->ShowPageType(Page);
}
