/*******************************************************************************
 * FILENAME:
 *    W32_InputDialog.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the dialogs that ask the user for a string or a number
 *    (see UISystem.h).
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
#include "UI/UISystem.h"
#include "UI/Win32/W32_Dialog.h"
#include "UI/Win32/W32_Resource.h"
#include <stdlib.h>

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    UIAskString
 *
 * SYNOPSIS:
 *    bool UIAskString(const char *Title,const char *Label,
 *          std::string &Value);
 *    bool UIAskInt(const char *Title,const char *Label,int Min,int Max,
 *          int &Value);
 *
 * PARAMETERS:
 *    Title [I] -- The dialog title
 *    Label [I] -- The prompt
 *    Min [I] -- The smallest allowed value
 *    Max [I] -- The largest allowed value
 *    Value [I/O] -- The starting / entered value
 *
 * FUNCTION:
 *    Asks the user for a string / number.  Numbers outside the range are
 *    changed to the closest allowed one.
 *
 * RETURNS:
 *    true -- The user pressed OK
 *    false -- The user cancelled
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool UIAskString(const char *Title,const char *Label,std::string &Value)
{
    W32Dialog Input;

    if(!Input.Create(IDD_INPUT))
        return false;
    W32_SetText(Input.Dlg,Title);
    W32_SetText(Input.GetCtrl(IDC_INPUT_LABEL),Label);
    W32_SetText(Input.GetCtrl(IDC_INPUT_TEXT),Value);
    SendMessageW(Input.GetCtrl(IDC_INPUT_TEXT),EM_SETSEL,0,-1);
    if(!Input.Run())
        return false;
    Value=W32_GetText(Input.GetCtrl(IDC_INPUT_TEXT));
    return true;
}

bool UIAskInt(const char *Title,const char *Label,int Min,int Max,int &Value)
{
    W32Dialog Input;
    HWND Text;

    if(!Input.Create(IDD_INPUT))
        return false;
    W32_SetText(Input.Dlg,Title);
    W32_SetText(Input.GetCtrl(IDC_INPUT_LABEL),Label);
    Text=Input.GetCtrl(IDC_INPUT_TEXT);
    W32_SetText(Text,std::to_string(Value));
    SetWindowLongPtrW(Text,GWL_STYLE,GetWindowLongPtrW(Text,GWL_STYLE)|
            ES_NUMBER);
    SendMessageW(Text,EM_SETSEL,0,-1);
    if(!Input.Run())
        return false;
    Value=(int)strtol(W32_GetText(Text).c_str(),NULL,10);
    if(Value<Min)
        Value=Min;
    if(Value>Max)
        Value=Max;
    return true;
}
