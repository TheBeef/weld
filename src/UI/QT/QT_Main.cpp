/*******************************************************************************
 * FILENAME:
 *    QT_Main.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has main() for the Qt version.  It sets up Qt and then hands
 *    control to the program (App/App.h).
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
#include "App/App.h"
#include <QApplication>

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    main
 *
 * SYNOPSIS:
 *    int main(int argc,char *argv[]);
 *
 * PARAMETERS:
 *    argc [I] -- The number of command line arguments
 *    argv [I] -- The command line arguments
 *
 * FUNCTION:
 *    Starts Qt, runs the program and the Qt main loop.
 *
 * RETURNS:
 *    The exit code.
 *
 * SEE ALSO:
 *    App.h/AppInit(), App.h/AppStart()
 ******************************************************************************/
int main(int argc,char *argv[])
{
    int Ret;

    Ret=AppInit(argc,argv);
    if(Ret!=APP_RUN_GUI)
        return Ret;

    QApplication App(argc,argv);
    QApplication::setApplicationName("Weld");
    QApplication::setOrganizationName("Paul Hutchinson");
    QApplication::setApplicationVersion(APP_VERSION);

    if(!AppStart())
        return 1;
    Ret=App.exec();
    AppShutdown();
    return Ret;
}
