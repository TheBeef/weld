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
 * The panes can be resized: drag the curve strip between them. Double-click it, or use View > Equal Pane Widths, to re-centre.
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

    Project/            Weld.pro
    src/Diff/           Myers diff, Differ (chunks, conflicts), Merger,
                        unified diff output
    src/Filters/        file and text filters
    src/Settings/       settings (Key=Value in ~/.config/weld/weld.conf)
    src/DirCompare/     folder scan and compare
    src/VC/             Git, Mercurial, SVN, Bazaar, Darcs, CVS backends
    src/OS/             OS API; src/OS/POSIX is Linux/macOS, src/OS/Win
                        is Windows
    src/App/            controllers: MainWindow, FileDiff, DirDiff, VCView
    src/UI/             GUI-neutral API (*.h only)
    src/UI/QT/          Qt implementation of the UI API
    src/UI/QT/Forms/    Designer .ui files
    Tests/DiffTest.cpp  diff engine test driver

Nothing outside `src/UI/QT` includes Qt. The App code calls the C style
functions in `src/UI/*.h` (`UIMW_*`, `UIFDV_*`, `UIDDV_*`, `UIVCV_*`,
`UIMsgBox`, ...) and receives user actions through event callbacks
(`MW_Event`, `FDV_Event`, `DDV_Event`, `VCV_Event`). A new toolkit is
added by writing a new `src/UI/<Toolkit>` directory that implements
those headers and adding it to the .pro.

All menus, actions, toolbars and dialogs are in the .ui files, so they
can be changed in Qt Designer. Icons come from `src/UI/QT/Icons/Icons.qrc`,
which holds the famfamfam Silk icons the program uses. To use another
Silk icon, copy its .png into `src/UI/QT/Icons/silk/`, add a `<file>`
line for it to Icons.qrc, and pick it in Designer. The few icons set in code (tree
rows, message bar) are in `src/UI/QT/QT_Icons.cpp`. Actions are tied to commands by object
name (`act_Save` -> `e_Cmd_Save`) in the table in `QT_MainWindow.cpp`;
custom widgets (text view, link map, chunk map) are promoted widgets.

## Notes
This was mostly an AI conversion.  This is intended to be the starting
point for this new project.  It is not expected that another AI conversion
from the Meld project will be done, so I expect the projects to start
diverging from version 1.0 on.

## License

Derived from Meld (Copyright Kai Willadsen, Stephen Kennedy and
contributors), so this program is distributed under the GNU General
Public License, version 2 or later.

The icons are the Silk icon set 1.3 by Mark James
(http://www.famfamfam.com/lab/icons/silk/), licensed under the Creative
Commons Attribution 2.5 License (see `src/UI/QT/Icons/silk/LICENSE.md`).
