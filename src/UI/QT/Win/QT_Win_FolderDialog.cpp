/*******************************************************************************
 * FILENAME:
 *    QT_Win_FolderDialog.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Windows version of the "Select Folder" dialog.
 *
 *    Qt's QFileDialog::getExistingDirectory() uses the Windows folder
 *    dialog with FOS_FORCEFILESYSTEM set, which hides places that aren't
 *    file system folders, like the "Linux" (WSL) entry in the side bar.
 *    Here we use the same Windows dialog without that flag, and then check
 *    that what the user picked has a real path (\\wsl.localhost\... does).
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
#include "UI/QT/QT_FolderDialog.h"
#include <QDir>
#include <QFileDialog>
#include <QMessageBox>
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <shobjidl.h>

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/
static void SetStartFolder(IFileOpenDialog *Dlg,const QString &StartDir);

/*** VARIABLE DEFINITIONS     ***/

/*******************************************************************************
 * NAME:
 *    QTGetFolder
 *
 * SYNOPSIS:
 *    QString QTGetFolder(QWidget *Parent,const QString &Title,
 *            const QString &StartDir);
 *
 * PARAMETERS:
 *    Parent [I] -- The window to put the dialog over
 *    Title [I] -- The title for the dialog
 *    StartDir [I] -- The folder to start in ("" for the default)
 *
 * FUNCTION:
 *    Asks the user to pick a folder using the Windows folder dialog.  If
 *    the user picks something that isn't a folder on a disk or network
 *    share (like "This PC") they are told and the dialog is shown again.
 *
 *    If the Windows dialog can't be made, Qt's dialog is used instead.
 *
 * RETURNS:
 *    The folder (with '/' separators) or "" if the user cancelled.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
QString QTGetFolder(QWidget *Parent,const QString &Title,
        const QString &StartDir)
{
    IFileOpenDialog *Dlg;
    IShellItem *Item;
    FILEOPENDIALOGOPTIONS Opts;
    wchar_t *Path;
    HWND Owner;
    HRESULT hr;
    bool UninitCOM;
    QString Ret;

    /* Qt has normally done this already (S_FALSE), but this keeps the
       count right either way */
    hr=CoInitializeEx(NULL,COINIT_APARTMENTTHREADED|COINIT_DISABLE_OLE1DDE);
    UninitCOM=SUCCEEDED(hr);

    Dlg=NULL;
    hr=CoCreateInstance(CLSID_FileOpenDialog,NULL,CLSCTX_INPROC_SERVER,
            IID_IFileOpenDialog,(void **)&Dlg);
    if(FAILED(hr) || Dlg==NULL)
    {
        if(UninitCOM)
            CoUninitialize();
        return QFileDialog::getExistingDirectory(Parent,Title,StartDir);
    }

    Opts=0;
    Dlg->GetOptions(&Opts);
    Opts|=FOS_PICKFOLDERS|FOS_PATHMUSTEXIST|FOS_FILEMUSTEXIST|
            FOS_NOCHANGEDIR;
    Opts&=~FOS_FORCEFILESYSTEM;
    Dlg->SetOptions(Opts);
    Dlg->SetTitle(reinterpret_cast<LPCWSTR>(Title.utf16()));
    SetStartFolder(Dlg,StartDir);

    Owner=NULL;
    if(Parent!=NULL)
        Owner=(HWND)Parent->window()->winId();

    for(;;)
    {
        /* Show() fails with ERROR_CANCELLED if the user cancels */
        if(FAILED(Dlg->Show(Owner)))
            break;

        Item=NULL;
        if(FAILED(Dlg->GetResult(&Item)) || Item==NULL)
            break;
        Path=NULL;
        hr=Item->GetDisplayName(SIGDN_FILESYSPATH,&Path);
        Item->Release();
        if(SUCCEEDED(hr) && Path!=NULL)
        {
            Ret=QDir::fromNativeSeparators(QString::fromWCharArray(Path));
            CoTaskMemFree(Path);
            break;
        }

        QMessageBox::warning(Parent,Title,"That isn't a folder on a disk "
                "or network share.\n\nPlease pick a folder inside it (for "
                "WSL open \"Linux\" and pick a folder in your "
                "distribution).");
    }

    Dlg->Release();
    if(UninitCOM)
        CoUninitialize();
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    SetStartFolder
 *
 * SYNOPSIS:
 *    static void SetStartFolder(IFileOpenDialog *Dlg,const QString &StartDir);
 *
 * PARAMETERS:
 *    Dlg [I] -- The dialog to set the folder on
 *    StartDir [I] -- The folder to start in ("" to leave the default)
 *
 * FUNCTION:
 *    Sets the folder the dialog opens in.  If the folder doesn't exist
 *    the dialog's default is used.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static void SetStartFolder(IFileOpenDialog *Dlg,const QString &StartDir)
{
    IShellItem *Folder;
    QString Native;

    if(StartDir.isEmpty())
        return;
    Native=QDir::toNativeSeparators(StartDir);
    Folder=NULL;
    if(SUCCEEDED(SHCreateItemFromParsingName(
            reinterpret_cast<LPCWSTR>(Native.utf16()),NULL,IID_IShellItem,
            (void **)&Folder)) && Folder!=NULL)
    {
        Dlg->SetFolder(Folder);
        Folder->Release();
    }
}
