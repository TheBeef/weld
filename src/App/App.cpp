/*******************************************************************************
 * FILENAME:
 *    App.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file starts the program: it loads the settings, parses the
 *    command line (compatible with Meld's) and opens the main window.
 *
 * COPYRIGHT:
 *    Copyright 2026 by Paul Hutchinson
 *    Derived from Meld, Copyright (C) 2002-2006 Stephen Kennedy,
 *    2010-2026 Kai Willadsen.
 *
 *    This program is free software; you can redistribute it and/or modify
 *    it under the terms of the GNU General Public License as published by
 *    the Free Software Foundation; either version 2 of the License, or (at
 *    your option) any later version.
 *
 ******************************************************************************/

/*** HEADER FILES TO INCLUDE  ***/
#include "App/App.h"
#include "App/MainWindow.h"
#include "App/VersionCheckSystem.h"
#include "OS/OSFile.h"
#include "OS/OSProcess.h"
#include "Session/Session.h"
#include "Settings/Settings.h"
#include "UI/UISystem.h"
#include "Version.h"
#include <stdio.h>
#include <string.h>
#include <string>
#include <vector>

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/
struct CmdLine
{
    std::vector<std::vector<std::string> > Diffs;
    std::vector<std::string> Labels;
    std::string Output;
    bool AutoMerge;
};

/*** FUNCTION PROTOTYPES      ***/
static int ParseCmdLine(int argc,char *argv[],struct CmdLine &Cmd);
static void PrintUsage(const char *ProgName);
static void AskAboutNewVersionCheck(void);

/*** VARIABLE DEFINITIONS     ***/
static MainWindow *m_MainWindow;
static struct CmdLine m_CmdLine;

/*******************************************************************************
 * NAME:
 *    AppInit
 *
 * SYNOPSIS:
 *    int AppInit(int argc,char *argv[]);
 *
 * PARAMETERS:
 *    argc [I] -- The number of command line arguments
 *    argv [I] -- The command line arguments
 *
 * FUNCTION:
 *    Handles the command line and loads the settings and the session info.
 *    This is called before the GUI framework is started (so --help works
 *    without a display).
 *
 * RETURNS:
 *    APP_RUN_GUI -- Start the GUI and call AppStart()
 *    Anything else -- Exit with this exit code
 *
 * SEE ALSO:
 *    AppStart(), AppShutdown()
 ******************************************************************************/
int AppInit(int argc,char *argv[])
{
    std::vector<std::string> Args;
    std::vector<char *> UTF8Argv;
    unsigned int d;
    unsigned int p;
    unsigned int r;
    int Ret;

    /* Get the arguments in UTF-8 (on Windows argv[] is in the ANSI code
       page) */
    OS_GetCmdLineArgs(argc,argv,Args);
    for(r=0;r<Args.size();r++)
        UTF8Argv.push_back(&Args[r][0]);
    UTF8Argv.push_back(NULL);

    Ret=ParseCmdLine((int)Args.size(),UTF8Argv.data(),m_CmdLine);
    if(Ret!=APP_RUN_GUI)
        return Ret;

    /* Change the paths to use '/' (on Windows the user may use '\') */
    for(d=0;d<m_CmdLine.Diffs.size();d++)
        for(p=0;p<m_CmdLine.Diffs[d].size();p++)
            m_CmdLine.Diffs[d][p]=OS_NormPath(m_CmdLine.Diffs[d][p]);
    if(!m_CmdLine.Output.empty())
        m_CmdLine.Output=OS_NormPath(m_CmdLine.Output);

    LoadSettings();
    LoadSession();
    return APP_RUN_GUI;
}

/*******************************************************************************
 * NAME:
 *    AppStart
 *
 * SYNOPSIS:
 *    bool AppStart(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Opens the main window and the comparisons asked for on the command
 *    line.  This is called by the UI after the GUI framework has been set
 *    up.
 *
 * RETURNS:
 *    true -- Run the GUI's main loop
 *    false -- There was an error (exit)
 *
 * SEE ALSO:
 *    AppInit(), AppShutdown()
 ******************************************************************************/
bool AppStart(void)
{
    struct FileDiffOptions Opts;
    struct CmdLine &Cmd=m_CmdLine;
    unsigned int d;
    unsigned int l;
    bool Opened;

    m_MainWindow=new MainWindow;
    if(!m_MainWindow->Init())
    {
        fprintf(stderr,"Could not make the main window\n");
        return false;
    }
    m_MainWindow->Show();

    AskAboutNewVersionCheck();
    InitVersionCheckSystem(m_MainWindow->GetUIWindow());

    Opened=false;
    for(d=0;d<Cmd.Diffs.size();d++)
    {
        if(d==0 && (!Cmd.Output.empty() || Cmd.AutoMerge ||
                !Cmd.Labels.empty()))
        {
            Opts.AutoMerge=Cmd.AutoMerge;
            Opts.PromptResolve=false;
            Opts.MergeOutput=Cmd.Output;
            Opts.ParentVC=NULL;
            for(l=0;l<Cmd.Labels.size() && l<3;l++)
                Opts.Labels[l]=Cmd.Labels[l];
            if(m_MainWindow->OpenFileDiff(Cmd.Diffs[d],&Opts)!=NULL)
                Opened=true;
            continue;
        }
        if(m_MainWindow->OpenPaths(Cmd.Diffs[d]))
            Opened=true;
    }
    if(!Opened && Cmd.Diffs.empty())
        m_MainWindow->NewComparison();

    return true;
}

/*******************************************************************************
 * NAME:
 *    AppShutdown
 *
 * SYNOPSIS:
 *    void AppShutdown(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Frees everything before the program exits.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    AppInit(), AppStart()
 ******************************************************************************/
void AppShutdown(void)
{
    ShutDownVersionCheckSystem();
    delete m_MainWindow;
    m_MainWindow=NULL;
}

/*******************************************************************************
 * NAME:
 *    ParseCmdLine
 *
 * SYNOPSIS:
 *    static int ParseCmdLine(int argc,char *argv[],struct CmdLine &Cmd);
 *
 * PARAMETERS:
 *    argc [I] -- The number of arguments
 *    argv [I] -- The arguments
 *    Cmd [O] -- The parsed command line
 *
 * FUNCTION:
 *    Parses the command line.  The options are the same as Meld's:
 *        weld [OPTION...] [PATH1 [PATH2 [PATH3]]]
 *        --diff PATH1 PATH2 [PATH3]  (may be given more than once)
 *        -L, --label LABEL
 *        -o, --output FILE
 *        -a, --auto-merge
 *        -n, --newtab, -u, --unified (ignored)
 *        -h, --help, --version
 *
 * RETURNS:
 *    APP_RUN_GUI -- Run the program
 *    Anything else -- Exit with this code
 *
 * SEE ALSO:
 *    AppInit()
 ******************************************************************************/
static int ParseCmdLine(int argc,char *argv[],struct CmdLine &Cmd)
{
    std::vector<std::string> Args;
    std::vector<std::string> Group;
    const char *Arg;
    int r;

    Cmd.AutoMerge=false;
    for(r=1;r<argc;r++)
    {
        Arg=argv[r];
        if(strcmp(Arg,"-h")==0 || strcmp(Arg,"--help")==0)
        {
            PrintUsage(argv[0]);
            return 0;
        }
        else if(strcmp(Arg,"--version")==0)
        {
            printf("Weld %s\n",WELD_VERSION_STR);
            return 0;
        }
        else if(strcmp(Arg,"-L")==0 || strcmp(Arg,"--label")==0)
        {
            if(r+1>=argc)
            {
                fprintf(stderr,"%s needs a value\n",Arg);
                return 2;
            }
            Cmd.Labels.push_back(argv[++r]);
        }
        else if(strncmp(Arg,"--label=",8)==0)
        {
            Cmd.Labels.push_back(Arg+8);
        }
        else if(strcmp(Arg,"-o")==0 || strcmp(Arg,"--output")==0)
        {
            if(r+1>=argc)
            {
                fprintf(stderr,"%s needs a value\n",Arg);
                return 2;
            }
            Cmd.Output=argv[++r];
        }
        else if(strncmp(Arg,"--output=",9)==0)
        {
            Cmd.Output=Arg+9;
        }
        else if(strcmp(Arg,"-a")==0 || strcmp(Arg,"--auto-merge")==0)
        {
            Cmd.AutoMerge=true;
        }
        else if(strcmp(Arg,"-n")==0 || strcmp(Arg,"--newtab")==0 ||
                strcmp(Arg,"-u")==0 || strcmp(Arg,"--unified")==0 ||
                strcmp(Arg,"--auto-compare")==0)
        {
            /* Ignored for compatibility */
        }
        else if(strcmp(Arg,"--diff")==0)
        {
            Group.clear();
            while(r+1<argc && argv[r+1][0]!='-')
                Group.push_back(argv[++r]);
            if(Group.empty() || Group.size()>3)
            {
                fprintf(stderr,"--diff needs 1 to 3 paths\n");
                return 2;
            }
            Cmd.Diffs.push_back(Group);
        }
        else if(strcmp(Arg,"--")==0)
        {
            for(r++;r<argc;r++)
                Args.push_back(argv[r]);
        }
        else if(Arg[0]=='-' && Arg[1]!=0)
        {
            fprintf(stderr,"Unknown option %s\n",Arg);
            PrintUsage(argv[0]);
            return 2;
        }
        else
        {
            Args.push_back(Arg);
        }
    }

    if(Args.size()>3)
    {
        fprintf(stderr,"too many arguments (wanted 0-3, got %d)\n",
                (int)Args.size());
        return 2;
    }
    if(Cmd.AutoMerge && Args.size()<3)
    {
        fprintf(stderr,"can't auto-merge less than 3 files\n");
        return 2;
    }
    if(!Args.empty())
        Cmd.Diffs.insert(Cmd.Diffs.begin(),Args);
    return APP_RUN_GUI;
}

/*******************************************************************************
 * NAME:
 *    PrintUsage
 *
 * SYNOPSIS:
 *    static void PrintUsage(const char *ProgName);
 *
 * PARAMETERS:
 *    ProgName [I] -- The name the program was run as
 *
 * FUNCTION:
 *    Prints the command line help.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    ParseCmdLine()
 ******************************************************************************/
static void PrintUsage(const char *ProgName)
{
    printf("Usage:\n");
    printf("    %s                          Start with an empty window\n",
            ProgName);
    printf("    %s <file|folder>            Start a version control "
            "comparison\n",ProgName);
    printf("    %s <file> <file> [<file>]   Start a 2- or 3-way file "
            "comparison\n",ProgName);
    printf("    %s <folder> <folder> [<folder>] Start a 2- or 3-way "
            "folder comparison\n",ProgName);
    printf("\nOptions:\n");
    printf("    -L, --label LABEL     Set label to use instead of file "
            "name\n");
    printf("    -o, --output FILE     Set the target file for saving a "
            "merge result\n");
    printf("    -a, --auto-merge      Automatically merge files\n");
    printf("    --diff P1 P2 [P3]     Create a diff tab for the supplied "
            "files or folders\n");
    printf("    -h, --help            Show this help\n");
    printf("    --version             Show the version\n");
}

/*******************************************************************************
 * NAME:
 *    AskAboutNewVersionCheck
 *
 * SYNOPSIS:
 *    static void AskAboutNewVersionCheck(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Asks the user if they want to check for new versions automatically.  If
 *    they do it opens the preferences so they can pick how often.  This is
 *    only done if they have never been asked (the setting isn't in the
 *    settings file).
 *
 * RETURNS:
 *    NONE
 *
 * NOTES:
 *    The main window must be open.
 *
 * SEE ALSO:
 *    VersionCheckSystem.cpp/InitVersionCheckSystem()
 ******************************************************************************/
static void AskAboutNewVersionCheck(void)
{
    if(g_Settings.NewVersionCheck!=e_NewVersionCheckMAX)
        return;

    if(UIAskYesNo("New Version Check","Do you want Weld to check for new "
            "versions automatically?"))
    {
        m_MainWindow->DoPreferences(e_UIPRD_Page_NewVersion);
    }

    /* If they said no (or cancelled the preferences) only check when they
       use the menu.  This also stops us from asking again. */
    if(g_Settings.NewVersionCheck==e_NewVersionCheckMAX)
    {
        g_Settings.NewVersionCheck=e_NewVersionCheck_Manual;
        SaveSettings();
    }
}
