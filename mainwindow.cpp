#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include "verbositydialog.h"
#include "./ui_verbositydialog.h"
#include <QFileDialog>
#include <QLayout>
#include <QRadioButton>
#include <iostream>
#include <fstream>
#include <string>
#include <QProcess>

#include "querytab.h"
#include "SyntaxHighlighter.h"
#include "config.h"
#include "inlinegraphsdialog.h"
#include "settingsdialog.h"

void logsyntaxhighlightchange( QPlainTextEdit* textedit );


MainWindow::MainWindow(fcinstance fcin, QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    // ... set geometry or layout for the button ...

    // Connect the button's 'clicked()' signal to your 'onButtonClicked()' slot


    // connect(ui->logfilebutton, &QPushButton::clicked, this, &MainWindow::onlogfilebuttonClicked);

    connect(ui->logfilenamebutton, &QPushButton::clicked, this, &MainWindow::onlogfilebuttonClicked);

    connect(ui->logfileopenbutton, &QPushButton::clicked, this, &MainWindow::onlogfileopenbuttonClicked);

    connect(ui->LogandRunQueryButton, &QPushButton::clicked, this, &MainWindow::onrunandlogbuttonClicked);
    connect(ui->LogQueryButton, &QPushButton::clicked, this, &MainWindow::onLogQueryButtonClicked);
    connect(ui->RunQueryButton, &QPushButton::clicked, this, &MainWindow::onRunQueryButtonClicked);
     // connect(ui->logfileclearbutton, &QPushButton::clicked, this, &MainWindow::onlogfileclearbuttonClicked);

    connect(ui->outputfilebutton, &QPushButton::clicked, this, &MainWindow::onoutputfilebuttonClicked);
    connect(ui->outputopenbutton, &QPushButton::clicked, this, &MainWindow::onoutputopenbuttonClicked);
    connect(ui->clearoutputfilebutton, &QPushButton::clicked, this, &MainWindow::onclearoutputfilebuttonClicked);
    connect(ui->clearoutputbutton, &QPushButton::clicked, this, &MainWindow::onclearoutputbuttonClicked);
    connect(ui->outputfilecombobox, &QComboBox::currentTextChanged, this, &MainWindow::onoutputfilecomboboxchanged);

    connect(ui->NewQueryButton, &QPushButton::clicked, this, &MainWindow::onNewQueryButtonClicked);
    connect(ui->DuplicateQueryButton, &QPushButton::clicked, this, &MainWindow::onDuplicateQueryButtonClicked);
    connect(ui->DeleteQueryButton, &QPushButton::clicked, this, &MainWindow::onDeleteQueryButtonClicked);
    connect(ui->AddToolButton, &QPushButton::clicked, this, &MainWindow::onAddToolButtonClicked);
    connect(ui->RemoveToolButton, &QPushButton::clicked, this, &MainWindow::onRemoveToolButtonClicked);
    connect(ui->movequerybutton, &QPushButton::clicked, this, &MainWindow::onmovequerybuttonClicked);
    connect(ui->scripttree, &QTreeWidget::itemSelectionChanged, this, &MainWindow::onTreeSelectionChanged);
    connect(ui->scripttree, &QTreeWidget::doubleClicked, this, &MainWindow::onTreeDoubleClicked);

    connect(ui->logfilecombo, &QComboBox::currentTextChanged, this, &MainWindow::onlogfilecombocurrenttextchanged);

    connect(ui->settingsbutton, &QPushButton::clicked, this, &MainWindow::onsettingsbuttonClicked);


    // Add an initial tab

    fcbridges.push_back(new fcinstanceQtbridge(ui, nullptr));

    addNewQueryTab();
    ui->querytabs->setCurrentIndex(0);
    deleteQueryTab();

    connect(ui->querytabs, &QTabWidget::currentChanged, this, &MainWindow::onQueryTabCurrentChanged);

}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::onRunQueryButtonClicked() {
    runQuery(this->ui,this);

}

void MainWindow::onLogQueryButtonClicked() {
    logQuery();
}

void MainWindow::onNewQueryButtonClicked() {
    addNewQueryTab();
}

void MainWindow::onDuplicateQueryButtonClicked() {
    addNewQueryTab(true);
}


void MainWindow::onDeleteQueryButtonClicked() {
    deleteQueryTab();
}

void MainWindow::onTreeSelectionChanged() {
    auto selected = ui->scripttree->currentItem();
    if (selected != nullptr) {
        ui->RemoveToolButton->setEnabled(selected->parent() == nullptr );
        ui->movequerybutton->setEnabled(selected->parent() != nullptr);
    } else {
        ui->RemoveToolButton->setEnabled(false);
        ui->movequerybutton->setEnabled(false);
    }
}

void MainWindow::onTreeDoubleClicked( const QModelIndex &index ) {
    onmovequerybuttonClicked();
}

void MainWindow::onrandomizeredgecountvaluechanged(const int& value) {
    QString s = QString::number((float)value/100);
    ui->querytabs->currentWidget()->findChild<QComboBox*>("randomizeredgecountcombobox")->setCurrentText(s);
}

void MainWindow::onrandomizeredgecountcombochanged(const QString& text) {
    auto i = (int)(text.toFloat()*100);
    ui->querytabs->currentWidget()->findChild<QSlider*>("randomizeredgecountslider")->setValue(i);
    onautocheckrandomizer();
}

void MainWindow::onautocheckrandomizer() {
    ui->querytabs->currentWidget()->findChild<QCheckBox*>("randomizercheckbox")->setChecked(true);
}
void MainWindow::onautocheckgraphfiles() {
    ui->querytabs->currentWidget()->findChild<QCheckBox*>("graphfilescheckbox")->setChecked(true);
}
void MainWindow::onautocheckinlinegraphs() {
    ui->querytabs->currentWidget()->findChild<QCheckBox*>("inlinegraphscheckbox")->setChecked(true);
}

void MainWindow::onAddToolButtonClicked() {
    openQueryFileDialog();
}

void MainWindow::onlogfileopenbuttonClicked() {
    openexternaleditor(this, ui->logfilecombo->currentText());
}

void MainWindow::onsettingsbuttonClicked() {
    opensettingsDialog();
}

int populatequerysubitems( QTreeWidgetItem * tree, const std::string& fileName ) {


    // Declare an input file stream object
    std::ifstream inputFile(fileName); // Opens the file upon creation
    std::string line;

    // Check if the file was successfully opened
    if (inputFile.is_open()) { // The 'is_open()' function or '!' operator can be used
        // Read the file line by line using std::getline()
        while (std::getline(inputFile, line)) {
            if (line.empty())
                while (line.empty() && std::getline(inputFile,line))
                    ;

            // Print each line to the console
            // std::cout << line << std::endl;
            QTreeWidgetItem *childItem = nullptr;
            bool eof = false;
            while (!eof && (line.rfind("#", 0) == 0 || line.rfind("REM", 0) == 0)) {
                std::string accumulatestring {};
                accumulatestring += line;
                bool part = true;
                while (part && !line.empty()) {
                    part = false;
                    if (std::getline(inputFile, line)) {
                        part = (line.rfind("#", 0) == 0 || line.rfind("REM", 0) == 0);
                    } else
                        eof = true;
                    if (part)
                        accumulatestring += "; " + line;
                }

                childItem = new QTreeWidgetItem();
                childItem->setText(0,accumulatestring.c_str());
                // std::getline(inputFile, line);
                while (line.empty())
                    if (!std::getline(inputFile,line)) {
                        eof = true;
                        break;
                    }
                if (line.rfind("#", 0) == 0 || line.rfind("REM", 0) == 0)
                    tree->addChild(childItem);
            }
            if (!eof && !line.empty()) {
                std::string temp;
#if defined(_WIN32) || defined(_WIN64)
                while (line[line.size()-1] == '^' || line[line.size()-1] == '\\') {
#else
                while (line[line.size()-1] == '\\') {
#endif
                    if (!std::getline(inputFile, temp))
                        break;
                    line.append( " \n");
                    line.append(temp);
                }
                if (!childItem)
                    childItem = new QTreeWidgetItem();
                childItem->setText(1,line.c_str());
                tree->addChild(childItem);
            }
        }

        // Close the file stream (good practice, though destructors handle this)
        inputFile.close();
    } else {
        // Output an error message if the file failed to open
        std::cerr << "Unable to open file: " << fileName << std::endl;
        return 1; // Indicate an error
    }

    return 0; // Indicate success
}

int MainWindow::openQueryFileDialog() {

    // The static function returns a QString with the selected file path
    QString fileName = QFileDialog::getOpenFileName(
        this,                                        // Parent widget (e.g., your QMainWindow or QWidget)
        tr("Open Shell Script File"),                             // Dialog title
        DEFAULTDIRECTORY.c_str(),                      // Default directory (e.g., a specific folder)
        tr("Query shell scripts (*.sh);;All Files (*.*)")    // File filters
    );

    // Check if a file was selected (fileName will be empty if the user cancelled)
    if (!fileName.isEmpty()) {
        // qDebug() << "Selected file path:" << fileName;
        // You can now use this 'fileName' to open and read the file using QFile
        // QTreeWidget *treeWidget = new QTreeWidget();
        // treeWidget->setColumnCount(2);
        ui->scripttree->setHeaderLabel("Comment");
        ui->scripttree->setHeaderLabels({"Comment","Query"});
        QTreeWidgetItem *topLevelItem = new QTreeWidgetItem();
        topLevelItem->setText(0,fileName);
        populatequerysubitems( topLevelItem, fileName.toStdString() );
        ui->scripttree->addTopLevelItem(topLevelItem);
        ui->scripttree->expandItem(ui->scripttree->topLevelItem(ui->scripttree->topLevelItemCount()-1));
        return 0;
    }
    return 1;
}

void MainWindow::opensettingsDialog() {

    auto settingsdialog = new settingsDialog(this);

    connect(settingsdialog, &QDialog::finished, settingsdialog, &QObject::deleteLater);

    settingsdialog->show();

}

void MainWindow::onRemoveToolButtonClicked() {
    auto todelete = ui->scripttree->currentItem();
    if (todelete != nullptr) {
        if (todelete->parent() == nullptr) {
            ui->scripttree->takeTopLevelItem(ui->scripttree->indexOfTopLevelItem(todelete));
        }
    }
}

void MainWindow::onstoredproceduresbuttonClicked() {
    auto fileNames = QFileDialog::getOpenFileNames(this,
                                                    tr("Open stored procedure(s)"), // Dialog title
                                                    DEFAULTDIRECTORY.c_str(),     // Default directory
                                                    tr("Stored procedure files (*.dat *.fcp);;All files (*.*)"));
    if (!fileNames.isEmpty()) {
        auto c = ui->querytabs->currentWidget()->findChild<QComboBox*>("storedprocedurescombo");
        if (c->currentText() != "")
            c->addItem(c->currentText());
        QStringList out =
            parsesemicolondelimeted(c->currentText(), STRINGDELIMITER);
        for (auto f : fileNames)
            addstring(out,f);
        c->setCurrentText(tosemicolondelimeted(out));
    }
}

void MainWindow::onpythonbuttonClicked() {
    auto fileNames = QFileDialog::getOpenFileNames(this,
                                                    tr("Open Python script(s)"), // Dialog title
                                                    DEFAULTDIRECTORY.c_str(),     // Default directory
                                                    tr("Python files (*.py);;All files (*.*)"));
    if (!fileNames.isEmpty()) {
        auto c = ui->querytabs->currentWidget()->findChild<QComboBox*>("pythoncombo");
        if (c->currentText() != "")
            c->addItem(c->currentText());
        QStringList out =
            parsesemicolondelimeted(c->currentText(), STRINGDELIMITER);
        for (auto f : fileNames)
            addstring(out,f);
        c->setCurrentText(tosemicolondelimeted(out));
    }
};
void MainWindow::onlogfilebuttonClicked() {


    QString filepath = QFileDialog::getSaveFileName(
        this,
        tr("Choose a file to append or create a new script file"),
        DEFAULTDIRECTORY.c_str(),
#if defined(Q_OS_LINUX) || defined(Q_OS_MAC)
        tr("Shell script files (*.sh);;All Files (*.*)"),
#else
        tr("Batch files (*.bat);;All files (*.*)"),
#endif
        nullptr,
        QFileDialog::DontConfirmOverwrite
        );

    if (!filepath.isEmpty()) {
        logfilename = filepath.toStdString();
        ui->logfilecombo->setCurrentText(logfilename.c_str());
    }

}
void MainWindow::onoutfilebuttonClicked() {
    bool overwrite = ui->querytabs->currentWidget()->findChild<QCheckBox*>("outoverwritecheckbox")->checkState();

    QString filepath;
    if (overwrite)
        filepath = QFileDialog::getSaveFileName(
            this,
            tr("Choose a file to overwrite, append or create a new graph output file"),
            DEFAULTDIRECTORY.c_str(),
            tr("Graph data files (*.dat *.fcg);;All Files (*.*)"),
            nullptr
            );
    else
        filepath = QFileDialog::getSaveFileName(
            this,
            tr("Choose a file to overwrite, append or create a new graph output file"),
            DEFAULTDIRECTORY.c_str(),
            tr("Graph data files (*.dat *.fcg);;All Files (*.*)"),
            nullptr,
            QFileDialog::DontConfirmOverwrite
            );
    if (!filepath.isEmpty()) {
        fcbridges[currentfcindex]->setoutfile(filepath);
    }
}

void MainWindow::onfpnotestingradioToggled(bool clicked) {
    ui->querytabs->currentWidget()->findChild<QCheckBox*>("fpsortedcheckbox")->setEnabled(!clicked);
    ui->querytabs->currentWidget()->findChild<QCheckBox*>("fppassedcheckbox")->setEnabled(!clicked);
}

void MainWindow::onfppresortradioToggled(bool clicked) {
    ui->querytabs->currentWidget()->findChild<QCheckBox*>("fpsortedcheckbox")->setEnabled(clicked);
    ui->querytabs->currentWidget()->findChild<QCheckBox*>("fppassedcheckbox")->setEnabled(!clicked);
}

void MainWindow::onfppostsortradioToggled(bool clicked) {
    ui->querytabs->currentWidget()->findChild<QCheckBox*>("fpsortedcheckbox")->setEnabled(clicked);
    ui->querytabs->currentWidget()->findChild<QCheckBox*>("fppassedcheckbox")->setEnabled(clicked);
}

void MainWindow::onfpnotestingradioClicked() {
    ui->querytabs->currentWidget()->findChild<QRadioButton*>("fpnotestingradio")->setChecked(true);
    ui->querytabs->currentWidget()->findChild<QRadioButton*>("fppresortradio")->setChecked(false);
    ui->querytabs->currentWidget()->findChild<QRadioButton*>("fppostsortradio")->setChecked(false);
}

void MainWindow::onfppresortradioClicked() {
    ui->querytabs->currentWidget()->findChild<QRadioButton*>("fpnotestingradio")->setChecked(false);
    ui->querytabs->currentWidget()->findChild<QRadioButton*>("fppresortradio")->setChecked(true);
    ui->querytabs->currentWidget()->findChild<QRadioButton*>("fppostsortradio")->setChecked(false);
}

void MainWindow::onfppostsortradioClicked()
{
    ui->querytabs->currentWidget()->findChild<QRadioButton*>("fpnotestingradio")->setChecked(false);
    ui->querytabs->currentWidget()->findChild<QRadioButton*>("fppresortradio")->setChecked(false);
    ui->querytabs->currentWidget()->findChild<QRadioButton*>("fppostsortradio")->setChecked(true);
}



void MainWindow::handleverbosityDialogClose(int result) {
    auto qt = ui->querytabs->currentWidget()->findChild<QComboBox*>("verbositycombo");
    QStringList ss {};
    auto vW = verbosityDialog->findChild<QListWidget*>("verbosityListWidget");

    if (result == QDialog::Accepted) {
        for (int i = 0; i < vW->count(); i++) {
            bool found = false;
            if (vW->item(i)->checkState() == Qt::Checked) {
                for (auto j : ss)
                    if (j == vW->item(i)->text().toStdString()) {
                        found = true;
                    }
                if (!found)
                    ss.append(vW->item(i)->text());
            }
        }
        auto t = tosemicolondelimeted(ss);
        qt->addItem(t);
        qt->setCurrentText(t);
    }
}
void MainWindow::onrunandlogbuttonClicked() {runandlogQuery(this->ui,this);}
void MainWindow::onlogfileclearbuttonClicked() {}
void MainWindow::onverbositybuttonClicked() {
    if (!verbosityDialog)
        verbosityDialog = new VerbosityDialog(this);

    auto qt = ui->querytabs->currentWidget()->findChild<QComboBox*>("verbositycombo");
    auto ss = parsesemicolondelimeted(qt->currentText(), STRINGDELIMITER);
    auto vW = verbosityDialog->findChild<QListWidget*>("verbosityListWidget");

    for (int j = 0; j < vW->count();++j) {
        vW->item(j)->setFlags( vW->item(j)->flags() | Qt::ItemIsUserCheckable);
        vW->item(j)->setCheckState( Qt::Checked );
    }
    for (int j = 0; j < vW->count();++j) {
        vW->item(j)->setCheckState( Qt::Unchecked );
    }
    for (int i = 0; i < ss.size(); i++) {
        for (int j = 0; j < vW->count(); j++) {
            if (vW->item(j)->text() == ss[i]) {
                vW->item(j)->setCheckState(Qt::Checked);
            }
        }
    }
    verbosityDialog->show();
    connect(verbosityDialog, &QDialog::finished, this, &MainWindow::handleverbosityDialogClose);

}
void MainWindow::onoutputfilebuttonClicked() {
    QString fileName = QFileDialog::getSaveFileName(this,
                                            tr("Choose output file"), // Dialog title
                                            DEFAULTDIRECTORY.c_str(),     // Default directory
                                            tr("Output files (*.dat *.out);;All files (*.*)"));
    if (!fileName.isEmpty()) {
        outputfilename = fileName.toStdString();
        ui->outputfilecombobox->setCurrentText(outputfilename.c_str());
        ui->outputfilecombobox->addItem(outputfilename.c_str());
        std::ofstream outfile(outputfilename.c_str(), std::ofstream::out);
        outfile.close(); // has the effect of erasing it
    }
}

void MainWindow::onoutputfilecomboboxchanged() {
    ui->outputopenbutton->setEnabled(!ui->outputfilecombobox->currentText().isEmpty());
    ui->clearoutputfilebutton->setEnabled(!ui->outputfilecombobox->currentText().isEmpty());
    outputfilename = ui->outputfilecombobox->currentText().toStdString();
}

void MainWindow::onclearoutputfilebuttonClicked() {
    const std::string filename = outputfilename.c_str();

    std::ofstream ofs(filename, std::ios::out | std::ios::trunc);

    if (!ofs.is_open()) {
        std::cerr << "Error opening file: " << filename << std::endl;
    }
    ofs.close();
}

void MainWindow::onclearoutputbuttonClicked() {
    ui->outputtextedit->clear();
};
void MainWindow::onoutputopenbuttonClicked() {
    openexternaleditor(this, outputfilename.c_str());
    // openexternaleditor(this, ui->outputfilecombobox->currentText());
};

void MainWindow::onoutfileopenbuttonClicked() {openexternaleditor(this, ui->querytabs->currentWidget()->findChild<QComboBox*>("outfilecombo")->currentText());}
void MainWindow::onrunbuttonClicked() {}

void MainWindow::addNewQueryTab(const bool duplicate)
{
    QueryTabWidget *oldpage;
    if (duplicate) {
        if (ui->querytabs->currentWidget())
            oldpage = dynamic_cast<QueryTabWidget *>(ui->querytabs->currentWidget());
        else
            oldpage = nullptr;
    }

    // 1. Create an instance of your custom widget/form
    QueryTabWidget *newPage = new QueryTabWidget(this); // Pass 'this' as the parent

    newPage->setTabText(0,"");
    newPage->setTabBarAutoHide(true);

    // 2. Add the widget to the QTabWidget (named 'tabWidget' in this example)
    int max = 0;
    int newTabIndex = ui->querytabs->count();
    for (auto m : fcbridges)
        max = m->visibleindex > max ? m->visibleindex : max;
    ui->querytabs->addTab(newPage, tr("Query %1").arg(max + 1));
    auto fcinstance = new fcinstanceQtbridge(ui,newPage);
    fcinstance->visibleindex = max + 1;
    fcbridges.push_back(fcinstance);

    ui->querytabs->setCurrentIndex(newTabIndex);

    auto q = ui->querytabs->currentWidget()->findChild<QPlainTextEdit*>("queryedit");
    auto cr1 = ui->querytabs->currentWidget()->findChild<QPlainTextEdit*>("cr1edit");
    auto cr2 = ui->querytabs->currentWidget()->findChild<QPlainTextEdit*>("cr2edit");
    auto cr3 = ui->querytabs->currentWidget()->findChild<QPlainTextEdit*>("cr3edit");

    currentqueryedit = ui->querytabs->currentWidget()->findChild<QPlainTextEdit*>("queryedit");
    currentcr1edit = ui->querytabs->currentWidget()->findChild<QPlainTextEdit*>("cr1edit");
    currentcr2edit = ui->querytabs->currentWidget()->findChild<QPlainTextEdit*>("cr2edit");
    currentcr3edit = ui->querytabs->currentWidget()->findChild<QPlainTextEdit*>("cr3edit");

    connect(newPage->findChild<QSlider*>("randomizeredgecountslider"), &QSlider::valueChanged, this, &MainWindow::onrandomizeredgecountvaluechanged);
    connect(newPage->findChild<QComboBox*>("randomizeredgecountcombobox"), &QComboBox::currentTextChanged, this, &MainWindow::onrandomizeredgecountcombochanged);
    connect(newPage->findChild<QComboBox*>("randomizerdimcombobox"), &QComboBox::currentTextChanged, this, &MainWindow::onautocheckrandomizer);
    connect(newPage->findChild<QComboBox*>("randomizercountcombobox"), &QComboBox::currentTextChanged, this, &MainWindow::onautocheckrandomizer);
    connect(newPage->findChild<QComboBox*>("randomizercombobox"), &QComboBox::currentTextChanged, this, &MainWindow::onautocheckrandomizer);
    newPage->findChild<QSlider*>("randomizeredgecountslider")->setValue(50);
    connect(newPage->findChild<QComboBox*>("graphfilescombo"), &QComboBox::currentTextChanged, this, &MainWindow::onautocheckgraphfiles);
    connect(newPage->findChild<QComboBox*>("inlinegraphscombo"), &QComboBox::currentTextChanged, this, &MainWindow::onautocheckinlinegraphs);
    connect(newPage->findChild<QComboBox*>("outfilecombo"), &QComboBox::currentTextChanged, this, &MainWindow::onoutchanged);
    connect(newPage->findChild<QCheckBox*>("outfilecheckbox"), &QCheckBox::checkStateChanged, this, &MainWindow::onoutfilecheckboxchanged);

    connect(newPage->findChild<QRadioButton*>("fpnotestingradio"), &QRadioButton::toggled, this, &MainWindow::onfpnotestingradioToggled);
    connect(newPage->findChild<QRadioButton*>("fppresortradio"), &QRadioButton::toggled, this, &MainWindow::onfppresortradioToggled);
    connect(newPage->findChild<QRadioButton*>("fppostsortradio"), &QRadioButton::toggled, this, &MainWindow::onfppostsortradioToggled);


    onoutfilecheckboxchanged(false);
    // auto q = newPage->findChild<QPlainTextEdit*>("queryedit");
    // auto cr1 = newPage->findChild<QPlainTextEdit*>("cr1edit");
    // auto cr2 = newPage->findChild<QPlainTextEdit*>("cr2edit");
    // auto cr3 = newPage->findChild<QPlainTextEdit*>("cr3edit");


    logsyntaxhighlightchange( q );
    logsyntaxhighlightchange( cr1 );
    logsyntaxhighlightchange( cr2 );
    logsyntaxhighlightchange( cr3 );

    connect(q, &QPlainTextEdit::cursorPositionChanged, this, &MainWindow::onquerycriteditcursorpositionchanged);
    connect(cr1, &QPlainTextEdit::cursorPositionChanged, this, &MainWindow::onquerycriteditcursorpositionchanged);
    connect(cr2, &QPlainTextEdit::cursorPositionChanged, this, &MainWindow::onquerycriteditcursorpositionchanged);
    connect(cr3, &QPlainTextEdit::cursorPositionChanged, this, &MainWindow::onquerycriteditcursorpositionchanged);

    connect(q, &QPlainTextEdit::textChanged, this, &MainWindow::onquerycritedittextchanged);
    connect(cr1, &QPlainTextEdit::textChanged, this, &MainWindow::onquerycritedittextchanged);
    connect(cr2, &QPlainTextEdit::textChanged, this, &MainWindow::onquerycritedittextchanged);
    connect(cr3, &QPlainTextEdit::textChanged, this, &MainWindow::onquerycritedittextchanged);

    connect(newPage->findChild<QToolButton*>("storedprocedurefilesbutton"), &QToolButton::clicked, this, &MainWindow::onstoredproceduresbuttonClicked);
    connect(newPage->findChild<QToolButton*>("pythonfilesbutton"), &QToolButton::clicked, this, &MainWindow::onpythonbuttonClicked);
    connect(newPage->findChild<QToolButton*>("outfilebutton"), &QToolButton::clicked, this, &MainWindow::onoutfilebuttonClicked);
    connect(newPage->findChild<QToolButton*>("verbositybutton"), &QToolButton::clicked, this, &MainWindow::onverbositybuttonClicked);

    connect(newPage->findChild<QToolButton*>("outfileopenbutton"), &QToolButton::clicked, this, &MainWindow::onoutfileopenbuttonClicked);
    connect( newPage->findChild<QToolButton*>("graphfilesbutton"), &QToolButton::clicked, this, &MainWindow::ongraphfilesbuttonclicked);
    connect( newPage->findChild<QToolButton*>("inlinegraphsbutton"), &QToolButton::clicked, this, &MainWindow::oninlinegraphsbuttonclicked);

    connect(newPage->findChild<QRadioButton*>("fpnotestingradio"), &QRadioButton::clicked, this, &MainWindow::onfpnotestingradioClicked);
    connect(newPage->findChild<QRadioButton*>("fppresortradio"), &QRadioButton::clicked, this, &MainWindow::onfppresortradioClicked);
    connect(newPage->findChild<QRadioButton*>("fppostsortradio"), &QRadioButton::clicked, this, &MainWindow::onfppostsortradioClicked);


    // now copy oldpage values to newpage

    if (duplicate && oldpage) {
        newPage->findChild<QSlider*>("randomizeredgecountslider")->setValue(oldpage->findChild<QSlider*>("randomizeredgecountslider")->value());
        newPage->findChild<QComboBox*>("randomizeredgecountcombobox")->setCurrentText(oldpage->findChild<QComboBox*>("randomizeredgecountcombobox")->currentText());
        newPage->findChild<QComboBox*>("randomizerdimcombobox")->setCurrentText(oldpage->findChild<QComboBox*>("randomizerdimcombobox")->currentText());
        newPage->findChild<QComboBox*>("randomizercountcombobox")->setCurrentText(oldpage->findChild<QComboBox*>("randomizercountcombobox")->currentText());
        newPage->findChild<QComboBox*>("randomizercombobox")->setCurrentText(oldpage->findChild<QComboBox*>("randomizercombobox")->currentText());
        newPage->findChild<QCheckBox*>("randomizercheckbox")->setCheckState(oldpage->findChild<QCheckBox*>("randomizercheckbox")->checkState());
        newPage->findChild<QComboBox*>("graphfilescombo")->setCurrentText(oldpage->findChild<QComboBox*>("graphfilescombo")->currentText());
        newPage->findChild<QCheckBox*>("graphfilescheckbox")->setCheckState(oldpage->findChild<QCheckBox*>("graphfilescheckbox")->checkState());
        newPage->findChild<QComboBox*>("inlinegraphscombo")->setCurrentText(oldpage->findChild<QComboBox*>("inlinegraphscombo")->currentText());
        newPage->findChild<QCheckBox*>("inlinegraphscheckbox")->setCheckState(oldpage->findChild<QCheckBox*>("inlinegraphscheckbox")->checkState());
        newPage->findChild<QComboBox*>("outfilecombo")->setCurrentText(oldpage->findChild<QComboBox*>("outfilecombo")->currentText());
        newPage->findChild<QCheckBox*>("outfilecheckbox")->setCheckState(oldpage->findChild<QCheckBox*>("outfilecheckbox")->checkState());
        newPage->findChild<QCheckBox*>("outpassedcheckbox")->setCheckState(oldpage->findChild<QCheckBox*>("outpassedcheckbox")->checkState());
        newPage->findChild<QCheckBox*>("outoverwritecheckbox")->setCheckState(oldpage->findChild<QCheckBox*>("outoverwritecheckbox")->checkState());

        newPage->findChild<QRadioButton*>("fpnotestingradio")->setChecked(oldpage->findChild<QRadioButton*>("fpnotestingradio")->isChecked());
        newPage->findChild<QRadioButton*>("fppresortradio")->setChecked(oldpage->findChild<QRadioButton*>("fppresortradio")->isChecked());
        newPage->findChild<QRadioButton*>("fppostsortradio")->setChecked(oldpage->findChild<QRadioButton*>("fppostsortradio")->isChecked());
        newPage->findChild<QCheckBox*>("fppassedcheckbox")->setCheckState(oldpage->findChild<QCheckBox*>("fppassedcheckbox")->checkState());
        newPage->findChild<QCheckBox*>("fpsortedcheckbox")->setCheckState(oldpage->findChild<QCheckBox*>("fpsortedcheckbox")->checkState());

        newPage->findChild<QComboBox*>("storedprocedurescombo")->setCurrentText(oldpage->findChild<QComboBox*>("storedprocedurescombo")->currentText());
        newPage->findChild<QComboBox*>("pythoncombo")->setCurrentText(oldpage->findChild<QComboBox*>("pythoncombo")->currentText());
        newPage->findChild<QComboBox*>("verbositycombo")->setCurrentText(oldpage->findChild<QComboBox*>("verbositycombo")->currentText());
        newPage->findChild<QPlainTextEdit*>("commenttextedit")->setPlainText(oldpage->findChild<QPlainTextEdit*>("commenttextedit")->toPlainText());
        q->setPlainText(oldpage->findChild<QPlainTextEdit*>("queryedit")->toPlainText());
        cr1->setPlainText(oldpage->findChild<QPlainTextEdit*>("cr1edit")->toPlainText());
        cr2->setPlainText(oldpage->findChild<QPlainTextEdit*>("cr2edit")->toPlainText());
        cr3->setPlainText(oldpage->findChild<QPlainTextEdit*>("cr3edit")->toPlainText());
        newPage->findChild<QComboBox*>("mtcombobox")->setCurrentText(oldpage->findChild<QComboBox*>("mtcombobox")->currentText());
    }

}


void MainWindow::deleteQueryTab()
{
    int index = ui->querytabs->currentIndex();
    if (ui->querytabs->count() > 1) {
        QWidget* tabWidgetToRemove = ui->querytabs->widget(index);
        ui->querytabs->removeTab(index);
        delete tabWidgetToRemove; // Manually delete the widget
        delete fcbridges[index];
        fcbridges.erase(fcbridges.begin() + index);
    }
}

void MainWindow::runQuery(Ui::MainWindow* ui, QObject* t) {int index = ui->querytabs->currentIndex();fcbridges[index]->runQuery(ui,t);}
void MainWindow::logQuery() {int index = ui->querytabs->currentIndex();fcbridges[index]->logQuery();}
void MainWindow::runandlogQuery(Ui::MainWindow* ui, QObject* t) {int index = ui->querytabs->currentIndex(); fcbridges[index]->runandlogQuery(ui,t);}

void MainWindow::onoutchanged() {
    ui->querytabs->currentWidget()->findChild<QCheckBox*>("outfilecheckbox")->setChecked(true);
}
void MainWindow::onoutfilecheckboxchanged(bool clicked) {
    ui->querytabs->currentWidget()->findChild<QCheckBox*>("outoverwritecheckbox")->setDisabled(!clicked);
    ui->querytabs->currentWidget()->findChild<QCheckBox*>("outpassedcheckbox")->setDisabled(!clicked);
}

void logsyntaxhighlightchange( QPlainTextEdit* textedit ) {
    QTextCursor cursor = textedit->textCursor();
    QTextBlock block = cursor.block();
    BlockData* pi;
    if (block.userData()) {
        pi = static_cast<BlockData*>(block.userData());
    } else
        pi = new BlockData();
    auto t = textedit->toPlainText();

    std::vector<int> nestcurl, nestsquare, nestcurly {};
    pi->parentheses.clear();
    for (int i = 0; i < t.size(); ++i) {
        ParenthesisInfo p;
        p.position = -1;
        if (t.at(i) == '(') {
            p.character = '(';
            nestcurl.push_back(i);
        } else if (t.at(i) == ')') {
            p.character = ')';
            if (!nestcurl.empty()) {
                p.position = nestcurl[nestcurl.size() - 1];
                pi->parentheses[p.position].position = i;
                nestcurl.pop_back();
            }
        } else if (t.at(i) == ']') {
            p.character = ']';
            if (!nestsquare.empty()) {
                p.position = nestsquare[nestsquare.size() - 1];
                pi->parentheses[p.position].position = i;
                nestsquare.pop_back();
            }
        } else if (t.at(i) == '[') {
            p.character = '[';
            nestsquare.push_back(i);
        } else if (t.at(i) == '}') {
            p.character = '}';
            if (!nestcurly.empty()) {
                p.position = nestcurly[nestcurly.size() - 1];
                pi->parentheses[p.position].position = i;
                nestcurly.pop_back();
            }
        } else if (t.at(i) == '{') {
            p.character = '{';
            nestcurly.push_back(i);
        }
        pi->parentheses.push_back(p);
    }
    block.setUserData(static_cast<QTextBlockUserData*>(pi));
}

void doquerytextpositionchanged( const MainWindow* m, QObject* sender) {
    // auto querycritedit = qobject_cast<QPlainTextEdit*>(sender);
    // auto cursor = querycritedit->textCursor();
    // QTextBlock block = cursor.block();
    // int pos = cursor.position();
    // QString text = m->currentqueryedit->toPlainText();
    for (auto h : m->fcbridges[m->currentfcindex]->highlighters) {
        h->rehighlight();
    }
}

void MainWindow::onquerycritedittextchanged() {
    if (!querycritedittextchangedmutex) {
        querycritedittextchangedmutex = true;
        logsyntaxhighlightchange( qobject_cast<QPlainTextEdit*>(sender()) );
        doquerytextpositionchanged(this,sender());
        querycritedittextchangedmutex = false;
    }
}

void MainWindow::onquerycriteditcursorpositionchanged() {
    doquerytextpositionchanged(this,sender());
}

void MainWindow::onQueryTabCurrentChanged( int pos ) {
    currentfcindex = pos;
}

void MainWindow::onlogfilecombocurrenttextchanged() {
    ui->logfileopenbutton->setEnabled(!ui->logfilecombo->currentText().isEmpty());
    ui->LogandRunQueryButton->setEnabled(!ui->logfilecombo->currentText().isEmpty());
    ui->LogQueryButton->setEnabled(!ui->logfilecombo->currentText().isEmpty());
}
void MainWindow::ongraphfilesbuttonclicked() {
    auto fileNames = QFileDialog::getOpenFileNames(this,
                                                    tr("Open graph data file(s)"), // Dialog title
                                                    DEFAULTDIRECTORY.c_str(),     // Default directory
                                                    tr("Graph data files (*.dat *.fcg);;All files (*.*)"));
    if (!fileNames.isEmpty()) {
        auto c = ui->querytabs->currentWidget()->findChild<QComboBox*>("graphfilescombo");
        if (c->currentText() != "")
            c->addItem(c->currentText());
        QStringList out =
            parsesemicolondelimeted(c->currentText(), STRINGDELIMITER);
        for (auto f : fileNames)
            addstring(out,f);
        c->setCurrentText(tosemicolondelimeted(out));
    }

}

void MainWindow::handleinlinegraphsDialogClose(int result) {
    auto qt = ui->querytabs->currentWidget()->findChild<QComboBox*>("inlinegraphscombo");
    QStringList ss {};
    auto igW = inlinegraphsDialog->findChild<QWidget*>("inlinegraphswidget");

    if (result == QDialog::Accepted) {
        for (int i = 0; i < igW->children().size(); i++) {
            if (auto te = dynamic_cast<QPlainTextEdit*>(igW->children().at(i)))
                ss.push_back(te->toPlainText());
        }
        auto t = tosemicolondelimeted(ss);
        qt->addItem(t);
        qt->setCurrentText(t);
    }
    delete igW->layout();
    while (igW->children().size() > 0) {
        delete igW->children().at(0);
    }
}



void MainWindow::oninlinegraphsbuttonclicked() {
    if (!inlinegraphsDialog) {
        inlinegraphsDialog = new InlineGraphsDialog(this);
        connect(inlinegraphsDialog, &QDialog::finished, this, &MainWindow::handleinlinegraphsDialogClose);
    }

    auto qt = ui->querytabs->currentWidget()->findChild<QComboBox*>("inlinegraphscombo");
    auto ss = parsesemicolondelimeted(qt->currentText(), STRINGDELIMITER);
    // auto igW = inlinegraphsDialog->findChild<QWidget*>("inlinegraphswidget");

    // igW->layout()->setAlignment(Qt::AlignVCenter);
    for (auto s : ss)
        inlinegraphsDialog->add(s.toStdString());

    inlinegraphsDialog->show();
}


void MainWindow::onmovequerybuttonClicked() {
    auto selected = ui->scripttree->currentItem();
    if (selected != nullptr) {
        if (selected->parent() != nullptr) {
            addNewQueryTab();
            auto s = selected->data(1,Qt::DisplayRole).toString().toStdString();
            // std::cout << s << std::endl;
            auto commenttext = selected->data(0,Qt::DisplayRole).toString();
            if (commenttext.size() > 0)
                if (commenttext[0] == "#")
                    commenttext.removeFirst();
            while (commenttext.size() > 0 && commenttext[0] == " ")
                commenttext.removeFirst();

            ui->querytabs->currentWidget()->findChild<QPlainTextEdit*>("commenttextedit")->setPlainText(commenttext);
            fcbridges[fcbridges.size()-1]->fc.reverseparse(s);
            fcbridges[fcbridges.size()-1]->passparameterstowidgets();
            currentqueryedit = ui->querytabs->currentWidget()->findChild<QPlainTextEdit*>("queryedit");
            currentcr1edit = ui->querytabs->currentWidget()->findChild<QPlainTextEdit*>("cr1edit");
            currentcr2edit = ui->querytabs->currentWidget()->findChild<QPlainTextEdit*>("cr2edit");
            currentcr3edit = ui->querytabs->currentWidget()->findChild<QPlainTextEdit*>("cr3edit");

            logsyntaxhighlightchange(currentqueryedit);
            logsyntaxhighlightchange(currentcr1edit);
            logsyntaxhighlightchange(currentcr2edit);
            logsyntaxhighlightchange(currentcr3edit);

        }
    }

}