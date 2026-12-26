#if RELEASE_NOTES

#define NOTETYPE_BUG_FIX               1
#define NOTETYPE_ENHANCEMENT           2
#define NOTETYPE_FUNCTIONALLY_FIX      3
#define NOTETYPE_POLISH                4
#define NOTETYPE_NEW_FEATURE           5

struct ReleaseNote
{
    int Type;
    const char *Summary;
    const char *Details;
};

struct ReleaseInfo
{
    const char *Version;
    const char *Date;
    const char *CodeName;
    const struct ReleaseNote *Notes;
    unsigned long NotesCount;
};

//static struct ReleaseNote m_Notes_NEXT[]=
//{
//    {   NOTETYPE_ENHANCEMENT,"Title",
//            "Description"},
//};

static struct ReleaseNote m_Notes_Rel0_1_0_0[]=
{
//    {   NOTETYPE_NEW_FEATURE,"Rename files and folders in a folder comparison",
//            "You can now rename the selected file or folder with "
//            "Comparison / Rename (F2) or from the right click menu.  Only the "
//            "item in the focused pane is renamed, and it will not replace a "
//            "file or folder that already exists."},
//    {   NOTETYPE_ENHANCEMENT,"Pick what sides show new files",
//            "View / File Status now has New on Left, New in Middle, and New "
//            "on Right, so you can show or hide the new files in each folder "
//            "of a folder comparison.  The New option still turns all of them "
//            "on or off."},
};

#define RELEASE_NOTE(x,y,z,a) x,y,z,a,sizeof(a)/sizeof(struct ReleaseNote)
const struct ReleaseInfo m_ReleaseNotes[]=
{
//    {RELEASE_NOTE("x.x.x.x","-- -- ----",NULL,m_Notes_NEXT)},
//    {RELEASE_NOTE("1.0.0.0","01 Mar 2025","First Release",m_Notes_Rel1_0_0_0)},
};

const unsigned long m_ReleaseNoteCount=sizeof(m_ReleaseNotes)/sizeof(struct ReleaseInfo);

#endif
