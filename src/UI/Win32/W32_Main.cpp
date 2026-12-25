/*******************************************************************************
 * FILENAME:
 *    W32_Main.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file starts the program (WinMain()) and has the message loop for
 *    the Win32 GUI.
 *
 *    This version of the GUI only uses the Windows API.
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
#include "UI/Win32/W32_Main.h"
#include "App/App.h"
#include "UI/Win32/W32_Icons.h"
#include "UI/Win32/W32_Dialog.h"
#include "UI/Win32/W32_MainWindow.h"
#include "UI/Win32/W32_System.h"
#include <objbase.h>
#include <stdio.h>
#include <stdlib.h>

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/
static void ConnectToConsole(void);
static void SendWheelToMouse(MSG &Msg);
static bool DoOneMessage(HWND Dlg);

/*** VARIABLE DEFINITIONS     ***/
static int m_ExitCode;

/*******************************************************************************
 * NAME:
 *    WinMain
 *
 * SYNOPSIS:
 *    int WINAPI WinMain(HINSTANCE Instance,HINSTANCE PrevInstance,
 *          char *CmdLine,int Show);
 *
 * PARAMETERS:
 *    Instance [I] -- The program's instance
 *    PrevInstance [I] -- Not used by Windows any more
 *    CmdLine [I] -- The command line (not used, the program gets it itself)
 *    Show [I] -- How to show the window (not used, this is in the settings)
 *
 * FUNCTION:
 *    Starts Windows' GUI libraries, runs the program and the main loop.
 *
 * RETURNS:
 *    The exit code.
 *
 * SEE ALSO:
 *    App.h/AppInit(), App.h/AppStart()
 ******************************************************************************/
int WINAPI WinMain(HINSTANCE Instance,HINSTANCE PrevInstance,char *CmdLine,
        int Show)
{
    INITCOMMONCONTROLSEX Controls;
    int Ret;

    (void)Instance;
    (void)PrevInstance;
    (void)CmdLine;
    (void)Show;

    ConnectToConsole();
    Ret=AppInit(__argc,__argv);
    if(Ret!=APP_RUN_GUI)
    {
        fflush(stdout);
        fflush(stderr);
        return Ret;
    }

    CoInitializeEx(NULL,COINIT_APARTMENTTHREADED|COINIT_DISABLE_OLE1DDE);
    Controls.dwSize=sizeof(Controls);
    Controls.dwICC=ICC_WIN95_CLASSES|ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&Controls);
    /* The console in the version control view is a rich edit control */
    LoadLibraryW(L"Msftedit.dll");

    if(!W32Icon_Init() || !W32SYS_Init())
    {
        MessageBoxW(NULL,L"Could not start the GUI",L"Weld",
                MB_OK|MB_ICONERROR);
        return 1;
    }

    Ret=1;
    if(AppStart())
    {
        while(DoOneMessage(NULL))
        {
        }
        Ret=m_ExitCode;
        AppShutdown();
    }

    W32SYS_Shutdown();
    W32Icon_Shutdown();
    CoUninitialize();
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    ConnectToConsole
 *
 * SYNOPSIS:
 *    static void ConnectToConsole(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Lets printf() be seen if we were started from a command prompt.  Windows
 *    does not connect GUI programs to the console they were started from.
 *
 *    Nothing is changed if the output has been sent to a file or a pipe.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static void ConnectToConsole(void)
{
    bool NeedOut;
    bool NeedErr;

    NeedOut=GetFileType(GetStdHandle(STD_OUTPUT_HANDLE))==FILE_TYPE_UNKNOWN;
    NeedErr=GetFileType(GetStdHandle(STD_ERROR_HANDLE))==FILE_TYPE_UNKNOWN;
    if(!NeedOut && !NeedErr)
        return;
    if(!AttachConsole(ATTACH_PARENT_PROCESS))
        return;
    if(NeedOut && freopen("CONOUT$","w",stdout)!=NULL)
        printf("\n");       // The prompt has already been printed
    if(NeedErr && freopen("CONOUT$","w",stderr)==NULL)
        NeedErr=false;
}

/*******************************************************************************
 * NAME:
 *    SendWheelToMouse
 *
 * SYNOPSIS:
 *    static void SendWheelToMouse(MSG &Msg);
 *
 * PARAMETERS:
 *    Msg [I/O] -- The message
 *
 * FUNCTION:
 *    Windows can send the mouse wheel to the window with the keyboard focus.
 *    This changes it to go to the one the mouse is over (if it's ours).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    DoOneMessage()
 ******************************************************************************/
static void SendWheelToMouse(MSG &Msg)
{
    POINT Pos;
    HWND Win;

    if(Msg.message!=WM_MOUSEWHEEL && Msg.message!=WM_MOUSEHWHEEL)
        return;
    Pos.x=GET_X_LPARAM(Msg.lParam);
    Pos.y=GET_Y_LPARAM(Msg.lParam);
    Win=WindowFromPoint(Pos);
    if(Win!=NULL && IsChild(W32MW_GetWindow(),Win))
        Msg.hwnd=Win;
}

/*******************************************************************************
 * NAME:
 *    DoOneMessage
 *
 * SYNOPSIS:
 *    static bool DoOneMessage(HWND Dlg);
 *
 * PARAMETERS:
 *    Dlg [I] -- The dialog that is open (NULL for none)
 *
 * FUNCTION:
 *    Handles the next message.  If there are none then the timers that want to
 *    run when the GUI is idle are run, and if there are none of those then
 *    this waits for a message.
 *
 * RETURNS:
 *    true -- Keep going
 *    false -- The program is quitting
 *
 * SEE ALSO:
 *    W32Main_RunModal()
 ******************************************************************************/
static bool DoOneMessage(HWND Dlg)
{
    MSG Msg;

    if(!PeekMessageW(&Msg,NULL,0,0,PM_REMOVE))
    {
        if(!W32SYS_RunIdleTimers())
            WaitMessage();
        return true;
    }
    if(Msg.message==WM_QUIT)
    {
        m_ExitCode=(int)Msg.wParam;
        return false;
    }

    if(Dlg!=NULL)
    {
        if(W32Dialog::HandleKey(&Msg) || IsDialogMessageW(Dlg,&Msg))
            return true;
    }
    else
    {
        if(W32MW_HandleKey(&Msg))
            return true;
        SendWheelToMouse(Msg);
    }
    TranslateMessage(&Msg);
    DispatchMessageW(&Msg);
    return true;
}

/*******************************************************************************
 * NAME:
 *    W32Main_RunModal
 *
 * SYNOPSIS:
 *    void W32Main_RunModal(HWND Dlg,const bool *Done);
 *
 * PARAMETERS:
 *    Dlg [I] -- The dialog that is open
 *    Done [I] -- This is set to true when the dialog is finished
 *
 * FUNCTION:
 *    Runs the message loop until a dialog is finished.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    W32_Dialog.h/W32Dialog::Run()
 ******************************************************************************/
void W32Main_RunModal(HWND Dlg,const bool *Done)
{
    while(!*Done)
    {
        if(!DoOneMessage(Dlg))
        {
            /* Quitting, so pass it on to the main loop */
            PostQuitMessage(m_ExitCode);
            return;
        }
    }
}
