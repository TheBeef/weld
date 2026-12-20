% WELD(1) Weld User Manual
% Paul Hutchinson
% December 19, 2026

# NAME

weld - a visual diff and merge tool

# SYNOPSIS

weld [*OPTION*...] [*PATH1* [*PATH2* [*PATH3*]]]

# DESCRIPTION

Weld compares files, folders, and version controlled projects.  It is a C++ / Qt port of Meld and takes the
same command line options.

With no paths Weld starts with an empty window.  With one path it starts a version control comparison.  With two
or three files it starts a 2 or 3 way file comparison, and with two or three folders it starts a 2 or 3 way folder
comparison.

# OPTIONS

-L, \--label *LABEL*
:   Set the label to use instead of the file name.  May be given more than once.

-o, \--output *FILE*
:   Set the target file for saving a merge result.

-a, \--auto-merge
:   Automatically merge files (needs 3 files).

\--diff *PATH1* *PATH2* [*PATH3*]
:   Open a comparison in its own tab.  May be given more than once.

-n, \--newtab, -u, \--unified, \--auto-compare
:   Ignored (for compatibility with Meld).

-h, \--help
:   Show the command line help.

\--version
:   Show the version.

# FILES

*$XDG_CONFIG_HOME/weld/weld.conf* (normally *~/.config/weld/weld.conf*)
:   The settings.

# SEE ALSO

**meld**(1), **diff**(1), **git-difftool**(1), **git-mergetool**(1)

Web site: https://github.com/TheBeef/Weld
