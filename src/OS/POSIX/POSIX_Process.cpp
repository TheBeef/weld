/*******************************************************************************
 * FILENAME:
 *    POSIX_Process.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the POSIX version of running other programs.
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
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/
static std::vector<char *> MakeArgv(const std::vector<std::string> &Args);

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    OS_RunProcess
 *
 * SYNOPSIS:
 *    OSProcessResult OS_RunProcess(const std::vector<std::string> &Args,
 *          const std::string &WorkingDir);
 *
 * PARAMETERS:
 *    Args [I] -- The program to run (Args[0]) and its arguments.  The
 *                program is searched for in the PATH.
 *    WorkingDir [I] -- The directory to run the program in (empty for the
 *                      current dir).
 *
 * FUNCTION:
 *    Runs a program, waits for it to finish and collects its output.
 *    stdin is connected to /dev/null.
 *
 * RETURNS:
 *    The results of running the program.  'Started' is false if the
 *    program could not be run.
 *
 * SEE ALSO:
 *    OS_StartDetached()
 ******************************************************************************/
OSProcessResult OS_RunProcess(const std::vector<std::string> &Args,
        const std::string &WorkingDir)
{
    OSProcessResult Ret;
    std::vector<char *> Argv;
    int OutPipe[2];
    int ErrPipe[2];
    int ExecPipe[2];
    int DevNull;
    pid_t Pid;
    int Status;
    char Buff[65536];
    ssize_t Bytes;
    struct pollfd Fds[2];
    bool OpenOut;
    bool OpenErr;
    int ExecErr;

    Ret.Started=false;
    Ret.ExitCode=-1;
    if(Args.empty())
        return Ret;

    if(pipe(OutPipe)!=0)
        return Ret;
    if(pipe(ErrPipe)!=0)
    {
        close(OutPipe[0]);
        close(OutPipe[1]);
        return Ret;
    }
    /* Used to find out if the exec failed */
    if(pipe2(ExecPipe,O_CLOEXEC)!=0)
    {
        close(OutPipe[0]);
        close(OutPipe[1]);
        close(ErrPipe[0]);
        close(ErrPipe[1]);
        return Ret;
    }

    Argv=MakeArgv(Args);
    Pid=fork();
    if(Pid==0)
    {
        /* Child */
        close(OutPipe[0]);
        close(ErrPipe[0]);
        close(ExecPipe[0]);
        DevNull=open("/dev/null",O_RDONLY);
        if(DevNull>=0)
            dup2(DevNull,0);
        dup2(OutPipe[1],1);
        dup2(ErrPipe[1],2);
        if(!WorkingDir.empty() && chdir(WorkingDir.c_str())!=0)
        {
            ExecErr=errno;
            if(write(ExecPipe[1],&ExecErr,sizeof(ExecErr))<0)
                _exit(127);
            _exit(127);
        }
        execvp(Argv[0],Argv.data());
        ExecErr=errno;
        if(write(ExecPipe[1],&ExecErr,sizeof(ExecErr))<0)
            _exit(127);
        _exit(127);
    }

    close(OutPipe[1]);
    close(ErrPipe[1]);
    close(ExecPipe[1]);
    for(char *p : Argv)
        free(p);

    if(Pid<0)
    {
        close(OutPipe[0]);
        close(ErrPipe[0]);
        close(ExecPipe[0]);
        return Ret;
    }

    /* If we can read from the exec pipe then the exec failed */
    Bytes=read(ExecPipe[0],&ExecErr,sizeof(ExecErr));
    close(ExecPipe[0]);
    Ret.Started=(Bytes!=sizeof(ExecErr));

    OpenOut=true;
    OpenErr=true;
    while(OpenOut || OpenErr)
    {
        Fds[0].fd=OpenOut?OutPipe[0]:-1;
        Fds[0].events=POLLIN;
        Fds[0].revents=0;
        Fds[1].fd=OpenErr?ErrPipe[0]:-1;
        Fds[1].events=POLLIN;
        Fds[1].revents=0;
        if(poll(Fds,2,-1)<0)
        {
            if(errno==EINTR)
                continue;
            break;
        }
        if(OpenOut && (Fds[0].revents&(POLLIN|POLLHUP|POLLERR)))
        {
            Bytes=read(OutPipe[0],Buff,sizeof(Buff));
            if(Bytes>0)
                Ret.StdOut.append(Buff,Bytes);
            else
                OpenOut=false;
        }
        if(OpenErr && (Fds[1].revents&(POLLIN|POLLHUP|POLLERR)))
        {
            Bytes=read(ErrPipe[0],Buff,sizeof(Buff));
            if(Bytes>0)
                Ret.StdErr.append(Buff,Bytes);
            else
                OpenErr=false;
        }
    }
    close(OutPipe[0]);
    close(ErrPipe[0]);

    while(waitpid(Pid,&Status,0)<0)
    {
        if(errno!=EINTR)
            return Ret;
    }
    if(WIFEXITED(Status))
        Ret.ExitCode=WEXITSTATUS(Status);
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    OS_StartDetached
 *
 * SYNOPSIS:
 *    bool OS_StartDetached(const std::vector<std::string> &Args);
 *
 * PARAMETERS:
 *    Args [I] -- The program to run and its arguments
 *
 * FUNCTION:
 *    Starts a program and doesn't wait for it (used for running an
 *    external editor).
 *
 * RETURNS:
 *    true -- The program was started
 *    false -- The program could not be started
 *
 * SEE ALSO:
 *    OS_RunProcess()
 ******************************************************************************/
bool OS_StartDetached(const std::vector<std::string> &Args)
{
    std::vector<char *> Argv;
    pid_t Pid;
    int Status;

    if(Args.empty())
        return false;

    Argv=MakeArgv(Args);
    Pid=fork();
    if(Pid==0)
    {
        /* Double fork so we don't leave zombies */
        if(fork()==0)
        {
            setsid();
            execvp(Argv[0],Argv.data());
            _exit(127);
        }
        _exit(0);
    }
    for(char *p : Argv)
        free(p);
    if(Pid<0)
        return false;
    waitpid(Pid,&Status,0);
    return true;
}

/*******************************************************************************
 * NAME:
 *    MakeArgv
 *
 * SYNOPSIS:
 *    static std::vector<char *> MakeArgv(
 *          const std::vector<std::string> &Args);
 *
 * PARAMETERS:
 *    Args [I] -- The arguments
 *
 * FUNCTION:
 *    Makes a NULL terminated argv list.  Each entry (other than the NULL)
 *    must be freed with free().
 *
 * RETURNS:
 *    The argv list.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static std::vector<char *> MakeArgv(const std::vector<std::string> &Args)
{
    std::vector<char *> Ret;
    unsigned int r;

    for(r=0;r<Args.size();r++)
        Ret.push_back(strdup(Args[r].c_str()));
    Ret.push_back(NULL);
    return Ret;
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
 *    argc [I] -- The argc passed to main()
 *    argv [I] -- The argv passed to main()
 *    Args [O] -- The command line arguments in UTF-8 (including the
 *                program name as Args[0])
 *
 * FUNCTION:
 *    Gets the command line arguments as UTF-8.  On POSIX systems the
 *    arguments are already UTF-8 so they are just copied.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void OS_GetCmdLineArgs(int argc,char *argv[],std::vector<std::string> &Args)
{
    int r;

    Args.clear();
    for(r=0;r<argc;r++)
        Args.push_back(argv[r]);
}
