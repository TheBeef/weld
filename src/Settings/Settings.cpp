/*******************************************************************************
 * FILENAME:
 *    Settings.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file loads and saves the program settings.  The settings file is
 *    a text file with one "Key=Value" per line.  List settings (like the
 *    filters) repeat the key once per entry.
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

/*** HEADER FILES TO INCLUDE  ***/
#include "Settings/Settings.h"
#include "OS/OSFile.h"
#include <sstream>
#include <stdlib.h>

/*** DEFINES                  ***/
#define SETTINGS_FILENAME           "weld.conf"

#define KEY_FILENAME_FILTER         "FilenameFilter"
#define KEY_TEXT_FILTER             "TextFilter"
#define KEY_DETECT_ENCODING         "DetectEncoding"
#define KEY_NEW_VERSION_CHECK       "NewVersionCheck"

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/
typedef enum
{
    e_SettingKind_Bool=0,
    e_SettingKind_Int,
    e_SettingKind_String,
    e_SettingKindMAX
} e_SettingKindType;

struct SettingEntry
{
    const char *Key;
    e_SettingKindType Kind;
    bool Settings::*BoolPtr;
    int Settings::*IntPtr;
    std::string Settings::*StrPtr;
};

/*** FUNCTION PROTOTYPES      ***/
static bool FiltersEqual(const std::vector<FilterDef> &A,
        const std::vector<FilterDef> &B);
static std::string GetSettingsFilename(void);
static std::string FilterToString(const FilterDef &Filter);
static bool FilterFromString(const std::string &Str,FilterDef &Filter);
static void AddFilter(std::vector<FilterDef> &List,const char *Label,
        bool Active,const char *Pattern);
static e_NewVersionCheckType NewVersionCheckFromString(
        const std::string &Str);

/*** VARIABLE DEFINITIONS     ***/
struct Settings g_Settings;

#define BOOL_SETTING(name)  {#name,e_SettingKind_Bool,&Settings::name,NULL,NULL}
#define INT_SETTING(name)   {#name,e_SettingKind_Int,NULL,&Settings::name,NULL}
#define STR_SETTING(name)   {#name,e_SettingKind_String,NULL,NULL,&Settings::name}

static const struct SettingEntry m_SettingsTable[]=
{
    INT_SETTING(WindowWidth),
    INT_SETTING(WindowHeight),
    BOOL_SETTING(WindowMaximized),
    INT_SETTING(IndentWidth),
    BOOL_SETTING(InsertSpacesInsteadOfTabs),
    BOOL_SETTING(ShowLineNumbers),
    BOOL_SETTING(ShowWhitespace),
    BOOL_SETTING(HighlightCurrentLine),
    BOOL_SETTING(WrapLines),
    BOOL_SETTING(UseSystemFont),
    STR_SETTING(CustomFont),
    BOOL_SETTING(ShowOverviewMap),
    BOOL_SETTING(UseSystemEditor),
    STR_SETTING(CustomEditorCommand),
    BOOL_SETTING(IgnoreBlankLines),
    BOOL_SETTING(FolderShowSize),
    BOOL_SETTING(FolderShowModTime),
    BOOL_SETTING(FolderShowPermissions),
    BOOL_SETTING(FolderIgnoreSymlinks),
    BOOL_SETTING(FolderShallowComparison),
    INT_SETTING(FolderTimeResolution),
    BOOL_SETTING(FolderFilterText),
    BOOL_SETTING(FolderShowSame),
    BOOL_SETTING(FolderShowNew),
    BOOL_SETTING(FolderShowNewLeft),
    BOOL_SETTING(FolderShowNewMiddle),
    BOOL_SETTING(FolderShowNewRight),
    BOOL_SETTING(FolderShowModified),
    BOOL_SETTING(FolderIgnoreCase),
    BOOL_SETTING(FolderNormalizeEncoding),
    BOOL_SETTING(VCConsoleVisible),
    BOOL_SETTING(VCLeftIsLocal),
    BOOL_SETTING(VCShowCommitMargin),
    INT_SETTING(VCCommitMargin),
    BOOL_SETTING(VCBreakCommitMessage),
    BOOL_SETTING(VCShowFlatten),
    BOOL_SETTING(VCShowModified),
    BOOL_SETTING(VCShowNormal),
    BOOL_SETTING(VCShowUnversioned),
    BOOL_SETTING(VCShowIgnored),
};

/* How NewVersionCheck is stored in the settings file.  Must be in the same
   order as e_NewVersionCheckType. */
static const char *m_NewVersionCheckNames[e_NewVersionCheckMAX]=
{
    "Manual",
    "OnStartup",
    "Day",
    "Month",
    "Year",
};

/*******************************************************************************
 * NAME:
 *    SetDefaultSettings
 *
 * SYNOPSIS:
 *    void SetDefaultSettings(struct Settings &S);
 *
 * PARAMETERS:
 *    S [O] -- The settings to fill in
 *
 * FUNCTION:
 *    Sets all the settings to their default values.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    LoadSettings()
 ******************************************************************************/
void SetDefaultSettings(struct Settings &S)
{
    S.WindowWidth=-1;
    S.WindowHeight=-1;
    S.WindowMaximized=false;

    S.IndentWidth=8;
    S.InsertSpacesInsteadOfTabs=false;
    S.ShowLineNumbers=true;
    S.ShowWhitespace=false;
    S.HighlightCurrentLine=false;
    S.WrapLines=false;
    S.UseSystemFont=true;
    S.CustomFont="Monospace, 10";
    S.ShowOverviewMap=true;
    S.UseSystemEditor=true;
    S.CustomEditorCommand="";

    S.IgnoreBlankLines=false;
    S.DetectEncodings.clear();

    S.FolderShowSize=true;
    S.FolderShowModTime=true;
    S.FolderShowPermissions=false;
    S.FolderIgnoreSymlinks=false;
    S.FolderShallowComparison=false;
    S.FolderTimeResolution=100;
    S.FolderFilterText=true;
    S.FolderShowSame=true;
    S.FolderShowNew=true;
    S.FolderShowNewLeft=true;
    S.FolderShowNewMiddle=true;
    S.FolderShowNewRight=true;
    S.FolderShowModified=true;
    S.FolderIgnoreCase=false;
    S.FolderNormalizeEncoding=false;

    S.VCConsoleVisible=false;
    S.VCLeftIsLocal=false;
    S.VCMergeFileOrder=e_MergeOrder_RemoteMergeLocal;
    S.VCShowCommitMargin=true;
    S.VCCommitMargin=72;
    S.VCBreakCommitMessage=false;
    S.VCShowFlatten=true;
    S.VCShowModified=true;
    S.VCShowNormal=false;
    S.VCShowUnversioned=false;
    S.VCShowIgnored=false;

    S.FilenameFilters.clear();
    AddFilter(S.FilenameFilters,"Backups",true,
            "#*# .#* ~* *~ *.{orig,bak,swp}");
    AddFilter(S.FilenameFilters,"OS-Specific Metadata",true,
            ".DS_Store ._* .Spotlight-V100 .Trashes Thumbs.db Desktop.ini");
    AddFilter(S.FilenameFilters,"Version Control",true,
            "_MTN .bzr .svn .svn .hg .fslckout _FOSSIL_ .fos CVS _darcs "
            ".git .svn .osc");
    AddFilter(S.FilenameFilters,"Binaries",true,
            "*.{pyc,a,obj,o,so,la,lib,dll,exe}");
    AddFilter(S.FilenameFilters,"Media",false,
            "*.{jxl,jpg,jpeg,gif,png,avif,webp,heif,heic,bmp,tif,tiff,raw,"
            "dng,cr2,wav,wave,mp3,ogg,oga,vorbis,spx,opus,flac,ac3,aac,aif,"
            "aiff,aifc,alac,m4a,3gp,wma,aup,aup3,avi,mov,mpg,mpeg,mp4,m4v,"
            "webm,ogv,flv,xcf,xpm,ora,kra,psd,psp}");

    S.TextFilters.clear();
    AddFilter(S.TextFilters,"CVS/SVN Keywords",false,
            "\\$\\w+(:[^\\n$]+)?\\$");
    AddFilter(S.TextFilters,"C++ Comment",false,"//.*");
    AddFilter(S.TextFilters,"C Comment",false,"/\\*.*?\\*/");
    AddFilter(S.TextFilters,"All Whitespace",false,"[ \\t\\r\\f\\v]*");
    AddFilter(S.TextFilters,"Leading Whitespace",false,"^[ \\t\\r\\f\\v]*");
    AddFilter(S.TextFilters,"Trailing Whitespace",false,"[ \\t\\r\\f\\v]*$");
    AddFilter(S.TextFilters,"Script Comment",false,"#.*");

    S.NewVersionCheck=e_NewVersionCheckMAX;
}

/*******************************************************************************
 * NAME:
 *    LoadSettings
 *
 * SYNOPSIS:
 *    bool LoadSettings(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Sets the defaults and then loads the user's settings file into
 *    g_Settings.  Unknown keys are ignored.
 *
 * RETURNS:
 *    true -- The settings file was loaded
 *    false -- There was no settings file (the defaults are used)
 *
 * SEE ALSO:
 *    SaveSettings()
 ******************************************************************************/
bool LoadSettings(void)
{
    std::string Data;
    std::string Line;
    std::string Key;
    std::string Value;
    FilterDef Filter;
    bool SeenFilenameFilter;
    bool SeenTextFilter;
    size_t Eq;
    unsigned int r;
    const struct SettingEntry *E;

    SetDefaultSettings(g_Settings);
    if(!OS_ReadWholeFile(GetSettingsFilename(),Data))
        return false;

    SeenFilenameFilter=false;
    SeenTextFilter=false;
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

        if(Key==KEY_FILENAME_FILTER || Key==KEY_TEXT_FILTER)
        {
            if(!FilterFromString(Value,Filter))
                continue;
            if(Key==KEY_FILENAME_FILTER)
            {
                if(!SeenFilenameFilter)
                    g_Settings.FilenameFilters.clear();
                SeenFilenameFilter=true;
                g_Settings.FilenameFilters.push_back(Filter);
            }
            else
            {
                if(!SeenTextFilter)
                    g_Settings.TextFilters.clear();
                SeenTextFilter=true;
                g_Settings.TextFilters.push_back(Filter);
            }
            continue;
        }
        if(Key==KEY_DETECT_ENCODING)
        {
            g_Settings.DetectEncodings.push_back(Value);
            continue;
        }
        if(Key=="VCMergeFileOrder")
        {
            g_Settings.VCMergeFileOrder=(Value=="local-merge-remote")?
                    e_MergeOrder_LocalMergeRemote:
                    e_MergeOrder_RemoteMergeLocal;
            continue;
        }
        if(Key==KEY_NEW_VERSION_CHECK)
        {
            g_Settings.NewVersionCheck=NewVersionCheckFromString(Value);
            continue;
        }

        for(r=0;r<sizeof(m_SettingsTable)/sizeof(m_SettingsTable[0]);r++)
        {
            E=&m_SettingsTable[r];
            if(Key!=E->Key)
                continue;
            switch(E->Kind)
            {
                case e_SettingKind_Bool:
                    g_Settings.*(E->BoolPtr)=(Value=="1" || Value=="true");
                break;
                case e_SettingKind_Int:
                    g_Settings.*(E->IntPtr)=atoi(Value.c_str());
                break;
                case e_SettingKind_String:
                    g_Settings.*(E->StrPtr)=Value;
                break;
                case e_SettingKindMAX:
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
 *    SaveSettings
 *
 * SYNOPSIS:
 *    bool SaveSettings(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Saves g_Settings to the user's settings file.
 *
 * RETURNS:
 *    true -- The settings were saved
 *    false -- There was an error writing the file
 *
 * SEE ALSO:
 *    LoadSettings()
 ******************************************************************************/
bool SaveSettings(void)
{
    std::ostringstream Out;
    unsigned int r;
    const struct SettingEntry *E;

    Out<<"# Weld settings\n";
    for(r=0;r<sizeof(m_SettingsTable)/sizeof(m_SettingsTable[0]);r++)
    {
        E=&m_SettingsTable[r];
        Out<<E->Key<<"=";
        switch(E->Kind)
        {
            case e_SettingKind_Bool:
                Out<<(g_Settings.*(E->BoolPtr)?"1":"0");
            break;
            case e_SettingKind_Int:
                Out<<g_Settings.*(E->IntPtr);
            break;
            case e_SettingKind_String:
                Out<<SettingsEscape(g_Settings.*(E->StrPtr));
            break;
            case e_SettingKindMAX:
            default:
            break;
        }
        Out<<"\n";
    }
    Out<<"VCMergeFileOrder="<<
            (g_Settings.VCMergeFileOrder==e_MergeOrder_LocalMergeRemote?
            "local-merge-remote":"remote-merge-local")<<"\n";
    if(g_Settings.NewVersionCheck<e_NewVersionCheckMAX)
    {
        Out<<KEY_NEW_VERSION_CHECK<<"="<<
                m_NewVersionCheckNames[g_Settings.NewVersionCheck]<<"\n";
    }
    for(r=0;r<g_Settings.DetectEncodings.size();r++)
    {
        Out<<KEY_DETECT_ENCODING<<"="<<
                SettingsEscape(g_Settings.DetectEncodings[r])<<"\n";
    }
    for(r=0;r<g_Settings.FilenameFilters.size();r++)
    {
        Out<<KEY_FILENAME_FILTER<<"="<<
                SettingsEscape(FilterToString(g_Settings.FilenameFilters[r]))<<
                "\n";
    }
    for(r=0;r<g_Settings.TextFilters.size();r++)
    {
        Out<<KEY_TEXT_FILTER<<"="<<
                SettingsEscape(FilterToString(g_Settings.TextFilters[r]))<<
                "\n";
    }

    return OS_WriteWholeFile(GetSettingsFilename(),Out.str());
}

/*******************************************************************************
 * NAME:
 *    GetSettingsFilename
 *
 * SYNOPSIS:
 *    static std::string GetSettingsFilename(void);
 *
 * PARAMETERS:
 *    NONE
 *
 * FUNCTION:
 *    Gets the full path to the settings file.
 *
 * RETURNS:
 *    The path to the settings file.
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static std::string GetSettingsFilename(void)
{
    return OS_GetConfigDir()+OS_PathSep()+SETTINGS_FILENAME;
}

/*******************************************************************************
 * NAME:
 *    SettingsEscape
 *
 * SYNOPSIS:
 *    std::string SettingsEscape(const std::string &Str);
 *
 * PARAMETERS:
 *    Str [I] -- The string to escape
 *
 * FUNCTION:
 *    Escapes \, newline, CR and tab so the string can be stored on one
 *    line.
 *
 * RETURNS:
 *    The escaped string.
 *
 * SEE ALSO:
 *    SettingsUnescape()
 ******************************************************************************/
std::string SettingsEscape(const std::string &Str)
{
    std::string Ret;
    unsigned int r;

    for(r=0;r<Str.size();r++)
    {
        switch(Str[r])
        {
            case '\\':
                Ret+="\\\\";
            break;
            case '\n':
                Ret+="\\n";
            break;
            case '\r':
                Ret+="\\r";
            break;
            case '\t':
                Ret+="\\t";
            break;
            default:
                Ret+=Str[r];
            break;
        }
    }
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    SettingsUnescape
 *
 * SYNOPSIS:
 *    std::string SettingsUnescape(const std::string &Str);
 *
 * PARAMETERS:
 *    Str [I] -- The string to unescape
 *
 * FUNCTION:
 *    Undoes SettingsEscape().
 *
 * RETURNS:
 *    The unescaped string.
 *
 * SEE ALSO:
 *    SettingsEscape()
 ******************************************************************************/
std::string SettingsUnescape(const std::string &Str)
{
    std::string Ret;
    unsigned int r;

    for(r=0;r<Str.size();r++)
    {
        if(Str[r]!='\\' || r+1>=Str.size())
        {
            Ret+=Str[r];
            continue;
        }
        r++;
        switch(Str[r])
        {
            case 'n':
                Ret+='\n';
            break;
            case 'r':
                Ret+='\r';
            break;
            case 't':
                Ret+='\t';
            break;
            default:
                Ret+=Str[r];
            break;
        }
    }
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    FilterToString
 *
 * SYNOPSIS:
 *    static std::string FilterToString(const FilterDef &Filter);
 *
 * PARAMETERS:
 *    Filter [I] -- The filter to convert
 *
 * FUNCTION:
 *    Converts a filter into "Active<TAB>Label<TAB>Pattern".
 *
 * RETURNS:
 *    The filter as a string.
 *
 * SEE ALSO:
 *    FilterFromString()
 ******************************************************************************/
static std::string FilterToString(const FilterDef &Filter)
{
    return std::string(Filter.Active?"1":"0")+"\t"+Filter.Label+"\t"+
            Filter.Pattern;
}

/*******************************************************************************
 * NAME:
 *    FilterFromString
 *
 * SYNOPSIS:
 *    static bool FilterFromString(const std::string &Str,FilterDef &Filter);
 *
 * PARAMETERS:
 *    Str [I] -- The string to convert
 *    Filter [O] -- The filter
 *
 * FUNCTION:
 *    Undoes FilterToString().
 *
 * RETURNS:
 *    true -- The filter was read
 *    false -- The string was not a valid filter
 *
 * SEE ALSO:
 *    FilterToString()
 ******************************************************************************/
static bool FilterFromString(const std::string &Str,FilterDef &Filter)
{
    size_t Tab1;
    size_t Tab2;

    Tab1=Str.find('\t');
    if(Tab1==std::string::npos)
        return false;
    Tab2=Str.find('\t',Tab1+1);
    if(Tab2==std::string::npos)
        return false;
    Filter.Active=(Str.substr(0,Tab1)=="1");
    Filter.Label=Str.substr(Tab1+1,Tab2-Tab1-1);
    Filter.Pattern=Str.substr(Tab2+1);
    return true;
}

/*******************************************************************************
 * NAME:
 *    AddFilter
 *
 * SYNOPSIS:
 *    static void AddFilter(std::vector<FilterDef> &List,const char *Label,
 *          bool Active,const char *Pattern);
 *
 * PARAMETERS:
 *    List [I/O] -- The list to add to
 *    Label [I] -- The name of the filter
 *    Active [I] -- Is the filter turned on
 *    Pattern [I] -- The filter pattern
 *
 * FUNCTION:
 *    Adds a filter to a list.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    SetDefaultSettings()
 ******************************************************************************/
static void AddFilter(std::vector<FilterDef> &List,const char *Label,
        bool Active,const char *Pattern)
{
    FilterDef F;

    F.Label=Label;
    F.Active=Active;
    F.Pattern=Pattern;
    List.push_back(F);
}

/*******************************************************************************
 * NAME:
 *    NewVersionCheckFromString
 *
 * SYNOPSIS:
 *    static e_NewVersionCheckType NewVersionCheckFromString(
 *          const std::string &Str);
 *
 * PARAMETERS:
 *    Str [I] -- The value from the settings file
 *
 * FUNCTION:
 *    Converts the new version check setting from how it is stored in the
 *    settings file.
 *
 * RETURNS:
 *    The setting or e_NewVersionCheckMAX (not set) if the value is unknown.
 *
 * SEE ALSO:
 *    LoadSettings()
 ******************************************************************************/
static e_NewVersionCheckType NewVersionCheckFromString(
        const std::string &Str)
{
    int r;

    for(r=0;r<e_NewVersionCheckMAX;r++)
        if(Str==m_NewVersionCheckNames[r])
            return (e_NewVersionCheckType)r;
    return e_NewVersionCheckMAX;
}

/*******************************************************************************
 * NAME:
 *    SplitFontSetting
 *
 * SYNOPSIS:
 *    void SplitFontSetting(const std::string &Font,std::string &Family,
 *          int &Size);
 *
 * PARAMETERS:
 *    Font [I] -- The font setting ("Family, Size")
 *    Family [O] -- The name of the font
 *    Size [O] -- The size of the font (0 if it's missing)
 *
 * FUNCTION:
 *    Splits the custom font setting into its parts.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void SplitFontSetting(const std::string &Font,std::string &Family,int &Size)
{
    size_t Comma;
    size_t Start;

    Size=0;
    Comma=Font.find(',');
    Family=Font.substr(0,Comma);
    if(Comma!=std::string::npos)
        Size=atoi(Font.c_str()+Comma+1);
    if(Size<0)
        Size=0;

    /* Remove any spaces around the name */
    Start=Family.find_first_not_of(' ');
    if(Start==std::string::npos)
        Family="";
    else
        Family=Family.substr(Start,Family.find_last_not_of(' ')-Start+1);
}

/*******************************************************************************
 * NAME:
 *    SettingsDifferences
 *
 * SYNOPSIS:
 *    unsigned int SettingsDifferences(const struct Settings &Old,
 *            const struct Settings &New);
 *
 * PARAMETERS:
 *    Old [I] -- The settings before the change
 *    New [I] -- The settings after the change
 *
 * FUNCTION:
 *    Works out what kind of settings changed (used after the preferences
 *    dialog so only the work that is needed is redone).
 *
 * RETURNS:
 *    The SETTINGS_CHANGED_xxx bits for what changed (0 if nothing did).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
unsigned int SettingsDifferences(const struct Settings &Old,
        const struct Settings &New)
{
    unsigned int What;

    What=0;

    if(Old.IndentWidth!=New.IndentWidth ||
            Old.InsertSpacesInsteadOfTabs!=New.InsertSpacesInsteadOfTabs ||
            Old.ShowLineNumbers!=New.ShowLineNumbers ||
            Old.ShowWhitespace!=New.ShowWhitespace ||
            Old.HighlightCurrentLine!=New.HighlightCurrentLine ||
            Old.WrapLines!=New.WrapLines ||
            Old.UseSystemFont!=New.UseSystemFont ||
            Old.CustomFont!=New.CustomFont ||
            Old.ShowOverviewMap!=New.ShowOverviewMap ||
            Old.FolderShowSize!=New.FolderShowSize ||
            Old.FolderShowModTime!=New.FolderShowModTime ||
            Old.FolderShowPermissions!=New.FolderShowPermissions)
    {
        What|=SETTINGS_CHANGED_DISPLAY;
    }

    if(Old.IgnoreBlankLines!=New.IgnoreBlankLines ||
            Old.DetectEncodings!=New.DetectEncodings)
    {
        What|=SETTINGS_CHANGED_FILE_COMPARE;
    }

    if(!FiltersEqual(Old.TextFilters,New.TextFilters))
        What|=SETTINGS_CHANGED_TEXT_FILTERS;

    if(Old.FolderIgnoreSymlinks!=New.FolderIgnoreSymlinks ||
            Old.FolderShallowComparison!=New.FolderShallowComparison ||
            Old.FolderTimeResolution!=New.FolderTimeResolution ||
            Old.FolderFilterText!=New.FolderFilterText ||
            Old.FolderShowSame!=New.FolderShowSame ||
            Old.FolderShowNew!=New.FolderShowNew ||
            Old.FolderShowNewLeft!=New.FolderShowNewLeft ||
            Old.FolderShowNewMiddle!=New.FolderShowNewMiddle ||
            Old.FolderShowNewRight!=New.FolderShowNewRight ||
            Old.FolderShowModified!=New.FolderShowModified ||
            Old.FolderIgnoreCase!=New.FolderIgnoreCase ||
            Old.FolderNormalizeEncoding!=New.FolderNormalizeEncoding ||
            !FiltersEqual(Old.FilenameFilters,New.FilenameFilters))
    {
        What|=SETTINGS_CHANGED_FOLDER_COMPARE;
    }

    if(Old.VCConsoleVisible!=New.VCConsoleVisible ||
            Old.VCLeftIsLocal!=New.VCLeftIsLocal ||
            Old.VCMergeFileOrder!=New.VCMergeFileOrder ||
            Old.VCShowCommitMargin!=New.VCShowCommitMargin ||
            Old.VCCommitMargin!=New.VCCommitMargin ||
            Old.VCBreakCommitMessage!=New.VCBreakCommitMessage ||
            Old.VCShowFlatten!=New.VCShowFlatten ||
            Old.VCShowModified!=New.VCShowModified ||
            Old.VCShowNormal!=New.VCShowNormal ||
            Old.VCShowUnversioned!=New.VCShowUnversioned ||
            Old.VCShowIgnored!=New.VCShowIgnored)
    {
        What|=SETTINGS_CHANGED_VC;
    }

    return What;
}

/*******************************************************************************
 * NAME:
 *    FiltersEqual
 *
 * SYNOPSIS:
 *    static bool FiltersEqual(const std::vector<FilterDef> &A,
 *            const std::vector<FilterDef> &B);
 *
 * PARAMETERS:
 *    A [I] -- The first list of filters
 *    B [I] -- The second list of filters
 *
 * FUNCTION:
 *    Checks if 2 lists of filters are the same.
 *
 * RETURNS:
 *    true -- They are the same
 *    false -- They are different
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static bool FiltersEqual(const std::vector<FilterDef> &A,
        const std::vector<FilterDef> &B)
{
    unsigned int r;

    if(A.size()!=B.size())
        return false;
    for(r=0;r<A.size();r++)
    {
        if(A[r].Label!=B[r].Label || A[r].Active!=B[r].Active ||
                A[r].Pattern!=B[r].Pattern)
        {
            return false;
        }
    }
    return true;
}
