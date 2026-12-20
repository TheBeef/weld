/*******************************************************************************
 * FILENAME:
 *    Settings.h
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the program settings (the user preferences).  They are
 *    stored in a simple text file in the user's config directory.
 *
 * COPYRIGHT:
 *    Copyright 2026 by Paul Hutchinson
 *    Default values taken from Meld's org.gnome.Meld.gschema.xml.
 *
 *    This program is free software; you can redistribute it and/or modify
 *    it under the terms of the GNU General Public License as published by
 *    the Free Software Foundation; either version 2 of the License, or (at
 *    your option) any later version.
 *
 ******************************************************************************/
#ifndef __SETTINGS_H_
#define __SETTINGS_H_

/***  HEADER FILES TO INCLUDE          ***/
#include "Filters/Filters.h"
#include <string>
#include <vector>

/***  DEFINES                          ***/
/* What kind of settings changed (bits, see SettingsDifferences()).  Each
   tab only redoes the work the change needs. */
#define SETTINGS_CHANGED_DISPLAY        0x0001  // How things look
#define SETTINGS_CHANGED_FILE_COMPARE   0x0002  // How contents compare
#define SETTINGS_CHANGED_TEXT_FILTERS   0x0004  // The text filters
#define SETTINGS_CHANGED_FOLDER_COMPARE 0x0008  // How folders are scanned
#define SETTINGS_CHANGED_VC             0x0010  // The version control view
#define SETTINGS_CHANGED_ALL            0x001F

/***  MACROS                           ***/

/***  TYPE DEFINITIONS                 ***/
typedef enum
{
    e_MergeOrder_RemoteMergeLocal=0,
    e_MergeOrder_LocalMergeRemote,
    e_MergeOrderMAX
} e_MergeOrderType;

/* When to check the web site for a new version of Weld */
typedef enum
{
    e_NewVersionCheck_Manual=0,
    e_NewVersionCheck_OnStartup,
    e_NewVersionCheck_Day,
    e_NewVersionCheck_Month,
    e_NewVersionCheck_Year,
    e_NewVersionCheckMAX        // Not set (we haven't asked the user yet)
} e_NewVersionCheckType;

struct Settings
{
    /* Window */
    int WindowWidth;
    int WindowHeight;
    bool WindowMaximized;

    /* Editor */
    int IndentWidth;
    bool InsertSpacesInsteadOfTabs;
    bool ShowLineNumbers;
    bool ShowWhitespace;
    bool HighlightCurrentLine;
    bool WrapLines;
    bool UseSystemFont;
    std::string CustomFont;     // "Family, Size"
    bool ShowOverviewMap;
    bool UseSystemEditor;
    std::string CustomEditorCommand;

    /* Comparison */
    bool IgnoreBlankLines;
    std::vector<std::string> DetectEncodings;

    /* Folder comparisons */
    bool FolderShowSize;
    bool FolderShowModTime;
    bool FolderShowPermissions;
    bool FolderIgnoreSymlinks;
    bool FolderShallowComparison;
    int FolderTimeResolution;   // Nano seconds (-1 = ignore timestamps)
    bool FolderFilterText;
    bool FolderShowSame;
    bool FolderShowNew;         // Master switch for the 3 below
    bool FolderShowNewLeft;
    bool FolderShowNewMiddle;   // Only used when comparing 3 folders
    bool FolderShowNewRight;
    bool FolderShowModified;
    bool FolderIgnoreCase;
    bool FolderNormalizeEncoding;

    /* Version control */
    bool VCConsoleVisible;
    bool VCLeftIsLocal;
    e_MergeOrderType VCMergeFileOrder;
    bool VCShowCommitMargin;
    int VCCommitMargin;
    bool VCBreakCommitMessage;
    bool VCShowFlatten;
    bool VCShowModified;
    bool VCShowNormal;
    bool VCShowUnversioned;
    bool VCShowIgnored;

    /* Filters */
    std::vector<FilterDef> FilenameFilters;
    std::vector<FilterDef> TextFilters;

    /* New version check */
    e_NewVersionCheckType NewVersionCheck;
};

/***  CLASS DEFINITIONS                ***/

/***  GLOBAL VARIABLE DEFINITIONS      ***/
extern struct Settings g_Settings;

/***  EXTERNAL FUNCTION PROTOTYPES     ***/
void SetDefaultSettings(struct Settings &S);
bool LoadSettings(void);
bool SaveSettings(void);
unsigned int SettingsDifferences(const struct Settings &Old,
        const struct Settings &New);
void SplitFontSetting(const std::string &Font,std::string &Family,int &Size);
std::string SettingsEscape(const std::string &Str);
std::string SettingsUnescape(const std::string &Str);

#endif   /* end of "#ifndef __SETTINGS_H_" */
