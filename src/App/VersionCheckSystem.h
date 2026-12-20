/*******************************************************************************
 * FILENAME:
 *    VersionCheckSystem.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the API to the version check system.  It asks the Weld web
 *    site what the latest version is (when the user asks or automatically,
 *    depending on the settings).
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
#ifndef __VERSIONCHECKSYSTEM_H_
#define __VERSIONCHECKSYSTEM_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "UI/UIMainWindow.h"

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
/* See Version.h for what the parts mean */
struct VersionNumber
{
    unsigned int Major;
    unsigned int Minor;
    unsigned int Rev;
    unsigned int Patch;
};

typedef enum
{
    e_VersionCheckEvent_Connected=0,    // Connected, reading the version
    e_VersionCheckEvent_Done,           // Call GetLatestVersion()
    e_VersionCheckEvent_Error,          // Could not get the version
    e_VersionCheckEventMAX
} e_VersionCheckEventType;

/* Called as the check runs (see StartVersionCheck()) */
typedef void (*t_VersionCheckCallback)(e_VersionCheckEventType Event);

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
void InitVersionCheckSystem(t_UIMainWindow *Win);
void ShutDownVersionCheckSystem(void);
bool StartVersionCheck(t_VersionCheckCallback Callback);
void StopVersionCheck(void);
bool GetLatestVersion(struct VersionNumber &Latest);
void NewVersionCheck_ApplySettings(void);

#endif   /* end of "#ifndef __VERSIONCHECKSYSTEM_H_" */
