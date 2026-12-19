# Weld

Weld is a C++ / Qt 6 port of [Meld 3.99](https://meldmerge.org). It keeps Meld's comparison engine and behaviour,
but rebuilds the program around a traditional desktop interface and a native build.

## What's the same
 * The comparison engine. Weld's diff, merge and conflict logic is a direct port of Meld's.
 * The three main views: file comparison (2- and 3-way), folder comparison, and version control (Git, Mercurial, Subversion, Bazaar, Darcs, CVS).
 * The command line. It takes the same options (--diff, -a, -o, -L, -n, -u), so it can replace Meld in Git's difftool/mergetool settings.

## What's different
 * Weld uses a traditional desktop interface.  Real menu bar and toolbar instead of GTK 4's header bar and "hamburger" menu.
 * Native C++ instead of Python + GTK (built on Qt).
 * GUI includes a number of changes and enhancements to improve the usability and feel
 * Settings are stored in a plain text file (weld.conf) instead of GSettings/dconf, so they're easy to back up, copy or edit.

## Missing
 * Syntax highlighting
 * Choosing a file's text encoding
 * The recent comparisons list
 * Undo that spans both panes (each pane has its own undo)
 * Built-in help pages

## Building
    cd Project
    qmake6 Weld.pro      # or: qmake Weld.pro
    make -j4
    ./weld left.c right.c

Requires Qt 6 (core, gui, widgets) and a C++17 compiler. Build output
(objects, moc, uic) goes to `build/` under the build directory.

On Windows open `Project/Weld.pro` in Qt Creator with a MinGW or MSVC
kit and build. The version control views need the tools (git.exe and
so on) on the PATH.

## Command line (Meld compatible)

    weld FILE1 FILE2 [FILE3]        file comparison (2- or 3-way)
    weld DIR1 DIR2 [DIR3]           folder comparison
    weld DIR                        version control view
    weld --diff A B --diff C D      several comparisons as tabs
    weld -a LOCAL BASE REMOTE -o OUT    3-way auto-merge
    -L LABEL, -n (new tab), -u (unified), --help, --version

## Source layout
This is an overview of the source layout.  It does not include every directory
and is just to give you a general understanding where things are.

    Project/            Weld.pro
    src/Diff/           Myers diff, Differ (chunks, conflicts), Merger,
                        unified diff output
    src/Filters/        file and text filters
    src/DirCompare/     folder scan and compare
    src/VC/             Git, Mercurial, SVN, Bazaar, Darcs, CVS backends
    src/OS/             OS API
    src/App/            The main app
    src/UI/             GUI-neutral API (*.h only)
    src/UI/QT/          Qt implementation of the UI API

Nothing outside `src/UI/QT` includes Qt. The App code calls the C style
functions in `src/UI/*.h` (`UIMW_*`, `UIFDV_*`, `UIDDV_*`, `UIVCV_*`,
`UIMsgBox`, ...) and receives user actions through event callbacks
(`MW_Event`, `FDV_Event`, `DDV_Event`, `VCV_Event`). A new toolkit is
added by writing a new `src/UI/<Toolkit>` directory that implements
those headers and adding it to the .pro.

## Notes
This was started as an AI conversion from the Meld Python source.
The AI was used to make a starting point for this new project in C++.
It is not expected that another AI conversion from the Meld project will
be done, so the projects will start diverging from each other as time
goes on.

## License

Derived from Meld (Copyright Kai Willadsen, Stephen Kennedy and
contributors), so this program is distributed under the GNU General
Public License, version 2 or later.

The icons are the Silk icon set 1.3 by Mark James
(http://www.famfamfam.com/lab/icons/silk/), licensed under the Creative
Commons Attribution 2.5 License (see `src/UI/QT/Icons/silk/LICENSE.md`).
