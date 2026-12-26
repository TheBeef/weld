/*******************************************************************************
 * FILENAME:
 *    UISystem.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the API for general GUI services: message boxes,
 *    simple input requests, file requesters, timers, the clipboard and
 *    opening files with other programs.
 *
 *    Each GUI framework provides its own version of these functions (for
 *    example UI/QT/QT_System.cpp).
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
#ifndef __UISYSTEM_H_
#define __UISYSTEM_H_

/***  HEADER FILES TO INCLUDE          ***/
#include <stddef.h>
#include <stdint.h>
#include <string>
#include <vector>

/***  DEFINES                          ***/

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
typedef enum
{
    e_UIMsgBox_Info=0,
    e_UIMsgBox_Warning,
    e_UIMsgBox_Error,
    e_UIMsgBoxMAX
} e_UIMsgBoxType;

typedef enum
{
    e_UISaveChoice_Save=0,
    e_UISaveChoice_Discard,
    e_UISaveChoice_Cancel,
    e_UISaveChoiceMAX
} e_UISaveChoiceType;

/* These numbers are sent to the version check web site so don't change
   them */
typedef enum
{
    e_UIOS_Linux=0,             // Linux and any other UNIX
    e_UIOS_Windows=1,
    e_UIOS_MacOS=2,
    e_UIOSMAX
} e_UIOSType;

/* Opaque handle for a timer */
struct UITimer;
typedef struct UITimer t_UITimer;

/* Called when a timer goes off.  'UserData' is what was given to
   UIAllocTimer() */
typedef void (*t_UITimerCallback)(uintptr_t UserData);

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
void UIMsgBox(e_UIMsgBoxType Type,const char *Title,const char *Msg);
bool UIAskYesNo(const char *Title,const char *Msg);
e_UISaveChoiceType UIAskSaveDiscardCancel(const char *Title,const char *Msg);
bool UIAskString(const char *Title,const char *Label,std::string &Value);
bool UIAskInt(const char *Title,const char *Label,int Min,int Max,
        int &Value);

bool UIOpenFileReq(const char *Title,std::string &Path,
        const char *Filters=NULL);
bool UISaveFileReq(const char *Title,std::string &Path,
        const char *Filters=NULL);
bool UIOpenDirReq(const char *Title,std::string &Path);

t_UITimer *UIAllocTimer(t_UITimerCallback Callback,uintptr_t UserData);
void UIFreeTimer(t_UITimer *Timer);
void UITimerStart(t_UITimer *Timer,int Milliseconds,bool Repeat);
void UITimerStop(t_UITimer *Timer);

void UICopyToClipboard(const std::string &Text);
bool UIOpenExternal(const std::string &Path);
void UIBeep(void);
bool UITextContains(const std::string &Text,const std::string &Find);
void UIQuitApplication(void);
std::string UIGetVersionString(void);
e_UIOSType UIGetOSInfo(std::string &Name,std::string &Version);

#endif   /* end of "#ifndef __UISYSTEM_H_" */
