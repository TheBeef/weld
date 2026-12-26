/*******************************************************************************
 * FILENAME:
 *    QT_System.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Qt version of the general GUI services API
 *    (UISystem.h): message boxes, input requests, file requesters, timers,
 *    the clipboard and opening files with other programs.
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
#include "UI/QT/QT_FolderDialog.h"
#include <QApplication>
#include <QClipboard>
#include <QDesktopServices>
#include <QFileDialog>
#include <QInputDialog>
#include <QMessageBox>
#include <QSysInfo>
#include <QTimer>
#include <QUrl>

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/
struct UITimer
{
    QTimer *Timer;
    t_UITimerCallback Callback;
    uintptr_t UserData;
};

/*** FUNCTION PROTOTYPES      ***/
static QWidget *ParentWidget(void);
static QString ConvertFilters(const char *Filters);

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    ParentWidget
 *
 * SYNOPSIS:
 *    static QWidget *ParentWidget(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets the window to use as the parent for dialogs.
 *
 * RETURNS:
 *    The active window (may be nullptr).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static QWidget *ParentWidget(void)
{
    return QApplication::activeWindow();
}

/*******************************************************************************
 * NAME:
 *    UIMsgBox
 *
 * SYNOPSIS:
 *    void UIMsgBox(e_UIMsgBoxType Type,const char *Title,const char *Msg);
 *
 * PARAMETERS:
 *    Type [I] -- The type of message (picks the icon)
 *    Title [I] -- The title of the message box
 *    Msg [I] -- The message
 *
 * FUNCTION:
 *    Shows a message box with an OK button.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    UIAskYesNo()
 ******************************************************************************/
void UIMsgBox(e_UIMsgBoxType Type,const char *Title,const char *Msg)
{
    switch(Type)
    {
        case e_UIMsgBox_Warning:
            QMessageBox::warning(ParentWidget(),QString::fromUtf8(Title),
                    QString::fromUtf8(Msg));
        break;
        case e_UIMsgBox_Error:
            QMessageBox::critical(ParentWidget(),QString::fromUtf8(Title),
                    QString::fromUtf8(Msg));
        break;
        case e_UIMsgBox_Info:
        case e_UIMsgBoxMAX:
        default:
            QMessageBox::information(ParentWidget(),QString::fromUtf8(Title),
                    QString::fromUtf8(Msg));
        break;
    }
}

/*******************************************************************************
 * NAME:
 *    UIAskYesNo
 *
 * SYNOPSIS:
 *    bool UIAskYesNo(const char *Title,const char *Msg);
 *
 * PARAMETERS:
 *    Title [I] -- The title of the message box
 *    Msg [I] -- The question
 *
 * FUNCTION:
 *    Asks a yes / no question.
 *
 * RETURNS:
 *    true -- The user picked Yes
 *    false -- The user picked No
 *
 * SEE ALSO:
 *    UIMsgBox()
 ******************************************************************************/
bool UIAskYesNo(const char *Title,const char *Msg)
{
    return QMessageBox::question(ParentWidget(),QString::fromUtf8(Title),
            QString::fromUtf8(Msg),QMessageBox::Yes|QMessageBox::No)==
            QMessageBox::Yes;
}

/*******************************************************************************
 * NAME:
 *    UIAskSaveDiscardCancel
 *
 * SYNOPSIS:
 *    e_UISaveChoiceType UIAskSaveDiscardCancel(const char *Title,
 *          const char *Msg);
 *
 * PARAMETERS:
 *    Title [I] -- The title of the message box
 *    Msg [I] -- The question
 *
 * FUNCTION:
 *    Asks if changes should be saved.
 *
 * RETURNS:
 *    The user's choice.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
e_UISaveChoiceType UIAskSaveDiscardCancel(const char *Title,const char *Msg)
{
    QMessageBox::StandardButton Res;

    Res=QMessageBox::warning(ParentWidget(),QString::fromUtf8(Title),
            QString::fromUtf8(Msg),QMessageBox::Save|QMessageBox::Discard|
            QMessageBox::Cancel,QMessageBox::Save);
    if(Res==QMessageBox::Save)
        return e_UISaveChoice_Save;
    if(Res==QMessageBox::Discard)
        return e_UISaveChoice_Discard;
    return e_UISaveChoice_Cancel;
}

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
 *    Asks the user for a string / number.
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
    QString Res;
    bool OK;

    Res=QInputDialog::getText(ParentWidget(),QString::fromUtf8(Title),
            QString::fromUtf8(Label),QLineEdit::Normal,
            QString::fromStdString(Value),&OK);
    if(!OK)
        return false;
    Value=Res.toStdString();
    return true;
}

bool UIAskInt(const char *Title,const char *Label,int Min,int Max,int &Value)
{
    int Res;
    bool OK;

    Res=QInputDialog::getInt(ParentWidget(),QString::fromUtf8(Title),
            QString::fromUtf8(Label),Value,Min,Max,1,&OK);
    if(!OK)
        return false;
    Value=Res;
    return true;
}

/*******************************************************************************
 * NAME:
 *    ConvertFilters
 *
 * SYNOPSIS:
 *    static QString ConvertFilters(const char *Filters);
 *
 * PARAMETERS:
 *    Filters [I] -- The filters in our format (see UISaveFileReq()).  NULL for
 *                   none.
 *
 * FUNCTION:
 *    Converts a list of file filters into the format Qt uses.
 *
 * RETURNS:
 *    The Qt filters.
 *
 * SEE ALSO:
 *    UISaveFileReq()
 ******************************************************************************/
static QString ConvertFilters(const char *Filters)
{
    QStringList Lines;
    QStringList Ret;
    int r;

    if(Filters==NULL)
        return "";
    Lines=QString::fromUtf8(Filters).split('\n',Qt::SkipEmptyParts);
    for(r=0;r<Lines.size();r++)
    {
        Ret.append(Lines[r].section('|',0,0)+" ("+
                Lines[r].section('|',1).replace(';',' ')+")");
    }
    return Ret.join(";;");
}

/*******************************************************************************
 * NAME:
 *    UIOpenFileReq
 *
 * SYNOPSIS:
 *    bool UIOpenFileReq(const char *Title,std::string &Path,
 *          const char *Filters);
 *    bool UISaveFileReq(const char *Title,std::string &Path,
 *          const char *Filters);
 *    bool UIOpenDirReq(const char *Title,std::string &Path);
 *
 * PARAMETERS:
 *    Title [I] -- The dialog title
 *    Path [I/O] -- The starting / picked path
 *    Filters [I] -- The types of files to show (NULL for all files).  This
 *                   is a list of DisplayName|Pattern\n.  For example:
 *                       Patch files|*.patch;*.diff\n
 *                       All files|*\n
 *
 * FUNCTION:
 *    File requesters.
 *
 * RETURNS:
 *    true -- The user picked a path
 *    false -- The user cancelled
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool UIOpenFileReq(const char *Title,std::string &Path,const char *Filters)
{
    QString Res;

    Res=QFileDialog::getOpenFileName(ParentWidget(),QString::fromUtf8(Title),
            QString::fromStdString(Path),ConvertFilters(Filters));
    if(Res.isEmpty())
        return false;
    Path=Res.toStdString();
    return true;
}

bool UISaveFileReq(const char *Title,std::string &Path,const char *Filters)
{
    QString Res;

    Res=QFileDialog::getSaveFileName(ParentWidget(),QString::fromUtf8(Title),
            QString::fromStdString(Path),ConvertFilters(Filters));
    if(Res.isEmpty())
        return false;
    Path=Res.toStdString();
    return true;
}

bool UIOpenDirReq(const char *Title,std::string &Path)
{
    QString Res;

    Res=QTGetFolder(ParentWidget(),QString::fromUtf8(Title),
            QString::fromStdString(Path));
    if(Res.isEmpty())
        return false;
    Path=Res.toStdString();
    return true;
}

/*******************************************************************************
 * NAME:
 *    UIAllocTimer
 *
 * SYNOPSIS:
 *    t_UITimer *UIAllocTimer(t_UITimerCallback Callback,uintptr_t UserData);
 *    void UIFreeTimer(t_UITimer *Timer);
 *    void UITimerStart(t_UITimer *Timer,int Milliseconds,bool Repeat);
 *    void UITimerStop(t_UITimer *Timer);
 *
 * PARAMETERS:
 *    Callback [I] -- Called when the timer goes off
 *    UserData [I] -- Passed to the callback
 *    Timer [I] -- The timer
 *    Milliseconds [I] -- How long until the timer goes off (0 = as soon as
 *                        the GUI is idle)
 *    Repeat [I] -- Keep going off until stopped
 *
 * FUNCTION:
 *    Timer functions.
 *
 * RETURNS:
 *    The new timer (UIAllocTimer()).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
t_UITimer *UIAllocTimer(t_UITimerCallback Callback,uintptr_t UserData)
{
    struct UITimer *T;

    T=new struct UITimer;
    T->Timer=new QTimer;
    T->Callback=Callback;
    T->UserData=UserData;
    QObject::connect(T->Timer,&QTimer::timeout,[T]()
    {
        T->Callback(T->UserData);
    });
    return T;
}

void UIFreeTimer(t_UITimer *Timer)
{
    /* Let Qt free it later because we may be in the timer's callback */
    Timer->Timer->stop();
    Timer->Timer->deleteLater();
    delete Timer;
}

void UITimerStart(t_UITimer *Timer,int Milliseconds,bool Repeat)
{
    Timer->Timer->setSingleShot(!Repeat);
    Timer->Timer->start(Milliseconds);
}

void UITimerStop(t_UITimer *Timer)
{
    Timer->Timer->stop();
}

/*******************************************************************************
 * NAME:
 *    UICopyToClipboard
 *
 * SYNOPSIS:
 *    void UICopyToClipboard(const std::string &Text);
 *
 * PARAMETERS:
 *    Text [I] -- The text to copy
 *
 * FUNCTION:
 *    Puts text on the clipboard.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UICopyToClipboard(const std::string &Text)
{
    QApplication::clipboard()->setText(QString::fromStdString(Text));
}

/*******************************************************************************
 * NAME:
 *    UIOpenExternal
 *
 * SYNOPSIS:
 *    bool UIOpenExternal(const std::string &Path);
 *
 * PARAMETERS:
 *    Path [I] -- The file / folder / URL to open
 *
 * FUNCTION:
 *    Opens something with the desktop's default program.
 *
 * RETURNS:
 *    true -- It was opened
 *    false -- There was an error
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool UIOpenExternal(const std::string &Path)
{
    QString Str;

    Str=QString::fromStdString(Path);
    if(Str.contains("://"))
        return QDesktopServices::openUrl(QUrl(Str));
    return QDesktopServices::openUrl(QUrl::fromLocalFile(Str));
}

/*******************************************************************************
 * NAME:
 *    UITextContains
 *
 * SYNOPSIS:
 *    bool UITextContains(const std::string &Text,const std::string &Find);
 *
 * PARAMETERS:
 *    Text [I] -- The text to look in
 *    Find [I] -- The text to look for
 *
 * FUNCTION:
 *    Checks if some text contains other text, ignoring case.
 *
 * RETURNS:
 *    true -- It does
 *    false -- It does not
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool UITextContains(const std::string &Text,const std::string &Find)
{
    return QString::fromStdString(Text).contains(
            QString::fromStdString(Find),Qt::CaseInsensitive);
}

/*******************************************************************************
 * NAME:
 *    UIBeep
 *
 * SYNOPSIS:
 *    void UIBeep(void);
 *    void UIQuitApplication(void);
 *    std::string UIGetVersionString(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Misc functions: beep, quit the GUI main loop, and get the GUI
 *    framework's version.
 *
 * RETURNS:
 *    The version (UIGetVersionString()).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIBeep(void)
{
    QApplication::beep();
}

void UIQuitApplication(void)
{
    QApplication::quit();
}

std::string UIGetVersionString(void)
{
    return std::string("Qt ")+qVersion();
}

/*******************************************************************************
 * NAME:
 *    UIGetOSInfo
 *
 * SYNOPSIS:
 *    e_UIOSType UIGetOSInfo(std::string &Name,std::string &Version);
 *
 * PARAMETERS:
 *    Name [O] -- The name of the OS or distro ("ubuntu", "windows")
 *    Version [O] -- The version of the OS ("24.04", "11")
 *
 * FUNCTION:
 *    Gets what OS the program is running on.
 *
 * RETURNS:
 *    The type of OS.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
e_UIOSType UIGetOSInfo(std::string &Name,std::string &Version)
{
    QString Kernel;

    Name=QSysInfo::productType().toStdString();
    Version=QSysInfo::productVersion().toStdString();

    Kernel=QSysInfo::kernelType();
    if(Kernel=="winnt")
        return e_UIOS_Windows;
    if(Kernel=="darwin")
        return e_UIOS_MacOS;
    return e_UIOS_Linux;
}
