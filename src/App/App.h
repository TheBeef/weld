/*******************************************************************************
 * FILENAME:
 *    App.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the entry points the UI calls to start and stop the
 *    program.  The UI's main() calls AppInit() to handle the command line,
 *    then sets up the GUI framework, calls AppStart() and runs the GUI's
 *    main loop.  AppShutdown() is called when the main loop ends.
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
#ifndef __APP_H_
#define __APP_H_

/***  HEADER FILES TO INCLUDE          ***/

/***  DEFINES                          ***/
#define APP_VERSION             "3.99.0-cpp1"
/* AppInit() returns this to say the GUI should run */
#define APP_RUN_GUI             -1

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
int AppInit(int argc,char *argv[]);
bool AppStart(void);
void AppShutdown(void);

#endif   /* end of "#ifndef __APP_H_" */
