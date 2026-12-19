/*******************************************************************************
 * FILENAME:
 *    QT_Dialogs.cpp
 *
 * PROJECT:
 *    Weld
 *
 * FILE DESCRIPTION:
 *    This file has the Qt version of the dialogs API (UIDialogs.h).  The
 *    dialog layouts are in Forms/NewDiffDialog.ui, Forms/PrefsDialog.ui,
 *    Forms/CommitDialog.ui and Forms/PatchDialog.ui.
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
#include "App/App.h"
#include "UI/QT/QT_MainWindow.h"
#include "UI/QT/QT_FolderDialog.h"
#include "ui_CommitDialog.h"
#include "ui_NewDiffDialog.h"
#include "ui_PatchDialog.h"
#include "ui_PrefsDialog.h"
#include <QClipboard>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QGuiApplication>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>

/*** DEFINES                  ***/

/*** MACROS                   ***/

/*** TYPE DEFINITIONS         ***/

/*** FUNCTION PROTOTYPES      ***/
static void FiltersToTable(QTableWidget *Table,
        const std::vector<FilterDef> &Filters);
static std::vector<FilterDef> TableToFilters(QTableWidget *Table);
static void AddFilterRow(QTableWidget *Table,const FilterDef &Filter);

/*** VARIABLE DEFINITIONS     ***/
/* The values for the timestamp resolution combo box (in ns) */
static const int m_TimeResolutions[]={1,100,1000000000,2000000000,-1};

/*******************************************************************************
 * NAME:
 *    UIRunNewDiffDialog
 *
 * SYNOPSIS:
 *    bool UIRunNewDiffDialog(t_UIMainWindow *Win,
 *          struct NewDiffRequest &Req);
 *
 * PARAMETERS:
 *    Win [I] -- The parent window
 *    Req [I/O] -- The request.  The type is used to pick the starting tab.
 *                 Filled in with what the user picked.  The LastFileDirs,
 *                 LastFolderDirs and LastVCDir are where the "..." buttons
 *                 start and are updated with the folders the user picks
 *                 (even if the user cancels).
 *
 * FUNCTION:
 *    Asks the user what to compare.
 *
 * RETURNS:
 *    true -- The user picked something
 *    false -- The user cancelled
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool UIRunNewDiffDialog(t_UIMainWindow *Win,struct NewDiffRequest &Req)
{
    QDialog Dlg(QTMW_FromUI(Win));
    Ui::NewDiffDialog UI;
    QLineEdit *Files[3];
    QLineEdit *Folders[3];
    QToolButton *FileBtn[3];
    QToolButton *FolderBtn[3];
    QLineEdit *Edit;
    std::string *LastDir;
    int Count;
    int p;

    UI.setupUi(&Dlg);
    Files[0]=UI.File0;
    Files[1]=UI.File1;
    Files[2]=UI.File2;
    Folders[0]=UI.Folder0;
    Folders[1]=UI.Folder1;
    Folders[2]=UI.Folder2;
    FileBtn[0]=UI.FileBrowse0;
    FileBtn[1]=UI.FileBrowse1;
    FileBtn[2]=UI.FileBrowse2;
    FolderBtn[0]=UI.FolderBrowse0;
    FolderBtn[1]=UI.FolderBrowse1;
    FolderBtn[2]=UI.FolderBrowse2;

    /* The "..." buttons start at what is in the input, or if it's empty
       the last folder picked for that input */
    for(p=0;p<3;p++)
    {
        Edit=Files[p];
        LastDir=&Req.LastFileDirs[p];
        QObject::connect(FileBtn[p],&QToolButton::clicked,&Dlg,
                [&Dlg,Edit,LastDir]()
        {
            QString Start=Edit->text().trimmed();
            if(Start.isEmpty())
                Start=QString::fromStdString(*LastDir);
            QString F=QFileDialog::getOpenFileName(&Dlg,"Select File",Start);
            if(!F.isEmpty())
            {
                Edit->setText(F);
                *LastDir=QFileInfo(F).absolutePath().toStdString();
            }
        });
        Edit=Folders[p];
        LastDir=&Req.LastFolderDirs[p];
        QObject::connect(FolderBtn[p],&QToolButton::clicked,&Dlg,
                [&Dlg,Edit,LastDir]()
        {
            QString Start=Edit->text().trimmed();
            if(Start.isEmpty())
                Start=QString::fromStdString(*LastDir);
            QString F=QTGetFolder(&Dlg,"Select Folder",Start);
            if(!F.isEmpty())
            {
                Edit->setText(F);
                *LastDir=F.toStdString();
            }
        });
    }
    QObject::connect(UI.VCBrowse,&QToolButton::clicked,&Dlg,
            [&Dlg,&UI,&Req]()
    {
        QString Start=UI.VCFolder->text().trimmed();
        if(Start.isEmpty())
            Start=QString::fromStdString(Req.LastVCDir);
        QString F=QTGetFolder(&Dlg,"Select Folder",Start);
        if(!F.isEmpty())
        {
            UI.VCFolder->setText(F);
            Req.LastVCDir=F.toStdString();
        }
    });

    auto Update3Way=[&UI]()
    {
        bool F3=UI.FileThreeWay->isChecked();
        bool D3=UI.FolderThreeWay->isChecked();
        UI.FileLabel2->setVisible(F3);
        UI.File2->setVisible(F3);
        UI.FileBrowse2->setVisible(F3);
        UI.FileLabel1->setText(F3?"&Middle:":"&Right:");
        UI.FolderLabel2->setVisible(D3);
        UI.Folder2->setVisible(D3);
        UI.FolderBrowse2->setVisible(D3);
        UI.FolderLabel1->setText(D3?"&Middle:":"&Right:");
    };
    QObject::connect(UI.FileThreeWay,&QCheckBox::toggled,&Dlg,Update3Way);
    QObject::connect(UI.FolderThreeWay,&QCheckBox::toggled,&Dlg,Update3Way);
    UI.FileThreeWay->setChecked(Req.ThreeWay);
    UI.FolderThreeWay->setChecked(Req.ThreeWay);
    Update3Way();
    UI.TypeTabs->setCurrentIndex((int)Req.Type);

    for(;;)
    {
        if(Dlg.exec()!=QDialog::Accepted)
            return false;
        Req.Type=(e_NewDiffType)UI.TypeTabs->currentIndex();
        switch(Req.Type)
        {
            case e_NewDiff_File:
                Req.ThreeWay=UI.FileThreeWay->isChecked();
                for(p=0;p<3;p++)
                    Req.Paths[p]=Files[p]->text().trimmed().toStdString();

                /* Remember the folders of typed in files too */
                Count=Req.ThreeWay?3:2;
                for(p=0;p<Count;p++)
                {
                    if(!Req.Paths[p].empty())
                    {
                        Req.LastFileDirs[p]=QFileInfo(QString::fromStdString(
                                Req.Paths[p])).absolutePath().toStdString();
                    }
                }
                return true;
            case e_NewDiff_Folder:
                Req.ThreeWay=UI.FolderThreeWay->isChecked();
                for(p=0;p<3;p++)
                    Req.Paths[p]=Folders[p]->text().trimmed().toStdString();
                if(Req.Paths[0].empty() || Req.Paths[1].empty() ||
                        (Req.ThreeWay && Req.Paths[2].empty()))
                {
                    QMessageBox::warning(&Dlg,"New Comparison",
                            "Please pick the folders to compare.");
                    continue;
                }
                Count=Req.ThreeWay?3:2;
                for(p=0;p<Count;p++)
                    Req.LastFolderDirs[p]=Req.Paths[p];
                return true;
            case e_NewDiff_VC:
                Req.ThreeWay=false;
                Req.Paths[0]=UI.VCFolder->text().trimmed().toStdString();
                if(Req.Paths[0].empty())
                {
                    QMessageBox::warning(&Dlg,"New Comparison",
                            "Please pick a folder.");
                    continue;
                }
                Req.LastVCDir=Req.Paths[0];
                return true;
            case e_NewDiffMAX:
            default:
            break;
        }
        return false;
    }
}

/*******************************************************************************
 * NAME:
 *    UIRunPrefsDialog
 *
 * SYNOPSIS:
 *    bool UIRunPrefsDialog(t_UIMainWindow *Win,struct Settings &Prefs);
 *
 * PARAMETERS:
 *    Win [I] -- The parent window
 *    Prefs [I/O] -- The settings to edit
 *
 * FUNCTION:
 *    Shows the preferences dialog.
 *
 * RETURNS:
 *    true -- The user pressed OK (Prefs has the new settings)
 *    false -- The user cancelled
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool UIRunPrefsDialog(t_UIMainWindow *Win,struct Settings &Prefs)
{
    QDialog Dlg(QTMW_FromUI(Win));
    Ui::PrefsDialog UI;
    QStringList Font;
    unsigned int r;
    int Index;

    UI.setupUi(&Dlg);

    /* Editor */
    UI.UseSystemFont->setChecked(Prefs.UseSystemFont);
    Font=QString::fromStdString(Prefs.CustomFont).split(',');
    UI.FontFamily->setCurrentFont(QFont(Font.value(0).trimmed()));
    UI.FontSize->setValue(Font.value(1).trimmed().toInt()>0?
            Font.value(1).trimmed().toInt():10);
    UI.FontFamily->setEnabled(!Prefs.UseSystemFont);
    UI.FontSize->setEnabled(!Prefs.UseSystemFont);
    QObject::connect(UI.UseSystemFont,&QCheckBox::toggled,&Dlg,
            [&UI](bool On)
    {
        UI.FontFamily->setEnabled(!On);
        UI.FontSize->setEnabled(!On);
    });
    UI.TabWidth->setValue(Prefs.IndentWidth);
    UI.InsertSpaces->setChecked(Prefs.InsertSpacesInsteadOfTabs);
    UI.ShowLineNumbers->setChecked(Prefs.ShowLineNumbers);
    UI.ShowWhitespace->setChecked(Prefs.ShowWhitespace);
    UI.HighlightCurrentLine->setChecked(Prefs.HighlightCurrentLine);
    UI.WrapLines->setChecked(Prefs.WrapLines);
    UI.ShowOverviewMap->setChecked(Prefs.ShowOverviewMap);
    UI.UseSystemEditor->setChecked(Prefs.UseSystemEditor);
    UI.CustomEditor->setText(QString::fromStdString(
            Prefs.CustomEditorCommand));
    UI.CustomEditor->setEnabled(!Prefs.UseSystemEditor);
    QObject::connect(UI.UseSystemEditor,&QCheckBox::toggled,
            UI.CustomEditor,&QWidget::setDisabled);

    /* Comparison */
    UI.IgnoreBlankLines->setChecked(Prefs.IgnoreBlankLines);
    UI.ShallowComparison->setChecked(Prefs.FolderShallowComparison);
    Index=0;
    for(r=0;r<sizeof(m_TimeResolutions)/sizeof(m_TimeResolutions[0]);r++)
        if(m_TimeResolutions[r]==Prefs.FolderTimeResolution)
            Index=r;
    UI.TimeResolution->setCurrentIndex(Index);
    UI.IgnoreSymlinks->setChecked(Prefs.FolderIgnoreSymlinks);
    UI.FolderFilterText->setChecked(Prefs.FolderFilterText);
    UI.ShowSize->setChecked(Prefs.FolderShowSize);
    UI.ShowModTime->setChecked(Prefs.FolderShowModTime);
    UI.ShowPermissions->setChecked(Prefs.FolderShowPermissions);

    /* Version control */
    UI.VersionOrder->setCurrentIndex(Prefs.VCLeftIsLocal?1:0);
    UI.MergeOrder->setCurrentIndex(
            Prefs.VCMergeFileOrder==e_MergeOrder_LocalMergeRemote?1:0);
    UI.ShowCommitMargin->setChecked(Prefs.VCShowCommitMargin);
    UI.CommitMargin->setValue(Prefs.VCCommitMargin);
    UI.BreakCommitMessage->setChecked(Prefs.VCBreakCommitMessage);

    /* Filters */
    FiltersToTable(UI.FileFilters,Prefs.FilenameFilters);
    FiltersToTable(UI.TextFilters,Prefs.TextFilters);
    QObject::connect(UI.FileFilterAdd,&QPushButton::clicked,&Dlg,[&UI]()
    {
        FilterDef F;
        F.Label="New filter";
        F.Active=true;
        F.Pattern="";
        AddFilterRow(UI.FileFilters,F);
        UI.FileFilters->editItem(UI.FileFilters->item(
                UI.FileFilters->rowCount()-1,1));
    });
    QObject::connect(UI.TextFilterAdd,&QPushButton::clicked,&Dlg,[&UI]()
    {
        FilterDef F;
        F.Label="New filter";
        F.Active=true;
        F.Pattern="";
        AddFilterRow(UI.TextFilters,F);
        UI.TextFilters->editItem(UI.TextFilters->item(
                UI.TextFilters->rowCount()-1,1));
    });
    QObject::connect(UI.FileFilterRemove,&QPushButton::clicked,&Dlg,[&UI]()
    {
        if(UI.FileFilters->currentRow()>=0)
            UI.FileFilters->removeRow(UI.FileFilters->currentRow());
    });
    QObject::connect(UI.TextFilterRemove,&QPushButton::clicked,&Dlg,[&UI]()
    {
        if(UI.TextFilters->currentRow()>=0)
            UI.TextFilters->removeRow(UI.TextFilters->currentRow());
    });

    if(Dlg.exec()!=QDialog::Accepted)
        return false;

    Prefs.UseSystemFont=UI.UseSystemFont->isChecked();
    Prefs.CustomFont=(UI.FontFamily->currentFont().family()+", "+
            QString::number(UI.FontSize->value())).toStdString();
    Prefs.IndentWidth=UI.TabWidth->value();
    Prefs.InsertSpacesInsteadOfTabs=UI.InsertSpaces->isChecked();
    Prefs.ShowLineNumbers=UI.ShowLineNumbers->isChecked();
    Prefs.ShowWhitespace=UI.ShowWhitespace->isChecked();
    Prefs.HighlightCurrentLine=UI.HighlightCurrentLine->isChecked();
    Prefs.WrapLines=UI.WrapLines->isChecked();
    Prefs.ShowOverviewMap=UI.ShowOverviewMap->isChecked();
    Prefs.UseSystemEditor=UI.UseSystemEditor->isChecked();
    Prefs.CustomEditorCommand=UI.CustomEditor->text().toStdString();
    Prefs.IgnoreBlankLines=UI.IgnoreBlankLines->isChecked();
    Prefs.FolderShallowComparison=UI.ShallowComparison->isChecked();
    Prefs.FolderTimeResolution=m_TimeResolutions[
            UI.TimeResolution->currentIndex()];
    Prefs.FolderIgnoreSymlinks=UI.IgnoreSymlinks->isChecked();
    Prefs.FolderFilterText=UI.FolderFilterText->isChecked();
    Prefs.FolderShowSize=UI.ShowSize->isChecked();
    Prefs.FolderShowModTime=UI.ShowModTime->isChecked();
    Prefs.FolderShowPermissions=UI.ShowPermissions->isChecked();
    Prefs.VCLeftIsLocal=(UI.VersionOrder->currentIndex()==1);
    Prefs.VCMergeFileOrder=(UI.MergeOrder->currentIndex()==1)?
            e_MergeOrder_LocalMergeRemote:e_MergeOrder_RemoteMergeLocal;
    Prefs.VCShowCommitMargin=UI.ShowCommitMargin->isChecked();
    Prefs.VCCommitMargin=UI.CommitMargin->value();
    Prefs.VCBreakCommitMessage=UI.BreakCommitMessage->isChecked();
    Prefs.FilenameFilters=TableToFilters(UI.FileFilters);
    Prefs.TextFilters=TableToFilters(UI.TextFilters);
    return true;
}

/*******************************************************************************
 * NAME:
 *    AddFilterRow
 *
 * SYNOPSIS:
 *    static void AddFilterRow(QTableWidget *Table,const FilterDef &Filter);
 *
 * PARAMETERS:
 *    Table [I] -- The filter table
 *    Filter [I] -- The filter to add
 *
 * FUNCTION:
 *    Adds a row to a filter table.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *    FiltersToTable()
 ******************************************************************************/
static void AddFilterRow(QTableWidget *Table,const FilterDef &Filter)
{
    QTableWidgetItem *Item;
    int Row;

    Row=Table->rowCount();
    Table->insertRow(Row);
    Item=new QTableWidgetItem;
    Item->setFlags(Qt::ItemIsUserCheckable|Qt::ItemIsEnabled|
            Qt::ItemIsSelectable);
    Item->setCheckState(Filter.Active?Qt::Checked:Qt::Unchecked);
    Table->setItem(Row,0,Item);
    Table->setItem(Row,1,new QTableWidgetItem(QString::fromStdString(
            Filter.Label)));
    Table->setItem(Row,2,new QTableWidgetItem(QString::fromStdString(
            Filter.Pattern)));
}

/*******************************************************************************
 * NAME:
 *    FiltersToTable
 *
 * SYNOPSIS:
 *    static void FiltersToTable(QTableWidget *Table,
 *          const std::vector<FilterDef> &Filters);
 *    static std::vector<FilterDef> TableToFilters(QTableWidget *Table);
 *
 * PARAMETERS:
 *    Table [I/O] -- The filter table
 *    Filters [I] -- The filters
 *
 * FUNCTION:
 *    Copies filters into / out of a table.
 *
 * RETURNS:
 *    The filters (TableToFilters()).
 *
 * SEE ALSO:
 *
 ******************************************************************************/
static void FiltersToTable(QTableWidget *Table,
        const std::vector<FilterDef> &Filters)
{
    unsigned int r;

    Table->setRowCount(0);
    for(r=0;r<Filters.size();r++)
        AddFilterRow(Table,Filters[r]);
    Table->resizeColumnToContents(0);
    Table->setColumnWidth(1,180);
}

static std::vector<FilterDef> TableToFilters(QTableWidget *Table)
{
    std::vector<FilterDef> Ret;
    FilterDef F;
    int r;

    for(r=0;r<Table->rowCount();r++)
    {
        F.Active=Table->item(r,0)->checkState()==Qt::Checked;
        F.Label=Table->item(r,1)->text().toStdString();
        F.Pattern=Table->item(r,2)->text().toStdString();
        Ret.push_back(F);
    }
    return Ret;
}

/*******************************************************************************
 * NAME:
 *    UIRunCommitDialog
 *
 * SYNOPSIS:
 *    bool UIRunCommitDialog(t_UIMainWindow *Win,struct CommitRequest &Req);
 *
 * PARAMETERS:
 *    Win [I] -- The parent window
 *    Req [I/O] -- The files, the starting message and history.  Message is
 *                 filled in with what the user typed.
 *
 * FUNCTION:
 *    Asks for a commit message.
 *
 * RETURNS:
 *    true -- The user pressed OK
 *    false -- The user cancelled
 *
 * SEE ALSO:
 *
 ******************************************************************************/
bool UIRunCommitDialog(t_UIMainWindow *Win,struct CommitRequest &Req)
{
    QDialog Dlg(QTMW_FromUI(Win));
    Ui::CommitDialog UI;
    QString Files;
    unsigned int r;

    UI.setupUi(&Dlg);
    for(r=0;r<Req.Files.size();r++)
        Files+=QString::fromStdString(Req.Files[r])+"\n";
    UI.Files->setPlainText(Files);
    UI.Message->setPlainText(QString::fromStdString(Req.Message));
    UI.History->addItem("");
    for(r=0;r<Req.History.size();r++)
        UI.History->addItem(QString::fromStdString(Req.History[r]).
                section('\n',0,0),QString::fromStdString(Req.History[r]));
    QObject::connect(UI.History,QOverload<int>::of(
            &QComboBox::activated),&Dlg,[&UI](int Index)
    {
        if(Index>0)
            UI.Message->setPlainText(UI.History->itemData(Index).toString());
    });
    if(Req.ShowMargin)
    {
        UI.Message->setLineWrapMode(QTextEdit::FixedColumnWidth);
        UI.Message->setLineWrapColumnOrWidth(Req.Margin);
    }
    UI.Message->setFocus();

    if(Dlg.exec()!=QDialog::Accepted)
        return false;
    Req.Message=UI.Message->toPlainText().toStdString();
    return !Req.Message.empty();
}

/*******************************************************************************
 * NAME:
 *    UIRunPatchDialog
 *
 * SYNOPSIS:
 *    void UIRunPatchDialog(t_UIMainWindow *Win,int NumPanes,
 *          t_PatchMaker MakePatch);
 *
 * PARAMETERS:
 *    Win [I] -- The parent window
 *    NumPanes [I] -- The number of panes (picking a side needs 3)
 *    MakePatch [I] -- Called to make the patch text
 *
 * FUNCTION:
 *    Shows a patch made from a comparison with options to copy or save it.
 *
 * RETURNS:
 *    NONE
 *
 * SEE ALSO:
 *
 ******************************************************************************/
void UIRunPatchDialog(t_UIMainWindow *Win,int NumPanes,t_PatchMaker MakePatch)
{
    QDialog Dlg(QTMW_FromUI(Win));
    Ui::PatchDialog UI;

    UI.setupUi(&Dlg);
    UI.PatchText->setFont(QFont("Monospace"));
    UI.SideGroup->setVisible(NumPanes>2);

    auto Update=[&UI,MakePatch]()
    {
        UI.PatchText->setPlainText(QString::fromStdString(MakePatch(
                UI.RightSide->isChecked()?1:0,UI.Reverse->isChecked())));
    };
    QObject::connect(UI.LeftSide,&QRadioButton::toggled,&Dlg,Update);
    QObject::connect(UI.Reverse,&QCheckBox::toggled,&Dlg,Update);
    QObject::connect(UI.CopyBtn,&QPushButton::clicked,&Dlg,[&UI]()
    {
        QGuiApplication::clipboard()->setText(UI.PatchText->toPlainText());
    });
    QObject::connect(UI.SaveBtn,&QPushButton::clicked,&Dlg,[&Dlg,&UI]()
    {
        QString Name;
        QFile Out;
        Name=QFileDialog::getSaveFileName(&Dlg,"Save Patch","",
                "Patch files (*.patch *.diff);;All files (*)");
        if(Name.isEmpty())
            return;
        Out.setFileName(Name);
        if(!Out.open(QIODevice::WriteOnly) ||
                Out.write(UI.PatchText->toPlainText().toUtf8())<0)
        {
            QMessageBox::critical(&Dlg,"Save Patch",
                    "Could not save the patch:\n"+Out.errorString());
            return;
        }
        Dlg.accept();
    });
    Update();
    Dlg.exec();
}

/*******************************************************************************
 * NAME:
 *    UIShowAboutDialog
 *
 * SYNOPSIS:
 *    void UIShowAboutDialog(t_UIMainWindow *Win);
 *
 * PARAMETERS:
 *    Win [I] -- The parent window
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
void UIShowAboutDialog(t_UIMainWindow *Win)
{
    QMessageBox::about(QTMW_FromUI(Win),"About Weld",
            "<h3>Weld " APP_VERSION "</h3>"
            "<p>A visual diff and merge tool.</p>"
            "<p>A C++ / Qt port of Meld "
            "(<a href=\"https://meld.app\">meld.app</a>).</p>"
            "<p>Copyright 2026 by Paul Hutchinson<br>"
            "Meld is Copyright &copy; 2002-2026 Stephen Kennedy, "
            "Kai Willadsen and others.</p>"
            "<p>This program is free software; you can redistribute it "
            "and/or modify it under the terms of the GNU General Public "
            "License as published by the Free Software Foundation; either "
            "version 2 of the License, or (at your option) any later "
            "version.</p>"
            "<p>Icons: Silk icon set by Mark James "
            "(<a href=\"http://www.famfamfam.com/lab/icons/silk/\">"
            "famfamfam.com/lab/icons/silk</a>), licensed under the "
            "Creative Commons Attribution 2.5 License.</p>");
}
