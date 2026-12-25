/*******************************************************************************
 * FILENAME:
 *    W32_AboutDialog.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the about box.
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
#include "UI/UIDialogs.h"
#include "OS/Win/Win_Str.h"
#include "UI/UISystem.h"
#include "UI/Win32/W32_MainWindow.h"
#include "UI/Win32/W32_Resource.h"
#include <string.h>
#include <string>

/*** DEFINES                  ***/
#define ABOUT_WIDTH             300     // In dialog units

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/
struct HTMLEntity
{
    const wchar_t *Name;
    const wchar_t *Text;
};

/*** FUNCTION PROTOTYPES      ***/
static void ConvertHTML(const std::wstring &HTML,std::wstring &Heading,
        std::wstring &Text);
static HRESULT CALLBACK AboutCallback(HWND Win,UINT Msg,WPARAM wParam,
        LPARAM lParam,LONG_PTR UserData);

/*** VARIABLE DEFINITIONS     ***/
static const struct HTMLEntity m_Entities[]=
{
    {L"&copy;",L"\x00A9"},
    {L"&lt;",L"<"},
    {L"&gt;",L">"},
    {L"&quot;",L"\""},
    {L"&nbsp;",L" "},
    {L"&amp;",L"&"},
};

/*******************************************************************************
 * NAME:
 *    ConvertHTML
 *
 * SYNOPSIS:
 *    static void ConvertHTML(const std::wstring &HTML,std::wstring &Heading,
 *          std::wstring &Text);
 *
 * PARAMETERS:
 *    HTML [I] -- The text to convert
 *    Heading [O] -- The text that was in a heading (<h3>)
 *    Text [O] -- The rest of the text
 *
 * FUNCTION:
 *    Converts the simple HTML in the about text into what a Windows task
 *    dialog uses.  Task dialogs use the same tags for links, but paragraphs
 *    and line breaks have to be real line breaks.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    UIShowAboutDialog()
 ******************************************************************************/
static void ConvertHTML(const std::wstring &HTML,std::wstring &Heading,
        std::wstring &Text)
{
    std::wstring *Out;
    std::wstring Tag;
    size_t Pos;
    size_t End;
    size_t r;

    Heading=L"";
    Text=L"";
    Out=&Text;
    Pos=0;
    while(Pos<HTML.size())
    {
        if(HTML[Pos]==L'<' &&
                (End=HTML.find(L'>',Pos))!=std::wstring::npos)
        {
            Tag=HTML.substr(Pos,End-Pos+1);
            if(Tag==L"<h3>")
                Out=&Heading;
            else if(Tag==L"</h3>")
                Out=&Text;
            else if(Tag==L"<br>")
                *Out+=L"\n";
            else if(Tag==L"<p>" && !Text.empty())
                *Out+=L"\n\n";
            else if(Tag==L"</a>" || Tag.compare(0,3,L"<a ")==0)
                *Out+=Tag;
            Pos=End+1;
            continue;
        }
        for(r=0;r<sizeof(m_Entities)/sizeof(m_Entities[0]);r++)
        {
            if(HTML.compare(Pos,wcslen(m_Entities[r].Name),
                    m_Entities[r].Name)==0)
            {
                break;
            }
        }
        if(r<sizeof(m_Entities)/sizeof(m_Entities[0]))
        {
            *Out+=m_Entities[r].Text;
            Pos+=wcslen(m_Entities[r].Name);
            continue;
        }
        *Out+=HTML[Pos++];
    }
}

/*******************************************************************************
 * NAME:
 *    AboutCallback
 *
 * SYNOPSIS:
 *    static HRESULT CALLBACK AboutCallback(HWND Win,UINT Msg,WPARAM wParam,
 *          LPARAM lParam,LONG_PTR UserData);
 *
 * PARAMETERS:
 *    Win [I] -- The task dialog
 *    Msg [I] -- What happened (TDN_xxx)
 *    wParam [I] -- The first argument
 *    lParam [I] -- The second argument (the link for TDN_HYPERLINK_CLICKED)
 *    UserData [I] -- Not used
 *
 * FUNCTION:
 *    Opens the links in the about box.
 *
 * RETURNS:
 *    S_OK
 *
 * SEE ALSO:
 *    UIShowAboutDialog()
 ******************************************************************************/
static HRESULT CALLBACK AboutCallback(HWND Win,UINT Msg,WPARAM wParam,
        LPARAM lParam,LONG_PTR UserData)
{
    (void)Win;
    (void)wParam;
    (void)UserData;
    if(Msg==TDN_HYPERLINK_CLICKED)
        UIOpenExternal(Win_WideToUTF8((const wchar_t *)lParam));
    return S_OK;
}

/*******************************************************************************
 * NAME:
 *    UIShowAboutDialog
 *
 * SYNOPSIS:
 *    void UIShowAboutDialog(t_UIMainWindow *Win,const char *Text);
 *
 * PARAMETERS:
 *    Win [I] -- The parent window
 *    Text [I] -- The text to show (UTF-8).  This can have simple HTML in it
 *                (headings, paragraphs, links).
 *
 * FUNCTION:
 *    Shows the about box.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIShowAboutDialog(t_UIMainWindow *Win,const char *Text)
{
    TASKDIALOGCONFIG Config;
    std::wstring Heading;
    std::wstring Body;

    ConvertHTML(Win_UTF8ToWide(Text),Heading,Body);
    memset(&Config,0,sizeof(Config));
    Config.cbSize=sizeof(Config);
    Config.hwndParent=Win->Win;
    Config.hInstance=W32_Instance();
    Config.dwFlags=TDF_ENABLE_HYPERLINKS|TDF_ALLOW_DIALOG_CANCELLATION|
            TDF_POSITION_RELATIVE_TO_WINDOW;
    Config.dwCommonButtons=TDCBF_OK_BUTTON;
    Config.pszWindowTitle=L"About Weld";
    Config.pszMainIcon=MAKEINTRESOURCEW(IDI_WELD);
    Config.pszMainInstruction=Heading.c_str();
    Config.pszContent=Body.c_str();
    Config.pfCallback=AboutCallback;
    Config.cxWidth=ABOUT_WIDTH;
    TaskDialogIndirect(&Config,NULL,NULL,NULL);
}
