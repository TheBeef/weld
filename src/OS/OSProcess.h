/*******************************************************************************
 * FILENAME:
 *    OSProcess.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the API for running other programs (used by the version
 *    control backends).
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
#ifndef __OSPROCESS_H_
#define __OSPROCESS_H_

/***  HEADER FILES TO INCLUDE          ***/
#include <string>
#include <vector>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
struct OSProcessResult
{
    bool Started;           // The program could be run
    int ExitCode;           // The exit code of the program
    std::string StdOut;     // Everything written to stdout
    std::string StdErr;     // Everything written to stderr
};

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
OSProcessResult OS_RunProcess(const std::vector<std::string> &Args,
        const std::string &WorkingDir);
bool OS_StartDetached(const std::vector<std::string> &Args);
void OS_GetCmdLineArgs(int argc,char *argv[],
        std::vector<std::string> &Args);

#endif   /* end of "#ifndef __OSPROCESS_H_" */
