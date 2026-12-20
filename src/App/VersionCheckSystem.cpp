/*******************************************************************************
 * FILENAME:
 *    VersionCheckSystem.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the version check system.  It reads the latest version
 *    from the web site and compares it to the version that is running.  It
 *    also does the automatic checks (see Settings.NewVersionCheck).
 *
 *    The web site is sent a GET for VERSION_CHECK_PATH with these args:
 *        osclass -- 0=Linux, 1=Windows, 2=macOS
 *        os -- The name of the OS / distro ("ubuntu")
 *        v -- The version of the OS ("24.04")
 *        b -- 32 or 64 bit program
 *        weld -- The version of Weld that is running ("1.2.0.0")
 *    and replies with the latest version for that OS as plain text (just
 *    "Major.Minor.Rev.Patch").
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
#include "App/VersionCheckSystem.h"
#include "App/Dialogs/Dialog_NewVersionCheck.h"
#include "App/WebRequest.h"
#include "Session/Session.h"
#include "Settings/Settings.h"
#include "UI/UISystem.h"
#include "Version.h"
#include <ctype.h>
#include <stdint.h>
#include <stdlib.h>
#include <string>
#include <time.h>

/*** DEFINES                  ***/
#define VERSION_CHECK_HOST      "www.weldmerge.org"
#define VERSION_CHECK_PORT      80
#define VERSION_CHECK_PATH      "/VersionCheck/Read.php"

/* Give up if the web site is quiet for this long (in ms) */
#define VERSION_CHECK_TIMEOUT   5000
/* How often to see if it's time for an automatic check (in ms) */
#define VERSION_CHECK_TICK      60000

#define VERSION_PART_COUNT      4       // Major.Minor.Rev.Patch
#define VERSION_PART_MAX        255     // Each part is a byte in WELD_VERSION

#define SECONDS_PER_DAY         ((int64_t)24*60*60)

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/
static std::string BuildCheckPath(void);
static std::string URLEncode(const std::string &Str);
static bool ParseVersion(const std::string &Str,struct VersionNumber &Ver);
static void WebRequestEvent(e_WebRequestEventType Event,
        const std::string &Page);
static void AutoCheckTick(uintptr_t UserData);
static void AutoCheckEvent(e_VersionCheckEventType Event);
static int64_t GetAutoCheckPeriod(void);
static void ResetNextCheckTime(void);

/*** VARIABLE DEFINITIONS     ***/
static t_UIMainWindow *m_VCS_Win;
static t_UITimer *m_VCS_Timer;
static t_WebRequest *m_VCS_Request;     // NULL if no check is running
static t_VersionCheckCallback m_VCS_Callback;
static struct VersionNumber m_VCS_Latest;       // From the last check that worked
static e_NewVersionCheckType m_VCS_LastSetting=e_NewVersionCheckMAX;

/*******************************************************************************
 * NAME:
 *    InitVersionCheckSystem
 *
 * SYNOPSIS:
 *    void InitVersionCheckSystem(t_UIMainWindow *Win);
 *
 * PARAMETERS:
 *    Win [I] -- The window to open the new version dialog over
 *
 * FUNCTION:
 *    Starts the version check system.  If the settings say to check on
 *    startup (or a check is due) then a check is started in the background.
 *
 * RETURNS:
 *    NONE
 *
 * NOTES:
 *    Needs to be called after the settings and session have been loaded.
 *
 * SEE ALSO:
 *    ShutDownVersionCheckSystem()
 ******************************************************************************/
void InitVersionCheckSystem(t_UIMainWindow *Win)
{
    m_VCS_Win=Win;
    m_VCS_LastSetting=g_Settings.NewVersionCheck;

    if(g_Settings.NewVersionCheck==e_NewVersionCheck_OnStartup)
        StartVersionCheck(AutoCheckEvent);
    else
        AutoCheckTick(0);

    m_VCS_Timer=UIAllocTimer(AutoCheckTick,0);
    UITimerStart(m_VCS_Timer,VERSION_CHECK_TICK,true);
}

/*******************************************************************************
 * NAME:
 *    ShutDownVersionCheckSystem
 *
 * SYNOPSIS:
 *    void ShutDownVersionCheckSystem(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Stops the version check system (and any check that is running).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    InitVersionCheckSystem()
 ******************************************************************************/
void ShutDownVersionCheckSystem(void)
{
    StopVersionCheck();
    if(m_VCS_Timer!=NULL)
        UIFreeTimer(m_VCS_Timer);
    m_VCS_Timer=NULL;
    m_VCS_Win=NULL;
}

/*******************************************************************************
 * NAME:
 *    StartVersionCheck
 *
 * SYNOPSIS:
 *    bool StartVersionCheck(t_VersionCheckCallback Callback);
 *
 * PARAMETERS:
 *    Callback [I] -- See below
 *
 * FUNCTION:
 *    Starts asking the web site what the latest version is.  This returns
 *    right away and 'Callback' is called as things happen.  If a check is
 *    already running it is stopped first.
 *
 * RETURNS:
 *    true -- The check was started
 *    false -- There was an error ('Callback' will not be called)
 *
 * CALLBACKS:
 *==============================================================================
 * NAME:
 *    Callback
 *
 * SYNOPSIS:
 *    void Callback(e_VersionCheckEventType Event);
 *
 * PARAMETERS:
 *    Event [I] -- What happened:
 *                   e_VersionCheckEvent_Connected -- The web site answered
 *                   e_VersionCheckEvent_Done -- We have the latest version
 *                   e_VersionCheckEvent_Error -- The check failed
 *
 * FUNCTION:
 *    This function is called to say how the check is going.  Nothing more is
 *    sent after e_VersionCheckEvent_Done or e_VersionCheckEvent_Error.
 *
 * RETURNS:
 *    NONE
 *==============================================================================
 *
 * SEE ALSO:
 *    StopVersionCheck(), GetLatestVersion()
 ******************************************************************************/
bool StartVersionCheck(t_VersionCheckCallback Callback)
{
    StopVersionCheck();

    m_VCS_Callback=Callback;
    m_VCS_Request=StartWebRequest(VERSION_CHECK_HOST,VERSION_CHECK_PORT,
            BuildCheckPath(),VERSION_CHECK_TIMEOUT,WebRequestEvent);
    return m_VCS_Request!=NULL;
}

/*******************************************************************************
 * NAME:
 *    StopVersionCheck
 *
 * SYNOPSIS:
 *    void StopVersionCheck(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Stops the check that is running (if there is one).  The callback will
 *    not be called again.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    StartVersionCheck()
 ******************************************************************************/
void StopVersionCheck(void)
{
    if(m_VCS_Request!=NULL)
        FreeWebRequest(m_VCS_Request);
    m_VCS_Request=NULL;
}

/*******************************************************************************
 * NAME:
 *    GetLatestVersion
 *
 * SYNOPSIS:
 *    bool GetLatestVersion(struct VersionNumber &Latest);
 *
 * PARAMETERS:
 *    Latest [O] -- The latest version on the web site
 *
 * FUNCTION:
 *    Gets the version found by the last check and compares it to the version
 *    that is running.
 *
 * RETURNS:
 *    true -- 'Latest' is newer than the version that is running
 *    false -- The version that is running is up to date (or is newer than
 *             the one on the web site)
 *
 * NOTES:
 *    Only call this after a check has sent e_VersionCheckEvent_Done.
 *
 * SEE ALSO:
 *    StartVersionCheck(), Version.h
 ******************************************************************************/
bool GetLatestVersion(struct VersionNumber &Latest)
{
    uint32_t FullVer;

    Latest=m_VCS_Latest;
    FullVer=((uint32_t)Latest.Major<<24)|((uint32_t)Latest.Minor<<16)|
            ((uint32_t)Latest.Rev<<8)|(uint32_t)Latest.Patch;
    return FullVer>(uint32_t)WELD_VERSION;
}

/*******************************************************************************
 * NAME:
 *    NewVersionCheck_ApplySettings
 *
 * SYNOPSIS:
 *    void NewVersionCheck_ApplySettings(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Applies any settings changes that relate to the version check system.
 *    If how often to check changed then the time to the next check starts
 *    again.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void NewVersionCheck_ApplySettings(void)
{
    if(g_Settings.NewVersionCheck==m_VCS_LastSetting)
        return;
    m_VCS_LastSetting=g_Settings.NewVersionCheck;
    ResetNextCheckTime();
}

/*******************************************************************************
 * NAME:
 *    BuildCheckPath
 *
 * SYNOPSIS:
 *    static std::string BuildCheckPath(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Makes the page to read (see the top of this file for what is in it).
 *
 * RETURNS:
 *    The path and args part of the URL.
 *
 * SEE ALSO:
 *    StartVersionCheck()
 ******************************************************************************/
static std::string BuildCheckPath(void)
{
    e_UIOSType OS;
    std::string Name;
    std::string Version;

    OS=UIGetOSInfo(Name,Version);
    return std::string(VERSION_CHECK_PATH)+
            "?osclass="+std::to_string((int)OS)+
            "&os="+URLEncode(Name)+
            "&v="+URLEncode(Version)+
            "&b="+std::to_string(sizeof(void *)*8)+
            "&weld="+URLEncode(WELD_VERSION_STR);
}

/*******************************************************************************
 * NAME:
 *    URLEncode
 *
 * SYNOPSIS:
 *    static std::string URLEncode(const std::string &Str);
 *
 * PARAMETERS:
 *    Str [I] -- The string to encode
 *
 * FUNCTION:
 *    Encodes a string so it can be used as a value in a URL.
 *
 * RETURNS:
 *    The encoded string.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static std::string URLEncode(const std::string &Str)
{
    static const char HexDigits[]="0123456789ABCDEF";
    std::string Ret;
    unsigned char c;
    unsigned int r;

    for(r=0;r<Str.size();r++)
    {
        c=Str[r];
        if((c>='A' && c<='Z') || (c>='a' && c<='z') || (c>='0' && c<='9') ||
                c=='-' || c=='.' || c=='_' || c=='~')
        {
            Ret+=c;
        }
        else
        {
            Ret+='%';
            Ret+=HexDigits[c>>4];
            Ret+=HexDigits[c&0x0F];
        }
    }
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    ParseVersion
 *
 * SYNOPSIS:
 *    static bool ParseVersion(const std::string &Str,
 *          struct VersionNumber &Ver);
 *
 * PARAMETERS:
 *    Str [I] -- The reply from the web site
 *    Ver [O] -- The version number.  Only changed if 'Str' is valid.
 *
 * FUNCTION:
 *    Converts "Major.Minor.Rev.Patch" into a version number.  There can be
 *    white space around it but nothing else (so a web page that isn't from
 *    the version check, like a WiFi login page, isn't taken as a version).
 *
 * RETURNS:
 *    true -- It was a version number
 *    false -- It was something else
 *
 * SEE ALSO:
 *    GetLatestVersion()
 ******************************************************************************/
static bool ParseVersion(const std::string &Str,struct VersionNumber &Ver)
{
    unsigned int Parts[VERSION_PART_COUNT];
    const char *p;
    int r;

    p=Str.c_str();
    while(isspace((unsigned char)*p))
        p++;

    for(r=0;r<VERSION_PART_COUNT;r++)
    {
        if(r>0)
        {
            if(*p!='.')
                return false;
            p++;
        }
        if(!isdigit((unsigned char)*p))
            return false;
        Parts[r]=0;
        while(isdigit((unsigned char)*p))
        {
            Parts[r]=Parts[r]*10+(*p-'0');
            if(Parts[r]>VERSION_PART_MAX)
                return false;
            p++;
        }
    }

    while(isspace((unsigned char)*p))
        p++;
    if(*p!=0)
        return false;

    Ver.Major=Parts[0];
    Ver.Minor=Parts[1];
    Ver.Rev=Parts[2];
    Ver.Patch=Parts[3];
    return true;
}

/*******************************************************************************
 * NAME:
 *    WebRequestEvent
 *
 * SYNOPSIS:
 *    static void WebRequestEvent(e_WebRequestEventType Event,
 *          const std::string &Page);
 *
 * PARAMETERS:
 *    Event [I] -- What happened
 *    Page [I] -- The reply from the web site
 *
 * FUNCTION:
 *    Handles the events from the web request and passes them on to who ever
 *    started the check.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    StartVersionCheck()
 ******************************************************************************/
static void WebRequestEvent(e_WebRequestEventType Event,
        const std::string &Page)
{
    e_VersionCheckEventType CheckEvent;

    if(Event==e_WebRequestEvent_Connected)
    {
        m_VCS_Callback(e_VersionCheckEvent_Connected);
        return;
    }

    CheckEvent=e_VersionCheckEvent_Error;
    if(Event==e_WebRequestEvent_Done && ParseVersion(Page,m_VCS_Latest))
        CheckEvent=e_VersionCheckEvent_Done;

    /* We are done with the request.  Free it first because the callback may
       start another check. */
    StopVersionCheck();
    m_VCS_Callback(CheckEvent);
}

/*******************************************************************************
 * NAME:
 *    AutoCheckTick
 *
 * SYNOPSIS:
 *    static void AutoCheckTick(uintptr_t UserData);
 *
 * PARAMETERS:
 *    UserData [I] -- Not used
 *
 * FUNCTION:
 *    This is called regularly.  It starts a check in the background if it is
 *    time for one.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    AutoCheckEvent()
 ******************************************************************************/
static void AutoCheckTick(uintptr_t)
{
    if(GetAutoCheckPeriod()==0 || (int64_t)time(NULL)<g_Session.NextCheckTime)
        return;

    /* Don't get in the way of a check that is already going */
    if(m_VCS_Request!=NULL || IsNewVersionCheckDialogOpen())
        return;

    /* Do this now so that if it fails we don't try again every tick */
    ResetNextCheckTime();
    StartVersionCheck(AutoCheckEvent);
}

/*******************************************************************************
 * NAME:
 *    AutoCheckEvent
 *
 * SYNOPSIS:
 *    static void AutoCheckEvent(e_VersionCheckEventType Event);
 *
 * PARAMETERS:
 *    Event [I] -- What happened
 *
 * FUNCTION:
 *    Handles the events from an automatic check.  The user is only told if
 *    there is a new version.  Errors are ignored (the user didn't ask for
 *    this check and may just be off line).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    AutoCheckTick()
 ******************************************************************************/
static void AutoCheckEvent(e_VersionCheckEventType Event)
{
    struct VersionNumber Latest;

    if(Event==e_VersionCheckEvent_Done && GetLatestVersion(Latest))
        RunNewVersionCheckDialog(m_VCS_Win,true);
}

/*******************************************************************************
 * NAME:
 *    GetAutoCheckPeriod
 *
 * SYNOPSIS:
 *    static int64_t GetAutoCheckPeriod(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets how often the settings say to check for a new version.
 *
 * RETURNS:
 *    The number of seconds between checks or 0 if the checks aren't done on
 *    a schedule.
 *
 * SEE ALSO:
 *    ResetNextCheckTime()
 ******************************************************************************/
static int64_t GetAutoCheckPeriod(void)
{
    switch(g_Settings.NewVersionCheck)
    {
        case e_NewVersionCheck_Day:
            return SECONDS_PER_DAY;
        case e_NewVersionCheck_Month:
            return SECONDS_PER_DAY*30;
        case e_NewVersionCheck_Year:
            return SECONDS_PER_DAY*365;
        case e_NewVersionCheck_Manual:
        case e_NewVersionCheck_OnStartup:
        case e_NewVersionCheckMAX:
        default:
        break;
    }
    return 0;
}

/*******************************************************************************
 * NAME:
 *    ResetNextCheckTime
 *
 * SYNOPSIS:
 *    static void ResetNextCheckTime(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Works out when the next automatic check is and saves it in the session
 *    file.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    GetAutoCheckPeriod()
 ******************************************************************************/
static void ResetNextCheckTime(void)
{
    int64_t Period;

    Period=GetAutoCheckPeriod();
    if(Period==0)
        g_Session.NextCheckTime=0;
    else
        g_Session.NextCheckTime=(int64_t)time(NULL)+Period;
    SaveSession();
}
