/*******************************************************************************
 * FILENAME:
 *    Session.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file loads and saves the session info.  The session file is a text
 *    file with one "Key=Value" per line (the same format as the settings
 *    file).
 *
 *    To add something to the session add it to 'struct Session', give it a
 *    default in SetDefaultSession(), and add it to m_SessionTable.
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
#include "Session/Session.h"
#include "OS/OSFile.h"
#include "Settings/Settings.h"
#include <sstream>
#include <stdlib.h>

/*** DEFINES                  ***/
#define SESSION_FILENAME            "weld_session.conf"

/*** MACROS                   ***/
#define BOOL_SESSION(name)  {#name,e_SessionKind_Bool,&Session::name,\
        NULL,NULL,NULL}
#define INT_SESSION(name)   {#name,e_SessionKind_Int,NULL,&Session::name,\
        NULL,NULL}
#define INT64_SESSION(name) {#name,e_SessionKind_Int64,NULL,NULL,\
        &Session::name,NULL}
#define STR_SESSION(name)   {#name,e_SessionKind_String,NULL,NULL,\
        NULL,&Session::name}

/*** TYPE DEFINITIONS         ***/
typedef enum
{
    e_SessionKind_Bool=0,
    e_SessionKind_Int,
    e_SessionKind_Int64,
    e_SessionKind_String,
    e_SessionKindMAX
} e_SessionKindType;

struct SessionEntry
{
    const char *Key;
    e_SessionKindType Kind;
    bool Session::*BoolPtr;
    int Session::*IntPtr;
    int64_t Session::*Int64Ptr;
    std::string Session::*StrPtr;
};

/*** FUNCTION PROTOTYPES      ***/
static std::string GetSessionFilename(void);

/*** VARIABLE DEFINITIONS     ***/
struct Session g_Session;

static const struct SessionEntry m_SessionTable[]=
{
    STR_SESSION(NewDiffFileDir0),
    STR_SESSION(NewDiffFileDir1),
    STR_SESSION(NewDiffFileDir2),
    STR_SESSION(NewDiffFolderDir0),
    STR_SESSION(NewDiffFolderDir1),
    STR_SESSION(NewDiffFolderDir2),
    STR_SESSION(NewDiffVCDir),
    STR_SESSION(NewDiffPatchFolderDir),
    STR_SESSION(NewDiffPatchFileDir),
    INT64_SESSION(NextCheckTime),
};

/*******************************************************************************
 * NAME:
 *    SetDefaultSession
 *
 * SYNOPSIS:
 *    void SetDefaultSession(struct Session &S);
 *
 * PARAMETERS:
 *    S [O] -- The session info to fill in
 *
 * FUNCTION:
 *    Sets all the session info to the default values (what is used the first
 *    time the program is run).
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    LoadSession()
 ******************************************************************************/
void SetDefaultSession(struct Session &S)
{
    S.NewDiffFileDir0="";
    S.NewDiffFileDir1="";
    S.NewDiffFileDir2="";
    S.NewDiffFolderDir0="";
    S.NewDiffFolderDir1="";
    S.NewDiffFolderDir2="";
    S.NewDiffVCDir="";
    S.NewDiffPatchFolderDir="";
    S.NewDiffPatchFileDir="";
    S.NextCheckTime=0;
}

/*******************************************************************************
 * NAME:
 *    LoadSession
 *
 * SYNOPSIS:
 *    bool LoadSession(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Sets the defaults and then loads the user's session file into g_Session.
 *    Unknown keys are ignored.
 *
 * RETURNS:
 *    true -- The session file was loaded
 *    false -- The session file could not be read (the defaults are used).
 *             This is normal the first time the program is run.
 *
 * SEE ALSO:
 *    SaveSession()
 ******************************************************************************/
bool LoadSession(void)
{
    std::string Data;
    std::string Line;
    std::string Key;
    std::string Value;
    size_t Eq;
    unsigned int r;
    const struct SessionEntry *E;

    SetDefaultSession(g_Session);
    if(!OS_ReadWholeFile(GetSessionFilename(),Data))
        return false;

    std::istringstream In(Data);
    while(std::getline(In,Line))
    {
        if(Line.empty() || Line[0]=='#')
            continue;
        Eq=Line.find('=');
        if(Eq==std::string::npos)
            continue;
        Key=Line.substr(0,Eq);
        Value=SettingsUnescape(Line.substr(Eq+1));

        for(r=0;r<sizeof(m_SessionTable)/sizeof(m_SessionTable[0]);r++)
        {
            E=&m_SessionTable[r];
            if(Key!=E->Key)
                continue;
            switch(E->Kind)
            {
                case e_SessionKind_Bool:
                    g_Session.*(E->BoolPtr)=(Value=="1" || Value=="true");
                break;
                case e_SessionKind_Int:
                    g_Session.*(E->IntPtr)=atoi(Value.c_str());
                break;
                case e_SessionKind_Int64:
                    g_Session.*(E->Int64Ptr)=strtoll(Value.c_str(),NULL,10);
                break;
                case e_SessionKind_String:
                    g_Session.*(E->StrPtr)=Value;
                break;
                case e_SessionKindMAX:
                default:
                break;
            }
            break;
        }
    }
    return true;
}

/*******************************************************************************
 * NAME:
 *    SaveSession
 *
 * SYNOPSIS:
 *    bool SaveSession(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Saves g_Session to the user's session file.  Call this after changing
 *    something in g_Session.
 *
 * RETURNS:
 *    true -- The session info was saved
 *    false -- There was an error writing the file
 *
 * SEE ALSO:
 *    LoadSession()
 ******************************************************************************/
bool SaveSession(void)
{
    std::ostringstream Out;
    unsigned int r;
    const struct SessionEntry *E;

    Out<<"# Weld session\n";
    for(r=0;r<sizeof(m_SessionTable)/sizeof(m_SessionTable[0]);r++)
    {
        E=&m_SessionTable[r];
        Out<<E->Key<<"=";
        switch(E->Kind)
        {
            case e_SessionKind_Bool:
                Out<<(g_Session.*(E->BoolPtr)?"1":"0");
            break;
            case e_SessionKind_Int:
                Out<<g_Session.*(E->IntPtr);
            break;
            case e_SessionKind_Int64:
                Out<<g_Session.*(E->Int64Ptr);
            break;
            case e_SessionKind_String:
                Out<<SettingsEscape(g_Session.*(E->StrPtr));
            break;
            case e_SessionKindMAX:
            default:
            break;
        }
        Out<<"\n";
    }

    return OS_WriteWholeFile(GetSessionFilename(),Out.str());
}

/*******************************************************************************
 * NAME:
 *    GetSessionFilename
 *
 * SYNOPSIS:
 *    static std::string GetSessionFilename(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets the full path to the session file.
 *
 * RETURNS:
 *    The path to the session file.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static std::string GetSessionFilename(void)
{
    return OS_GetConfigDir()+OS_PathSep()+SESSION_FILENAME;
}
