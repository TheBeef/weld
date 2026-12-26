/*******************************************************************************
 * FILENAME:
 *    W32_System.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Win32 version of the general GUI services: message
 *    boxes, file requesters, timers, the clipboard and opening files with
 *    other programs.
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
#include "UI/Win32/W32_System.h"
#include "OS/OSFile.h"
#include "OS/Win/Win_Str.h"
#include "UI/Win32/W32_Dialog.h"
#include "UI/Win32/W32_MainWindow.h"
#include <map>
#include <objbase.h>
#include <shellapi.h>
#include <shobjidl.h>
#include <string.h>

/*** DEFINES                  ***/
#define TIMER_WINDOW_CLASS      L"WeldTimers"

#define ID_SAVE                 100
#define ID_DISCARD              101

/* The first build number of Windows 11 (it still says it is version 10) */
#define WINDOWS11_BUILD         22000

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/
struct UITimer
{
    uintptr_t ID;           // The timer's ID on m_TimerWindow
    t_UITimerCallback Callback;
    uintptr_t UserData;
    bool Running;
    bool Repeat;
    bool WhenIdle;          // 0ms timer, run when there is nothing else to do
    bool InCallback;
};

typedef LONG (WINAPI *t_RtlGetVersion)(OSVERSIONINFOEXW *Info);

/*** FUNCTION PROTOTYPES      ***/
static LRESULT CALLBACK TimerWindowProc(HWND Win,UINT Msg,WPARAM wParam,
        LPARAM lParam);
static void FireTimer(uintptr_t ID);
static void SetStartPath(IFileDialog *Dlg,const std::string &Path,
        bool WantFolder);
static void SetFileTypes(IFileDialog *Dlg,const char *Filters);
static bool RunFileDialog(REFCLSID Type,FILEOPENDIALOGOPTIONS ExtraOpts,
        const char *Title,const char *Filters,std::string &Path);

/*** VARIABLE DEFINITIONS     ***/
static HWND m_TimerWindow;
static std::map<uintptr_t,struct UITimer *> m_Timers;
static uintptr_t m_NextTimerID=1;

/*******************************************************************************
 * NAME:
 *    W32SYS_Init
 *
 * SYNOPSIS:
 *    bool W32SYS_Init(void);
 *    void W32SYS_Shutdown(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Makes / frees the hidden window the timers are sent to.
 *
 * RETURNS:
 *    true -- Things worked out
 *    false -- There was an error
 *
 * SEE ALSO:
 *    UIAllocTimer()
 ******************************************************************************/
bool W32SYS_Init(void)
{
    if(!W32_RegisterClass(TIMER_WINDOW_CLASS,TimerWindowProc,0,IDC_ARROW,
            NULL))
    {
        return false;
    }
    m_TimerWindow=CreateWindowExW(0,TIMER_WINDOW_CLASS,L"",0,0,0,0,0,
            HWND_MESSAGE,NULL,W32_Instance(),NULL);
    return m_TimerWindow!=NULL;
}

void W32SYS_Shutdown(void)
{
    if(m_TimerWindow!=NULL)
        DestroyWindow(m_TimerWindow);
    m_TimerWindow=NULL;
}

/*******************************************************************************
 * NAME:
 *    W32SYS_GetDialogOwner
 *
 * SYNOPSIS:
 *    HWND W32SYS_GetDialogOwner(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets the window that a new dialog should be in front of.
 *
 * RETURNS:
 *    The window (NULL if we don't have any windows).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
HWND W32SYS_GetDialogOwner(void)
{
    HWND Win;

    Win=GetActiveWindow();
    if(Win==NULL)
        Win=W32Dialog::GetTopDialog();
    if(Win==NULL)
        Win=W32MW_GetWindow();
    return Win;
}

/*******************************************************************************
 * NAME:
 *    UIMsgBox
 *
 * SYNOPSIS:
 *    void UIMsgBox(e_UIMsgBoxType Type,const char *Title,const char *Msg);
 *
 * PARAMETERS:
 *    Type [I] -- The type of message (picks the icon)
 *    Title [I] -- The title of the message box
 *    Msg [I] -- The message
 *
 * FUNCTION:
 *    Shows a message box with an OK button.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    UIAskYesNo()
 ******************************************************************************/
void UIMsgBox(e_UIMsgBoxType Type,const char *Title,const char *Msg)
{
    UINT Icon;

    switch(Type)
    {
        case e_UIMsgBox_Warning:
            Icon=MB_ICONWARNING;
        break;
        case e_UIMsgBox_Error:
            Icon=MB_ICONERROR;
        break;
        case e_UIMsgBox_Info:
        case e_UIMsgBoxMAX:
        default:
            Icon=MB_ICONINFORMATION;
        break;
    }
    MessageBoxW(W32SYS_GetDialogOwner(),Win_UTF8ToWide(Msg).c_str(),
            Win_UTF8ToWide(Title).c_str(),MB_OK|Icon);
}

/*******************************************************************************
 * NAME:
 *    UIAskYesNo
 *
 * SYNOPSIS:
 *    bool UIAskYesNo(const char *Title,const char *Msg);
 *
 * PARAMETERS:
 *    Title [I] -- The title of the message box
 *    Msg [I] -- The question
 *
 * FUNCTION:
 *    Asks a yes / no question.
 *
 * RETURNS:
 *    true -- The user picked Yes
 *    false -- The user picked No
 *
 * SEE ALSO:
 *    UIMsgBox()
 ******************************************************************************/
bool UIAskYesNo(const char *Title,const char *Msg)
{
    return MessageBoxW(W32SYS_GetDialogOwner(),Win_UTF8ToWide(Msg).c_str(),
            Win_UTF8ToWide(Title).c_str(),MB_YESNO|MB_ICONQUESTION)==IDYES;
}

/*******************************************************************************
 * NAME:
 *    UIAskSaveDiscardCancel
 *
 * SYNOPSIS:
 *    e_UISaveChoiceType UIAskSaveDiscardCancel(const char *Title,
 *          const char *Msg);
 *
 * PARAMETERS:
 *    Title [I] -- The title of the message box
 *    Msg [I] -- The question
 *
 * FUNCTION:
 *    Asks if changes should be saved.
 *
 * RETURNS:
 *    The user's choice.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
e_UISaveChoiceType UIAskSaveDiscardCancel(const char *Title,const char *Msg)
{
    static const TASKDIALOG_BUTTON Buttons[]=
    {
        {ID_SAVE,L"&Save"},
        {ID_DISCARD,L"Do&n't Save"},
    };
    TASKDIALOGCONFIG Config;
    std::wstring WideTitle;
    std::wstring WideMsg;
    int Picked;

    WideTitle=Win_UTF8ToWide(Title);
    WideMsg=Win_UTF8ToWide(Msg);
    memset(&Config,0,sizeof(Config));
    Config.cbSize=sizeof(Config);
    Config.hwndParent=W32SYS_GetDialogOwner();
    Config.dwFlags=TDF_ALLOW_DIALOG_CANCELLATION|
            TDF_POSITION_RELATIVE_TO_WINDOW;
    Config.dwCommonButtons=TDCBF_CANCEL_BUTTON;
    Config.pszWindowTitle=WideTitle.c_str();
    Config.pszMainIcon=TD_WARNING_ICON;
    Config.pszContent=WideMsg.c_str();
    Config.pButtons=Buttons;
    Config.cButtons=sizeof(Buttons)/sizeof(Buttons[0]);
    Config.nDefaultButton=ID_SAVE;

    Picked=IDCANCEL;
    if(FAILED(TaskDialogIndirect(&Config,&Picked,NULL,NULL)))
    {
        Picked=MessageBoxW(Config.hwndParent,WideMsg.c_str(),
                WideTitle.c_str(),MB_YESNOCANCEL|MB_ICONWARNING);
    }
    if(Picked==ID_SAVE || Picked==IDYES)
        return e_UISaveChoice_Save;
    if(Picked==ID_DISCARD || Picked==IDNO)
        return e_UISaveChoice_Discard;
    return e_UISaveChoice_Cancel;
}

/*******************************************************************************
 * NAME:
 *    SetStartPath
 *
 * SYNOPSIS:
 *    static void SetStartPath(IFileDialog *Dlg,const std::string &Path,
 *          bool WantFolder);
 *
 * PARAMETERS:
 *    Dlg [I] -- The file requester
 *    Path [I] -- The file or folder to start on
 *    WantFolder [I] -- The user is picking a folder
 *
 * FUNCTION:
 *    Sets the folder and file name a file requester starts with.  If the
 *    folder isn't there then Windows picks one.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    RunFileDialog()
 ******************************************************************************/
static void SetStartPath(IFileDialog *Dlg,const std::string &Path,
        bool WantFolder)
{
    std::string Folder;
    IShellItem *Item;
    OSStatInfo Info;

    if(Path.empty())
        return;

    Folder=Path;
    if(!WantFolder && !(OS_Stat(Path,Info) && Info.IsDir))
    {
        Folder=OS_DirName(Path);
        Dlg->SetFileName(Win_UTF8ToWide(OS_BaseName(Path)).c_str());
    }

    Item=NULL;
    if(SUCCEEDED(SHCreateItemFromParsingName(Win_NativePath(Folder).c_str(),
            NULL,IID_IShellItem,(void **)&Item)) && Item!=NULL)
    {
        Dlg->SetFolder(Item);
        Item->Release();
    }
}

/*******************************************************************************
 * NAME:
 *    SetFileTypes
 *
 * SYNOPSIS:
 *    static void SetFileTypes(IFileDialog *Dlg,const char *Filters);
 *
 * PARAMETERS:
 *    Dlg [I] -- The file requester
 *    Filters [I] -- The filters in our format (see UISaveFileReq()).  NULL for
 *                   none.
 *
 * FUNCTION:
 *    Sets the types of files the user can pick from.  If the first type has an
 *    extension then it is added to names the user types without one.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    RunFileDialog(), UISaveFileReq()
 ******************************************************************************/
static void SetFileTypes(IFileDialog *Dlg,const char *Filters)
{
    std::vector<std::wstring> Strings;
    std::vector<COMDLG_FILTERSPEC> Types;
    COMDLG_FILTERSPEC Type;
    std::wstring All;
    std::wstring Line;
    std::wstring Ext;
    size_t Start;
    size_t End;
    size_t Bar;
    size_t r;

    if(Filters==NULL)
        return;

    All=Win_UTF8ToWide(Filters);
    for(Start=0;Start<All.size();Start=End+1)
    {
        End=All.find(L'\n',Start);
        if(End==std::wstring::npos)
            End=All.size();
        Line=All.substr(Start,End-Start);
        Bar=Line.find(L'|');
        if(Bar==std::wstring::npos)
            continue;
        Strings.push_back(Line.substr(0,Bar));
        Strings.push_back(Line.substr(Bar+1));
    }
    if(Strings.empty())
        return;

    /* The strings won't move any more, so it's safe to point to them */
    for(r=0;r<Strings.size();r+=2)
    {
        Type.pszName=Strings[r].c_str();
        Type.pszSpec=Strings[r+1].c_str();
        Types.push_back(Type);
    }
    Dlg->SetFileTypes((UINT)Types.size(),Types.data());

    if(Strings[1].compare(0,2,L"*.")==0)
    {
        Ext=Strings[1].substr(2,Strings[1].find(L';')-2);
        Dlg->SetDefaultExtension(Ext.c_str());
    }
}

/*******************************************************************************
 * NAME:
 *    RunFileDialog
 *
 * SYNOPSIS:
 *    static bool RunFileDialog(REFCLSID Type,
 *          FILEOPENDIALOGOPTIONS ExtraOpts,const char *Title,
 *          const char *Filters,std::string &Path);
 *
 * PARAMETERS:
 *    Type [I] -- CLSID_FileOpenDialog or CLSID_FileSaveDialog
 *    ExtraOpts [I] -- More options (FOS_xxx)
 *    Title [I] -- The dialog title
 *    Filters [I] -- The types of files to show (NULL for all files)
 *    Path [I/O] -- The starting / picked path
 *
 * FUNCTION:
 *    Asks the user for a file or a folder.
 *
 * RETURNS:
 *    true -- The user picked a path
 *    false -- The user cancelled (or there was an error)
 *
 * SEE ALSO:
 *    UIOpenFileReq()
 ******************************************************************************/
static bool RunFileDialog(REFCLSID Type,FILEOPENDIALOGOPTIONS ExtraOpts,
        const char *Title,const char *Filters,std::string &Path)
{
    FILEOPENDIALOGOPTIONS Opts;
    IFileDialog *Dlg;
    IShellItem *Item;
    wchar_t *Picked;
    bool WantFolder;
    bool RetValue;
    HRESULT Res;

    Dlg=NULL;
    Res=CoCreateInstance(Type,NULL,CLSCTX_INPROC_SERVER,IID_IFileDialog,
            (void **)&Dlg);
    if(FAILED(Res) || Dlg==NULL)
    {
        UIMsgBox(e_UIMsgBox_Error,Title,"Could not open the file requester.");
        return false;
    }

    WantFolder=(ExtraOpts&FOS_PICKFOLDERS)!=0;
    Opts=0;
    Dlg->GetOptions(&Opts);
    Opts|=ExtraOpts|FOS_NOCHANGEDIR;
    /* Let the user go through things that aren't on a disk (like "Linux" for
       WSL).  What they pick is checked below. */
    if(WantFolder)
        Opts&=~FOS_FORCEFILESYSTEM;
    Dlg->SetOptions(Opts);
    Dlg->SetTitle(Win_UTF8ToWide(Title).c_str());
    SetFileTypes(Dlg,Filters);
    SetStartPath(Dlg,Path,WantFolder);

    RetValue=false;
    for(;;)
    {
        /* Show() fails with ERROR_CANCELLED if the user cancels */
        if(FAILED(Dlg->Show(W32SYS_GetDialogOwner())))
            break;

        Item=NULL;
        if(FAILED(Dlg->GetResult(&Item)) || Item==NULL)
            break;
        Picked=NULL;
        Res=Item->GetDisplayName(SIGDN_FILESYSPATH,&Picked);
        Item->Release();
        if(SUCCEEDED(Res) && Picked!=NULL)
        {
            Path=OS_FromNativePath(Win_WideToUTF8(Picked));
            CoTaskMemFree(Picked);
            RetValue=true;
            break;
        }

        UIMsgBox(e_UIMsgBox_Warning,Title,"That isn't on a disk or network "
                "share.\n\nPlease pick something inside it (for WSL open "
                "\"Linux\" and pick a folder in your distribution).");
    }

    Dlg->Release();
    return RetValue;
}

/*******************************************************************************
 * NAME:
 *    UIOpenFileReq
 *
 * SYNOPSIS:
 *    bool UIOpenFileReq(const char *Title,std::string &Path,
 *          const char *Filters);
 *    bool UISaveFileReq(const char *Title,std::string &Path,
 *          const char *Filters);
 *    bool UIOpenDirReq(const char *Title,std::string &Path);
 *
 * PARAMETERS:
 *    Title [I] -- The dialog title
 *    Path [I/O] -- The starting / picked path
 *    Filters [I] -- The types of files to show (NULL for all files).  This
 *                   is a list of DisplayName|Pattern\n.  For example:
 *                       Patch files|*.patch;*.diff\n
 *                       All files|*\n
 *
 * FUNCTION:
 *    File requesters.
 *
 * RETURNS:
 *    true -- The user picked a path
 *    false -- The user cancelled
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool UIOpenFileReq(const char *Title,std::string &Path,const char *Filters)
{
    return RunFileDialog(CLSID_FileOpenDialog,FOS_FILEMUSTEXIST|
            FOS_PATHMUSTEXIST,Title,Filters,Path);
}

bool UISaveFileReq(const char *Title,std::string &Path,const char *Filters)
{
    return RunFileDialog(CLSID_FileSaveDialog,FOS_OVERWRITEPROMPT|
            FOS_PATHMUSTEXIST,Title,Filters,Path);
}

bool UIOpenDirReq(const char *Title,std::string &Path)
{
    return RunFileDialog(CLSID_FileOpenDialog,FOS_PICKFOLDERS|
            FOS_PATHMUSTEXIST|FOS_FILEMUSTEXIST,Title,NULL,Path);
}

/*******************************************************************************
 * NAME:
 *    TimerWindowProc
 *
 * SYNOPSIS:
 *    static LRESULT CALLBACK TimerWindowProc(HWND Win,UINT Msg,
 *          WPARAM wParam,LPARAM lParam);
 *
 * PARAMETERS:
 *    Win [I] -- The hidden timer window
 *    Msg [I] -- The message
 *    wParam [I] -- The first message argument
 *    lParam [I] -- The second message argument
 *
 * FUNCTION:
 *    Handles the messages for the window the timers are sent to.
 *
 * RETURNS:
 *    Depends on the message.
 *
 * SEE ALSO:
 *    FireTimer()
 ******************************************************************************/
static LRESULT CALLBACK TimerWindowProc(HWND Win,UINT Msg,WPARAM wParam,
        LPARAM lParam)
{
    if(Msg==WM_TIMER)
    {
        FireTimer(wParam);
        return 0;
    }
    return DefWindowProcW(Win,Msg,wParam,lParam);
}

/*******************************************************************************
 * NAME:
 *    FireTimer
 *
 * SYNOPSIS:
 *    static void FireTimer(uintptr_t ID);
 *
 * PARAMETERS:
 *    ID [I] -- The ID of the timer that went off
 *
 * FUNCTION:
 *    Calls a timer's callback.  This is safe if the callback frees the timer
 *    or if the timer was stopped or freed after its message was sent.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    UITimerStart()
 ******************************************************************************/
static void FireTimer(uintptr_t ID)
{
    std::map<uintptr_t,struct UITimer *>::iterator Found;
    struct UITimer *Timer;

    Found=m_Timers.find(ID);
    if(Found==m_Timers.end())
        return;
    Timer=Found->second;
    if(!Timer->Running || Timer->InCallback)
        return;
    if(!Timer->Repeat)
        UITimerStop(Timer);

    Timer->InCallback=true;
    Timer->Callback(Timer->UserData);

    /* The callback may have freed it */
    Found=m_Timers.find(ID);
    if(Found!=m_Timers.end())
        Found->second->InCallback=false;
}

/*******************************************************************************
 * NAME:
 *    W32SYS_RunIdleTimers
 *
 * SYNOPSIS:
 *    bool W32SYS_RunIdleTimers(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Runs the timers that were started with 0ms.  The message loop calls this
 *    when it has nothing else to do.
 *
 * RETURNS:
 *    true -- A timer was run (so call this again if there is still nothing
 *            else to do)
 *    false -- There aren't any to run
 *
 * SEE ALSO:
 *    UITimerStart()
 ******************************************************************************/
bool W32SYS_RunIdleTimers(void)
{
    std::map<uintptr_t,struct UITimer *>::iterator i;
    std::vector<uintptr_t> IDs;
    size_t r;

    /* The callbacks can change the list so get the IDs first */
    for(i=m_Timers.begin();i!=m_Timers.end();++i)
    {
        if(i->second->Running && i->second->WhenIdle &&
                !i->second->InCallback)
        {
            IDs.push_back(i->first);
        }
    }
    for(r=0;r<IDs.size();r++)
        FireTimer(IDs[r]);
    return !IDs.empty();
}

/*******************************************************************************
 * NAME:
 *    UIAllocTimer
 *
 * SYNOPSIS:
 *    t_UITimer *UIAllocTimer(t_UITimerCallback Callback,uintptr_t UserData);
 *    void UIFreeTimer(t_UITimer *Timer);
 *    void UITimerStart(t_UITimer *Timer,int Milliseconds,bool Repeat);
 *    void UITimerStop(t_UITimer *Timer);
 *
 * PARAMETERS:
 *    Callback [I] -- Called when the timer goes off
 *    UserData [I] -- Passed to the callback
 *    Timer [I] -- The timer
 *    Milliseconds [I] -- How long until the timer goes off (0 = as soon as
 *                        the GUI is idle)
 *    Repeat [I] -- Keep going off until stopped
 *
 * FUNCTION:
 *    Timer functions.
 *
 * RETURNS:
 *    The new timer (UIAllocTimer()).
 *
 * NOTES:
 *    A Windows timer is started for 0ms timers as well.  This keeps them going
 *    when Windows is running the message loop instead of us (when a menu or a
 *    message box is open).
 *
 * SEE ALSO:
 *    W32SYS_RunIdleTimers()
 ******************************************************************************/
t_UITimer *UIAllocTimer(t_UITimerCallback Callback,uintptr_t UserData)
{
    struct UITimer *Timer;

    Timer=new struct UITimer;
    Timer->ID=m_NextTimerID++;
    Timer->Callback=Callback;
    Timer->UserData=UserData;
    Timer->Running=false;
    Timer->Repeat=false;
    Timer->WhenIdle=false;
    Timer->InCallback=false;
    m_Timers[Timer->ID]=Timer;
    return Timer;
}

void UIFreeTimer(t_UITimer *Timer)
{
    UITimerStop(Timer);
    m_Timers.erase(Timer->ID);
    delete Timer;
}

void UITimerStart(t_UITimer *Timer,int Milliseconds,bool Repeat)
{
    Timer->Repeat=Repeat;
    Timer->WhenIdle=(Milliseconds<=0);
    Timer->Running=true;
    SetTimer(m_TimerWindow,Timer->ID,Milliseconds>0?Milliseconds:0,NULL);
}

void UITimerStop(t_UITimer *Timer)
{
    if(Timer->Running)
        KillTimer(m_TimerWindow,Timer->ID);
    Timer->Running=false;
}

/*******************************************************************************
 * NAME:
 *    UICopyToClipboard
 *
 * SYNOPSIS:
 *    void UICopyToClipboard(const std::string &Text);
 *
 * PARAMETERS:
 *    Text [I] -- The text to copy
 *
 * FUNCTION:
 *    Puts text on the clipboard.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UICopyToClipboard(const std::string &Text)
{
    W32_SetClipboardText(W32MW_GetWindow(),Win_UTF8ToWide(Text));
}

/*******************************************************************************
 * NAME:
 *    UIOpenExternal
 *
 * SYNOPSIS:
 *    bool UIOpenExternal(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The file / folder / URL to open
 *
 * FUNCTION:
 *    Opens something with the desktop's default program.
 *
 * RETURNS:
 *    true -- It was opened
 *    false -- There was an error
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool UIOpenExternal(const std::string &Path)
{
    std::wstring Target;

    if(Path.find("://")!=std::string::npos)
        Target=Win_UTF8ToWide(Path);
    else
        Target=Win_NativePath(Path);
    /* Values over 32 mean it worked */
    return (INT_PTR)ShellExecuteW(W32MW_GetWindow(),NULL,Target.c_str(),NULL,
            NULL,SW_SHOWNORMAL)>32;
}

/*******************************************************************************
 * NAME:
 *    UITextContains
 *
 * SYNOPSIS:
 *    bool UITextContains(const std::string &Text,const std::string &Find);
 *
 * PARAMETERS:
 *    Text [I] -- The text to look in
 *    Find [I] -- The text to look for
 *
 * FUNCTION:
 *    Checks if some text contains other text, ignoring case.
 *
 * RETURNS:
 *    true -- It does
 *    false -- It does not
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool UITextContains(const std::string &Text,const std::string &Find)
{
    std::wstring WideText;
    std::wstring WideFind;

    WideText=Win_UTF8ToWide(Text);
    WideFind=Win_UTF8ToWide(Find);
    if(!WideText.empty())
        CharLowerBuffW(&WideText[0],(DWORD)WideText.size());
    if(!WideFind.empty())
        CharLowerBuffW(&WideFind[0],(DWORD)WideFind.size());
    return WideText.find(WideFind)!=std::wstring::npos;
}

/*******************************************************************************
 * NAME:
 *    UIBeep
 *
 * SYNOPSIS:
 *    void UIBeep(void);
 *    void UIQuitApplication(void);
 *    std::string UIGetVersionString(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Misc functions: beep, quit the GUI main loop, and get the GUI
 *    framework's version.
 *
 * RETURNS:
 *    The version (UIGetVersionString()).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIBeep(void)
{
    MessageBeep(MB_OK);
}

void UIQuitApplication(void)
{
    PostQuitMessage(0);
}

std::string UIGetVersionString(void)
{
    return "Win32";
}

/*******************************************************************************
 * NAME:
 *    UIGetOSInfo
 *
 * SYNOPSIS:
 *    e_UIOSType UIGetOSInfo(std::string &Name,std::string &Version);
 *
 * PARAMETERS:
 *    Name [O] -- The name of the OS or distro ("ubuntu", "windows")
 *    Version [O] -- The version of the OS ("24.04", "11")
 *
 * FUNCTION:
 *    Gets what OS the program is running on.
 *
 * RETURNS:
 *    The type of OS.
 *
 * NOTES:
 *    GetVersionEx() lies about the version so the function it is built on is
 *    used instead.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
e_UIOSType UIGetOSInfo(std::string &Name,std::string &Version)
{
    t_RtlGetVersion RtlGetVersion;
    OSVERSIONINFOEXW Info;

    Name="windows";
    Version="";
    RtlGetVersion=(t_RtlGetVersion)(void *)GetProcAddress(
            GetModuleHandleW(L"ntdll.dll"),"RtlGetVersion");
    memset(&Info,0,sizeof(Info));
    Info.dwOSVersionInfoSize=sizeof(Info);
    if(RtlGetVersion==NULL || RtlGetVersion(&Info)!=0)
        return e_UIOS_Windows;

    if(Info.dwMajorVersion==10 && Info.wProductType==VER_NT_WORKSTATION)
    {
        Version=Info.dwBuildNumber>=WINDOWS11_BUILD?"11":"10";
    }
    else if(Info.dwMajorVersion==10)
    {
        /* The servers also say they are version 10 */
        if(Info.dwBuildNumber>=26100)
            Version="server2025";
        else if(Info.dwBuildNumber>=20348)
            Version="server2022";
        else if(Info.dwBuildNumber>=17763)
            Version="server2019";
        else
            Version="server2016";
    }
    else
    {
        /* 7 = 6.1, 8 = 6.2, 8.1 = 6.3 */
        if(Info.dwMajorVersion==6 && Info.dwMinorVersion==1)
            Version="7";
        else if(Info.dwMajorVersion==6 && Info.dwMinorVersion==2)
            Version="8";
        else if(Info.dwMajorVersion==6 && Info.dwMinorVersion==3)
            Version="8.1";
        else
            Version=std::to_string(Info.dwMajorVersion)+"."+
                    std::to_string(Info.dwMinorVersion);
    }
    return e_UIOS_Windows;
}
