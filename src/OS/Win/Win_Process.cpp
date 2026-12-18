/*******************************************************************************
 * FILENAME:
 *    Win_Process.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Windows version of the OS process functions (running
 *    the version control programs, starting an external editor, and
 *    getting the command line).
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
#include "OS/OSProcess.h"
#include "OS/Win/Win_Str.h"
#include <thread>
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <shellapi.h>

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/
static bool MakeCmdLine(const std::vector<std::string> &Args,
        std::wstring &AppName,std::wstring &CmdLine);
static bool FindProgram(const std::wstring &Name,std::wstring &FullPath);
static void QuoteArg(const std::wstring &Arg,std::wstring &CmdLine);
static void ReadPipe(HANDLE Pipe,std::string *Data);

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    OS_RunProcess
 *
 * SYNOPSIS:
 *    OSProcessResult OS_RunProcess(const std::vector<std::string> &Args,
 *            const std::string &WorkingDir);
 *
 * PARAMETERS:
 *    Args [I] -- The program to run (Args[0]) and its arguments
 *    WorkingDir [I] -- The directory to run the program in ("" for the
 *                      current directory)
 *
 * FUNCTION:
 *    Runs a program, waits for it to finish, and collects everything it
 *    writes to stdout and stderr.  stdin is connected to NUL.  The program
 *    is run without a console window.
 *
 * RETURNS:
 *    The result.  'Started' is false if the program couldn't be run.
 *
 * SEE ALSO:
 *    OS_StartDetached()
 ******************************************************************************/
OSProcessResult OS_RunProcess(const std::vector<std::string> &Args,
        const std::string &WorkingDir)
{
    OSProcessResult Ret;
    std::wstring AppName;
    std::wstring CmdLine;
    std::wstring WDir;
    SECURITY_ATTRIBUTES SA;
    HANDLE OutRead;
    HANDLE OutWrite;
    HANDLE ErrRead;
    HANDLE ErrWrite;
    HANDLE NulIn;
    STARTUPINFOW SI;
    PROCESS_INFORMATION PI;
    DWORD ExitCode;
    BOOL Ok;

    Ret.Started=false;
    Ret.ExitCode=-1;
    if(!MakeCmdLine(Args,AppName,CmdLine))
        return Ret;

    /* The child's ends of the pipes must be inheritable, ours must not */
    SA.nLength=sizeof(SA);
    SA.lpSecurityDescriptor=NULL;
    SA.bInheritHandle=TRUE;
    if(!CreatePipe(&OutRead,&OutWrite,&SA,0))
        return Ret;
    if(!CreatePipe(&ErrRead,&ErrWrite,&SA,0))
    {
        CloseHandle(OutRead);
        CloseHandle(OutWrite);
        return Ret;
    }
    SetHandleInformation(OutRead,HANDLE_FLAG_INHERIT,0);
    SetHandleInformation(ErrRead,HANDLE_FLAG_INHERIT,0);
    NulIn=CreateFileW(L"NUL",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,
            &SA,OPEN_EXISTING,0,NULL);

    ZeroMemory(&SI,sizeof(SI));
    SI.cb=sizeof(SI);
    SI.dwFlags=STARTF_USESTDHANDLES;
    SI.hStdInput=NulIn;
    SI.hStdOutput=OutWrite;
    SI.hStdError=ErrWrite;
    ZeroMemory(&PI,sizeof(PI));

    if(!WorkingDir.empty())
        WDir=Win_NativePath(WorkingDir);

    /* CreateProcessW() may change the command line buffer, so it can't be
       a const string */
    CmdLine.push_back(0);
    Ok=CreateProcessW(AppName.c_str(),&CmdLine[0],NULL,NULL,TRUE,
            CREATE_NO_WINDOW,NULL,WDir.empty()?NULL:WDir.c_str(),&SI,&PI);

    /* Close the child's ends so ReadFile() ends when the child exits */
    CloseHandle(OutWrite);
    CloseHandle(ErrWrite);
    if(NulIn!=INVALID_HANDLE_VALUE)
        CloseHandle(NulIn);

    if(!Ok)
    {
        CloseHandle(OutRead);
        CloseHandle(ErrRead);
        return Ret;
    }
    Ret.Started=true;
    CloseHandle(PI.hThread);

    /* Read stderr in another thread so the child can't block writing to
       one pipe while we are waiting on the other */
    std::thread ErrThread(ReadPipe,ErrRead,&Ret.StdErr);
    ReadPipe(OutRead,&Ret.StdOut);
    ErrThread.join();
    CloseHandle(OutRead);
    CloseHandle(ErrRead);

    WaitForSingleObject(PI.hProcess,INFINITE);
    if(GetExitCodeProcess(PI.hProcess,&ExitCode))
        Ret.ExitCode=(int)ExitCode;
    CloseHandle(PI.hProcess);
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    ReadPipe
 *
 * SYNOPSIS:
 *    static void ReadPipe(HANDLE Pipe,std::string *Data);
 *
 * PARAMETERS:
 *    Pipe [I] -- The pipe to read from
 *    Data [O] -- Everything read from the pipe
 *
 * FUNCTION:
 *    Reads from a pipe until it is closed.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static void ReadPipe(HANDLE Pipe,std::string *Data)
{
    char Buff[65536];
    DWORD Bytes;

    while(ReadFile(Pipe,Buff,sizeof(Buff),&Bytes,NULL) && Bytes>0)
        Data->append(Buff,Bytes);
}

/*******************************************************************************
 * NAME:
 *    OS_StartDetached
 *
 * SYNOPSIS:
 *    bool OS_StartDetached(const std::vector<std::string> &Args);
 *
 * PARAMETERS:
 *    Args [I] -- The program to run (Args[0]) and its arguments
 *
 * FUNCTION:
 *    Starts a program and doesn't wait for it (used for the external
 *    editor).
 *
 * RETURNS:
 *    true -- The program was started
 *    false -- The program couldn't be run
 *
 * SEE ALSO:
 *    OS_RunProcess()
 ******************************************************************************/
bool OS_StartDetached(const std::vector<std::string> &Args)
{
    std::wstring AppName;
    std::wstring CmdLine;
    STARTUPINFOW SI;
    PROCESS_INFORMATION PI;

    if(!MakeCmdLine(Args,AppName,CmdLine))
        return false;

    ZeroMemory(&SI,sizeof(SI));
    SI.cb=sizeof(SI);
    ZeroMemory(&PI,sizeof(PI));
    CmdLine.push_back(0);
    if(!CreateProcessW(AppName.c_str(),&CmdLine[0],NULL,NULL,FALSE,
            CREATE_NEW_PROCESS_GROUP,NULL,NULL,&SI,&PI))
    {
        return false;
    }
    CloseHandle(PI.hThread);
    CloseHandle(PI.hProcess);
    return true;
}

/*******************************************************************************
 * NAME:
 *    OS_GetCmdLineArgs
 *
 * SYNOPSIS:
 *    void OS_GetCmdLineArgs(int argc,char *argv[],
 *            std::vector<std::string> &Args);
 *
 * PARAMETERS:
 *    argc [I] -- The argc passed to main() (not used on Windows)
 *    argv [I] -- The argv passed to main() (not used on Windows)
 *    Args [O] -- The command line arguments in UTF-8 (including the
 *                program name as Args[0])
 *
 * FUNCTION:
 *    Gets the command line arguments as UTF-8.  The argv passed to main()
 *    on Windows uses the ANSI code page, which loses any characters
 *    outside it, so the wide command line is used instead.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void OS_GetCmdLineArgs(int argc,char *argv[],std::vector<std::string> &Args)
{
    wchar_t **WArgv;
    int WArgc;
    int r;

    Args.clear();
    WArgv=CommandLineToArgvW(GetCommandLineW(),&WArgc);
    if(WArgv==NULL)
    {
        /* Fall back to the ANSI version */
        for(r=0;r<argc;r++)
            Args.push_back(argv[r]);
        return;
    }
    for(r=0;r<WArgc;r++)
        Args.push_back(Win_WideToUTF8(WArgv[r]));
    LocalFree(WArgv);
}

/*******************************************************************************
 * NAME:
 *    MakeCmdLine
 *
 * SYNOPSIS:
 *    static bool MakeCmdLine(const std::vector<std::string> &Args,
 *            std::wstring &AppName,std::wstring &CmdLine);
 *
 * PARAMETERS:
 *    Args [I] -- The program and its arguments
 *    AppName [O] -- The full path to the program to run
 *    CmdLine [O] -- The command line to pass to CreateProcessW()
 *
 * FUNCTION:
 *    Finds the program to run and builds a Windows command line from a
 *    list of arguments.
 *
 *    .bat and .cmd files can't be run directly, so they are run with
 *    "cmd.exe /d /s /c".
 *
 * RETURNS:
 *    true -- AppName and CmdLine were filled in
 *    false -- The program couldn't be found
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static bool MakeCmdLine(const std::vector<std::string> &Args,
        std::wstring &AppName,std::wstring &CmdLine)
{
    std::wstring Ext;
    std::wstring Line;
    wchar_t ComSpec[MAX_PATH+1];
    size_t Dot;
    size_t r;

    if(Args.empty())
        return false;
    if(!FindProgram(Win_NativePath(Args[0]),AppName))
    {
        SetLastError(ERROR_FILE_NOT_FOUND);
        return false;
    }

    Line.clear();
    QuoteArg(AppName,Line);
    for(r=1;r<Args.size();r++)
    {
        Line+=L" ";
        QuoteArg(Win_UTF8ToWide(Args[r]),Line);
    }

    Dot=AppName.find_last_of(L".\\");
    if(Dot!=std::wstring::npos && AppName[Dot]==L'.')
        Ext=AppName.substr(Dot);
    CharLowerW(&Ext[0]);
    if(Ext==L".bat" || Ext==L".cmd")
    {
        if(GetEnvironmentVariableW(L"ComSpec",ComSpec,MAX_PATH+1)==0)
            wcscpy(ComSpec,L"cmd.exe");
        if(!FindProgram(ComSpec,AppName))
            return false;
        CmdLine=L"cmd.exe /d /s /c \""+Line+L"\"";
    }
    else
    {
        CmdLine=Line;
    }
    return true;
}

/*******************************************************************************
 * NAME:
 *    FindProgram
 *
 * SYNOPSIS:
 *    static bool FindProgram(const std::wstring &Name,std::wstring &FullPath);
 *
 * PARAMETERS:
 *    Name [I] -- The program name ("git") or path
 *    FullPath [O] -- The full path to the program
 *
 * FUNCTION:
 *    Finds a program the way a command prompt would: if there is no
 *    extension .exe, .com, .bat, and .cmd are tried, and if there is no
 *    directory the PATH is searched.
 *
 * RETURNS:
 *    true -- The program was found
 *    false -- The program wasn't found
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static bool FindProgram(const std::wstring &Name,std::wstring &FullPath)
{
    static const wchar_t *Exts[]={L".exe",L".com",L".bat",L".cmd"};
    wchar_t Buff[32768];
    DWORD Len;
    unsigned int e;

    if(Name.empty())
        return false;

    /* Try the name as given (it may have an extension) */
    Len=SearchPathW(NULL,Name.c_str(),NULL,32768,Buff,NULL);
    if(Len>0 && Len<32768 &&
            (GetFileAttributesW(Buff)&FILE_ATTRIBUTE_DIRECTORY)==0)
    {
        FullPath.assign(Buff,Len);
        return true;
    }

    for(e=0;e<sizeof(Exts)/sizeof(Exts[0]);e++)
    {
        Len=SearchPathW(NULL,Name.c_str(),Exts[e],32768,Buff,NULL);
        if(Len>0 && Len<32768)
        {
            FullPath.assign(Buff,Len);
            return true;
        }
    }
    return false;
}

/*******************************************************************************
 * NAME:
 *    QuoteArg
 *
 * SYNOPSIS:
 *    static void QuoteArg(const std::wstring &Arg,std::wstring &CmdLine);
 *
 * PARAMETERS:
 *    Arg [I] -- The argument to add
 *    CmdLine [I/O] -- The command line to add the argument to
 *
 * FUNCTION:
 *    Adds an argument to a command line, quoting it so the program gets it
 *    back unchanged when the C runtime (or CommandLineToArgvW()) splits the
 *    command line up.  Backslashes are only special in front of a quote.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static void QuoteArg(const std::wstring &Arg,std::wstring &CmdLine)
{
    size_t r;
    size_t Slashes;

    if(!Arg.empty() && Arg.find_first_of(L" \t\n\v\"")==std::wstring::npos)
    {
        CmdLine+=Arg;
        return;
    }

    CmdLine+=L'"';
    for(r=0;;r++)
    {
        Slashes=0;
        while(r<Arg.size() && Arg[r]==L'\\')
        {
            Slashes++;
            r++;
        }
        if(r==Arg.size())
        {
            /* Double the slashes so they don't escape our closing quote */
            CmdLine.append(Slashes*2,L'\\');
            break;
        }
        if(Arg[r]==L'"')
        {
            /* Double the slashes and escape the quote */
            CmdLine.append(Slashes*2+1,L'\\');
            CmdLine+=L'"';
        }
        else
        {
            CmdLine.append(Slashes,L'\\');
            CmdLine+=Arg[r];
        }
    }
    CmdLine+=L'"';
}
