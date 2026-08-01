#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QCloseEvent>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QInputDialog>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QMimeData>
#include <QShortcut>
#include <QStatusBar>
#include <QUrl>

#include "core/document.h"
#include "core/group.h"
#include "core/layoutlockmanager.h"
#include "core/table.h"
#include "core/tablemodel.h"
#include "io/fileparser.h"
#include "io/fileexporter.h"
#include "io/schemaparser.h"
#include "io/schemaregistry.h"
#include "widget/projecttreemodel.h"
#include "widget/tableframe.h"
#include "widget/treecontextmenu.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , m_document(new Document(this))
    , m_treeModel(new ProjectTreeModel(this))
    , m_contextMenu(nullptr)
    , m_lockManager(new LayoutLockManager(m_document, this))
{
    ui->setupUi(this);
    setAcceptDrops(true);

    m_treeModel->setDocument(m_document);

    ui->viewTableTree->setModel(m_treeModel);
    ui->viewTableTree->setEditTriggers(
        QAbstractItemView::DoubleClicked | QAbstractItemView::SelectedClicked);
    ui->viewTableTree->setHeaderHidden(false);

    m_contextMenu = new TreeContextMenu(ui->viewTableTree, m_treeModel, this);

    auto *treeDel = new QShortcut(QKeySequence::Delete, ui->viewTableTree);
    treeDel->setContext(Qt::WidgetWithChildrenShortcut);
    connect(treeDel, &QShortcut::activated,
            this, &MainWindow::onDeleteSelected);

    setupShortcuts();
    setupConnections();

    onActiveTableChanged(nullptr);

    statusBar()->showMessage(tr("Ready"));
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (maybeSave())
        event->accept();
    else
        event->ignore();
}

void MainWindow::dragEnterEvent(QDragEnterEvent *event)
{
    if (event->mimeData()->hasUrls()) {
        const auto urls = event->mimeData()->urls();
        for (const QUrl &url : urls) {
            if (url.isLocalFile()) {
                QString suffix = QFileInfo(url.toLocalFile()).suffix().toLower();
                if (suffix == QStringLiteral("csv")
                    || suffix == QStringLiteral("tsv")
                    || suffix == QStringLiteral("tab")
                    || suffix == QStringLiteral("xtsv")
                    || suffix == QStringLiteral("xlsx")) {
                    event->acceptProposedAction();
                    return;
                }
            }
        }
    }
}

void MainWindow::dropEvent(QDropEvent *event)
{
    const auto urls = event->mimeData()->urls();
    for (const QUrl &url : urls) {
        if (url.isLocalFile())
            importFile(url.toLocalFile());
    }
}

void MainWindow::setupShortcuts()
{
    ui->actionNew->setShortcut(QKeySequence::New);
    ui->actionOpen->setShortcut(QKeySequence::Open);
    ui->actionSave->setShortcut(QKeySequence::Save);
    ui->actionExportSingle->setShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_S));
    ui->actionExit->setShortcut(QKeySequence::Quit);

    ui->actionCopy->setShortcut(QKeySequence::Copy);
    ui->actionPaste->setShortcut(QKeySequence::Paste);

    ui->actionDelete->setShortcut(QKeySequence());
    ui->actionDuplicateTable->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_D));
    ui->actionRename->setShortcut(QKeySequence(Qt::Key_F2));
}

void MainWindow::setupConnections()
{
    connect(ui->actionNew, &QAction::triggered,
            this, &MainWindow::onActionNew);
    connect(ui->actionOpen, &QAction::triggered,
            this, &MainWindow::onActionOpen);
    connect(ui->actionImportWithSchema, &QAction::triggered,
            this, &MainWindow::onActionImportWithSchema);
    connect(ui->actionSave, &QAction::triggered,
            this, &MainWindow::onActionExport);
    connect(ui->actionExportSingle, &QAction::triggered,
            this, &MainWindow::onActionExportSingle);
    connect(ui->actionExit, &QAction::triggered,
            this, &QWidget::close);

    connect(ui->actionCopy, &QAction::triggered,
            this, &MainWindow::onCopy);
    connect(ui->actionPaste, &QAction::triggered,
            this, &MainWindow::onPaste);

    connect(ui->actionAddGroup, &QAction::triggered,
            this, &MainWindow::onAddGroup);
    connect(ui->actionAddTable, &QAction::triggered,
            this, &MainWindow::onAddTable);
    connect(ui->actionDelete, &QAction::triggered,
            this, &MainWindow::onDeleteSelected);
    connect(ui->actionDuplicateTable, &QAction::triggered,
            this, &MainWindow::onDuplicateTable);
    connect(ui->actionRename, &QAction::triggered,
            this, &MainWindow::onRename);

    connect(ui->buttonTableAdd, &QPushButton::clicked,
            this, &MainWindow::onAddButtonClicked);
    connect(ui->buttonTableDelete, &QPushButton::clicked,
            this, &MainWindow::onDeleteSelected);
    connect(ui->buttonTableDuplicate, &QPushButton::clicked,
            this, &MainWindow::onDuplicateTable);

    connect(ui->viewTableTree->selectionModel(),
            &QItemSelectionModel::selectionChanged,
            this, &MainWindow::onTreeSelectionChanged);

    connect(m_document, &Document::activeTableChanged,
            this, &MainWindow::onActiveTableChanged);

    connect(m_treeModel, &ProjectTreeModel::groupInsertComplete,
            this, [this](int index) {
        QModelIndex idx = m_treeModel->index(index, 0, QModelIndex());
        ui->viewTableTree->expand(idx);
    });

    connect(m_contextMenu, &TreeContextMenu::addGroupRequested,
            this, &MainWindow::onAddGroup);
    connect(m_contextMenu, &TreeContextMenu::addTableRequested,
            this, &MainWindow::onAddTable);
    connect(m_contextMenu, &TreeContextMenu::deleteRequested,
            this, &MainWindow::onDeleteSelected);
    connect(m_contextMenu, &TreeContextMenu::duplicateTableRequested,
            this, &MainWindow::onDuplicateTable);
    connect(m_contextMenu, &TreeContextMenu::renameRequested,
            this, &MainWindow::onRename);
    connect(m_contextMenu, &TreeContextMenu::exportSingleRequested,
            this, &MainWindow::onActionExportSingle);

    connect(ui->actionAbout_TabTab, &QAction::triggered,
            this, [this]() {
        QMessageBox::about(this, tr("About TabTab"),
                           tr("<h3>TabTab v%1</h3>"
                              "<p>A table-to-table converter supporting CSV, TSV, "
                              "XTSV, and XLSX formats.</p>"
                              "<p>Licensed under GNU GPLv3.</p>")
                               .arg(QStringLiteral(APP_VERSION)));
    });

    connect(ui->actionLockLayout, &QAction::toggled,
            this, &MainWindow::onLockLayoutToggled);
    connect(ui->buttonTableLockLayout, &QPushButton::toggled,
            this, &MainWindow::onLockLayoutToggled);

    connect(m_lockManager, &LayoutLockManager::lockedChanged,
            this, &MainWindow::updateStatusBar);
}

bool MainWindow::maybeSave()
{
    if (!m_document->hasModified())
        return true;

    auto result = QMessageBox::warning(
        this, tr("Unsaved Changes"),
        tr("There are modified tables. Do you want to discard changes?"),
        QMessageBox::Discard | QMessageBox::Cancel,
        QMessageBox::Cancel);

    return result == QMessageBox::Discard;
}

void MainWindow::onActionNew()
{
    if (!maybeSave())
        return;

    m_clearing = true;
    m_treeModel->setDocument(nullptr);
    m_document->clear();
    m_treeModel->setDocument(m_document);
    m_clearing = false;

    updateStatusBar();
    statusBar()->showMessage(tr("Ready"), 3000);
}

void MainWindow::onActionOpen()
{
    QStringList formats = supportedFormats();
    QString filter = tr("All Supported Formats (%1)")
                         .arg(formats.join(QLatin1Char(' ')));
    filter += QStringLiteral(";;") + tr("CSV Files (*.csv)");
    filter += QStringLiteral(";;") + tr("TSV Files (*.tsv *.tab)");
    filter += QStringLiteral(";;") + tr("XTSV Files (*.xtsv)");
    filter += QStringLiteral(";;") + tr("Excel Files (*.xlsx)");
    filter += QStringLiteral(";;") + tr("All Files (*)");

    QStringList files = QFileDialog::getOpenFileNames(
        this, tr("Import Table File"), QString(), filter);

    for (const QString &filePath : files)
        importFile(filePath);
}

ParseResult MainWindow::resolveMultiSheetImport(SchemaParser *parser,
                                                  const QString &filePath,
                                                  const ParseResult &initial)
{
    if (!initial.document || !parser)
        return {};

    if (!initial.hasMultipleValid())
        return initial;

    QStringList choices;
    choices.append(tr("First valid sheet (%1)").arg(initial.validSheetNames.first()));
    for (const QString &sn : initial.validSheetNames)
        choices.append(tr("Sheet: %1").arg(sn));
    choices.append(tr("All sheets (independent subsections)"));
    choices.append(tr("All sheets (merge by measurement type)"));

    bool ok = false;
    QString sel = QInputDialog::getItem(
        this, tr("Multiple Valid Sheets Found"),
        tr("File contains %1 valid sheet(s). Choose how to import:\n\nSkipped: %2 sheet(s)")
            .arg(initial.validSheetNames.size())
            .arg(initial.skippedSheetNames.size()),
        choices, 0, false, &ok);

    if (!ok)
        return {};

    int idx = choices.indexOf(sel);
    MergeMode effectiveMode = MergeMode::MergeNone;
    QString chosenSheet;

    if (idx == 0) {
        return initial;
    } else if (idx <= initial.validSheetNames.size()) {
        chosenSheet = initial.validSheetNames[idx - 1];
    } else if (idx == initial.validSheetNames.size() + 1) {
        effectiveMode = MergeMode::MergeIndependent;
    } else {
        effectiveMode = MergeMode::MergeByType;
    }

    return parser->parse(filePath, effectiveMode, chosenSheet);
}

void MainWindow::onActionImportWithSchema()
{
    QList<SchemaParser *> parsers = SchemaRegistry::instance().parsers();
    if (parsers.isEmpty()) {
        QMessageBox::information(this, tr("Import with Schema"),
                                 tr("No instrument schema parsers are available."));
        return;
    }

    QStringList names;
    for (SchemaParser *p : parsers)
        names.append(p->schemaName());

    bool ok = false;
    QString choice = QInputDialog::getItem(this, tr("Import with Schema"),
                                           tr("Select the instrument format:"),
                                           names, 0, false, &ok);
    if (!ok || choice.isEmpty())
        return;

    SchemaParser *parser = nullptr;
    for (SchemaParser *p : parsers) {
        if (p->schemaName() == choice) {
            parser = p;
            break;
        }
    }
    if (!parser)
        return;

    QStringList exts = parser->supportedExtensions();
    QStringList filters;
    for (const QString &ext : exts)
        filters.append(QStringLiteral("*.") + ext);

    QString filter = tr("%1 Files (%2)")
                         .arg(parser->schemaName(), filters.join(QLatin1Char(' ')));
    filter += QStringLiteral(";;") + tr("All Files (*)");

    QString filePath = QFileDialog::getOpenFileName(
        this, tr("Import %1 File").arg(parser->schemaName()), QString(), filter);

    if (filePath.isEmpty())
        return;

    ParseResult result = parser->parse(filePath, MergeMode::MergeNone);

    if (!result.document || result.document->groupCount() == 0) {
        QMessageBox::warning(this, tr("Import Error"),
                             tr("Failed to parse file with schema %1:\n%2")
                                 .arg(parser->schemaName(), filePath));
        delete result.document;
        return;
    }

    if (result.hasMultipleValid()) {
        ParseResult chosen = resolveMultiSheetImport(parser, filePath, result);
        if (!chosen.document) {
            delete result.document;
            return;
        }
        if (chosen.document != result.document) {
            delete result.document;
            result = chosen;
        }
    } else if (!result.document || result.document->groupCount() == 0) {
        QMessageBox::warning(this, tr("Import Error"),
                             tr("Failed to parse file with schema %1:\n%2")
                                 .arg(parser->schemaName(), filePath));
        delete result.document;
        return;
    }

    // Show summary of skipped/warnings
    QString summary;
    if (!result.skippedSheetNames.isEmpty()) {
        summary += tr("Skipped sheets:\n");
        for (int i = 0; i < result.skippedSheetNames.size(); ++i)
            summary += tr("  \u2022 %1 \u2014 %2\n")
                           .arg(result.skippedSheetNames[i], result.skipReasons.value(i));
    }
    if (!result.warnings.isEmpty()) {
        if (!summary.isEmpty()) summary += QLatin1Char('\n');
        summary += tr("Warnings:\n");
        for (const QString &w : result.warnings)
            summary += QStringLiteral("  \u2022 %1\n").arg(w);
    }
    if (!summary.isEmpty())
        QMessageBox::information(this, tr("Import Summary"), summary);

    // Transfer groups
    while (result.document->groupCount() > 0) {
        Group *g = result.document->takeGroup(0);
        m_document->addGroup(g);
    }
    delete result.document;

    // Select first table
    Table *firstTable = nullptr;
    for (int gi = 0; gi < m_document->groupCount() && !firstTable; ++gi) {
        if (m_document->group(gi)->tableCount() > 0)
            firstTable = m_document->group(gi)->table(0);
    }
    if (firstTable)
        m_document->setActiveTable(firstTable);

    for (int gi = 0; gi < m_document->groupCount(); ++gi) {
        QModelIndex idx = m_treeModel->index(gi, 0);
        ui->viewTableTree->expand(idx);
    }

    updateStatusBar();
}

void MainWindow::importFile(const QString &filePath)
{
    SchemaParser *schemaParser = SchemaRegistry::instance().findForFile(filePath);
    if (schemaParser) {
        ParseResult result = schemaParser->parse(filePath, MergeMode::MergeNone);
        if (!result.document || result.document->groupCount() == 0) {
            QMessageBox::warning(this, tr("Import Error"),
                                 tr("Failed to parse file: %1").arg(filePath));
            delete result.document;
            return;
        }

        int tableCount = 0;
        for (int gi = 0; gi < result.document->groupCount(); ++gi)
            tableCount += result.document->group(gi)->tableCount();

        if (result.hasMultipleValid()) {
            ParseResult chosen = resolveMultiSheetImport(schemaParser, filePath, result);
            if (!chosen.document) {
                delete result.document;
                return;
            }
            if (chosen.document != result.document) {
                delete result.document;
                result = chosen;
            }
        } else if (!result.skippedSheetNames.isEmpty() || !result.warnings.isEmpty()) {
            QString msg;
            if (!result.skippedSheetNames.isEmpty()) {
                msg += tr("Skipped sheets:\n");
                for (int i = 0; i < result.skippedSheetNames.size(); ++i)
                    msg += tr("  \u2022 %1 \u2014 %2\n")
                               .arg(result.skippedSheetNames[i], result.skipReasons.value(i));
            }
            if (!result.warnings.isEmpty()) {
                if (!msg.isEmpty()) msg += QLatin1Char('\n');
                msg += tr("Warnings:\n");
                for (const QString &w : result.warnings)
                    msg += QStringLiteral("  \u2022 %1\n").arg(w);
            }
            if (!msg.isEmpty())
                QMessageBox::information(this, tr("Import Summary"), msg);
        }

        while (result.document->groupCount() > 0) {
            Group *g = result.document->takeGroup(0);
            m_document->addGroup(g);
        }
        delete result.document;

        // Set active table from first group with tables
        Table *firstTable = nullptr;
        for (int gi = 0; gi < m_document->groupCount() && !firstTable; ++gi) {
            if (m_document->group(gi)->tableCount() > 0)
                firstTable = m_document->group(gi)->table(0);
        }
        if (firstTable) {
            m_document->setActiveTable(firstTable);
            QModelIndex idx = m_treeModel->index(0, 0);
            ui->viewTableTree->expand(idx);
        }

        updateStatusBar();
        return;
    }

    FileFormat format = FileParser::detectFormat(filePath);
    if (format == FileFormat::Unknown) {
        QMessageBox::warning(this, tr("Import Error"),
                             tr("Unrecognized file format: %1").arg(filePath));
        return;
    }

    QScopedPointer<FileParser> parser(FileParser::createForFormat(format));
    if (!parser) {
        QMessageBox::warning(this, tr("Import Error"),
                             tr("No parser available for this format."));
        return;
    }

    QVector<Group *> groups = parser->parse(filePath);
    if (groups.isEmpty()) {
        QMessageBox::warning(this, tr("Import Error"),
                             tr("Failed to parse file: %1").arg(filePath));
        return;
    }

    for (Group *group : groups) {
        m_document->addGroup(group);

        for (int i = 0; i < group->tableCount(); ++i) {
            Table *t = group->table(i);
            if (!t->sourceFilePath().isEmpty())
                t->setSourceFilePath(filePath);
        }
    }

    if (groups.first()->tableCount() > 0)
        m_document->setActiveTable(groups.first()->table(0));

    for (int gi = 0; gi < m_document->groupCount(); ++gi) {
        Group *g = m_document->group(gi);
        int n = g->tableCount();
        if (n > 1 && n < 10) {
            QModelIndex idx = m_treeModel->index(gi, 0, QModelIndex());
            ui->viewTableTree->expand(idx);
        }
    }

    updateStatusBar();
}

void MainWindow::onActionExport()
{
    if (m_document->groupCount() == 0)
        return;

    bool hasAnyTable = false;
    for (int i = 0; i < m_document->groupCount(); ++i) {
        if (m_document->group(i)->tableCount() > 0) {
            hasAnyTable = true;
            break;
        }
    }
    if (!hasAnyTable) {
        QMessageBox::information(this, tr("Export"),
                                 tr("No tables to export."));
        return;
    }

    QString filter = tr("XTSV Files (*.xtsv);;Excel Files (*.xlsx)");
    QString selectedFilter;
    QString filePath = QFileDialog::getSaveFileName(
        this, tr("Export All Tables"), QString(), filter, &selectedFilter);

    if (filePath.isEmpty())
        return;

    if (FileParser::detectFormat(filePath) == FileFormat::Unknown) {
        int l = selectedFilter.lastIndexOf('*');
        int r = selectedFilter.indexOf(')', l);
        if (l >= 0 && r > l)
            filePath += selectedFilter.mid(l + 1, r - l - 1);
    }

    FileFormat format = FileParser::detectFormat(filePath);
    if (format == FileFormat::Unknown) {
        QMessageBox::warning(this, tr("Export Error"),
                             tr("Unrecognized file extension. "
                                "Please use .xtsv or .xlsx for exporting all tables."));
        return;
    }

    QScopedPointer<FileExporter> exporter(FileExporter::createForFormat(format));
    if (!exporter)
        return;

    if (!exporter->exportDocument(m_document, filePath)) {
        QMessageBox::warning(this, tr("Export Error"),
                             tr("Failed to export document to: %1").arg(filePath));
        return;
    }

    for (int gi = 0; gi < m_document->groupCount(); ++gi) {
        Group *g = m_document->group(gi);
        for (int ti = 0; ti < g->tableCount(); ++ti)
            g->table(ti)->setModified(false);
    }

    updateStatusBar();
}

void MainWindow::onActionExportSingle()
{
    Table *table = m_document->activeTable();
    if (!table) {
        QMessageBox::information(this, tr("Export Single Table"),
                                 tr("No table selected."));
        return;
    }

    QString filter = tr("CSV Files (*.csv);;TSV Files (*.tsv);;"
                        "XTSV Files (*.xtsv);;Excel Files (*.xlsx)");
    QString selectedFilter;
    QString filePath = QFileDialog::getSaveFileName(
        this, tr("Export Single Table"), table->name(), filter, &selectedFilter);

    if (filePath.isEmpty())
        return;

    if (FileParser::detectFormat(filePath) == FileFormat::Unknown) {
        int l = selectedFilter.lastIndexOf('*');
        int r = selectedFilter.indexOf(')', l);
        if (l >= 0 && r > l)
            filePath += selectedFilter.mid(l + 1, r - l - 1);
    }

    FileFormat format = FileParser::detectFormat(filePath);
    if (format == FileFormat::Unknown) {
        QMessageBox::warning(this, tr("Export Error"),
                             tr("Unrecognized file extension."));
        return;
    }

    QScopedPointer<FileExporter> exporter(FileExporter::createForFormat(format));
    if (!exporter)
        return;

    if (exporter->exportTable(table, filePath)) {
        table->setSourceFilePath(filePath);
        table->setImportFormat(QFileInfo(filePath).suffix().toUpper());
        table->setModified(false);
        updateStatusBar();
    } else {
        QMessageBox::warning(this, tr("Export Error"),
                             tr("Failed to export to: %1").arg(filePath));
    }
}

void MainWindow::onAddGroup()
{
    int count = 1;
    QString name = tr("Group %1").arg(count);
    for (int i = 0; i < m_document->groupCount(); ++i) {
        if (m_document->group(i)->name() == name) {
            ++count;
            name = tr("Group %1").arg(count);
            i = -1;
        }
    }

    auto *group = new Group(name);
    m_document->addGroup(group);
    updateStatusBar();
}

void MainWindow::onAddTable()
{
    QModelIndex current = ui->viewTableTree->currentIndex();
    Group *targetGroup = nullptr;

    if (current.isValid()) {
        auto *obj = static_cast<QObject *>(current.internalPointer());
        if (auto *g = qobject_cast<Group *>(obj)) {
            if (!g->isKeyValue())
                targetGroup = g;
        } else if (qobject_cast<Table *>(obj)) {
            QModelIndex parentIdx = m_treeModel->parent(current);
            if (parentIdx.isValid())
                targetGroup = static_cast<Group *>(parentIdx.internalPointer());
        }
    }

    if (!targetGroup || targetGroup->isKeyValue()) {
        targetGroup = nullptr;
        for (int i = m_document->groupCount() - 1; i >= 0; --i) {
            Group *g = m_document->group(i);
            if (g && !g->isKeyValue() && g->tableCount() > 0) {
                targetGroup = g;
                break;
            }
        }
    }

    if (!targetGroup) {
        if (m_document->groupCount() == 0) {
            auto *g = new Group(tr("Group 1"));
            m_document->addGroup(g);
            targetGroup = g;
        } else {
            Group *last = m_document->group(m_document->groupCount() - 1);
            if (last->isKeyValue()) {
                auto *g = new Group(tr("Group 1"));
                m_document->addGroup(g);
                targetGroup = g;
            } else {
                targetGroup = last;
            }
        }
    }

    int count = 1;
    QString name = tr("Table %1").arg(count);
    for (int i = 0; i < targetGroup->tableCount(); ++i) {
        if (targetGroup->table(i)->name() == name) {
            ++count;
            name = tr("Table %1").arg(count);
            i = -1;
        }
    }

    auto *table = new Table(name);
    table->model()->setDimensions(5, 5);
    targetGroup->addTable(table);
    m_document->setActiveTable(table);
    table->setModified(false);

    updateStatusBar();
}

void MainWindow::onAddMetaData()
{
    bool okName = false;
    QString name = QInputDialog::getText(
        this, tr("Add Meta-Data Entry"), tr("Name:"),
        QLineEdit::Normal, QString(), &okName);
    if (!okName || name.isEmpty())
        return;

    bool okValue = false;
    QString value = QInputDialog::getText(
        this, tr("Add Meta-Data Entry"), tr("Value:"),
        QLineEdit::Normal, QString(), &okValue);
    if (!okValue)
        return;

    auto *group = new Group(name);
    group->setValue(value);

    int insertAt = 0;
    while (insertAt < m_document->groupCount()
           && m_document->group(insertAt)->isKeyValue())
        ++insertAt;

    m_document->insertGroup(insertAt, group);
    updateStatusBar();
}

void MainWindow::onAddButtonClicked()
{
    QMenu menu;

    QAction *actionTable = menu.addAction(tr("Add Table"));
    connect(actionTable, &QAction::triggered, this, &MainWindow::onAddTable);

    QAction *actionGroup = menu.addAction(tr("Add Group"));
    connect(actionGroup, &QAction::triggered, this, &MainWindow::onAddGroup);

    menu.addSeparator();

    QAction *actionMetaData = menu.addAction(tr("Add Metadata"));
    connect(actionMetaData, &QAction::triggered, this, &MainWindow::onAddMetaData);

    menu.exec(ui->buttonTableAdd->mapToGlobal(
        QPoint(0, ui->buttonTableAdd->height())));
}

void MainWindow::onDeleteSelected()
{
    QModelIndex current = ui->viewTableTree->currentIndex();
    if (!current.isValid())
        return;

    auto *obj = static_cast<QObject *>(current.internalPointer());

    if (auto *group = qobject_cast<Group *>(obj)) {
        if (group->tableCount() > 0) {
            auto result = QMessageBox::question(
                this, tr("Delete Group"),
                tr("Delete group \"%1\" and all %2 table(s) it contains?")
                    .arg(group->name()).arg(group->tableCount()));
            if (result != QMessageBox::Yes)
                return;
        }
        m_document->removeGroup(group);
    } else if (auto *table = qobject_cast<Table *>(obj)) {
        Group *parentGroup = nullptr;
        QModelIndex parentIdx = m_treeModel->parent(current);
        if (parentIdx.isValid())
            parentGroup = static_cast<Group *>(parentIdx.internalPointer());
        if (parentGroup)
            parentGroup->removeTable(table);
    }

    updateStatusBar();
}

void MainWindow::onDuplicateTable()
{
    QModelIndex current = ui->viewTableTree->currentIndex();
    if (!current.isValid())
        return;

    auto *obj = static_cast<QObject *>(current.internalPointer());
    Table *table = qobject_cast<Table *>(obj);
    if (!table)
        return;

    QModelIndex parentIdx = m_treeModel->parent(current);
    if (!parentIdx.isValid())
        return;

    auto *parentGroup = static_cast<Group *>(parentIdx.internalPointer());
    if (!parentGroup)
        return;

    int srcIndex = parentGroup->indexOf(table);
    Table *newTable = m_document->duplicateTable(parentGroup, srcIndex);
    if (newTable)
        m_document->setActiveTable(newTable);

    updateStatusBar();
}

void MainWindow::onRename()
{
    QModelIndex current = ui->viewTableTree->currentIndex();
    if (!current.isValid())
        return;

    ui->viewTableTree->edit(current);
}

void MainWindow::onCopy()
{
    auto *frame = qobject_cast<TableFrame *>(ui->frameTable);
    if (frame)
        frame->copySelection();
}

void MainWindow::onPaste()
{
    auto *frame = qobject_cast<TableFrame *>(ui->frameTable);
    if (frame)
        frame->pasteFromClipboard();
}

void MainWindow::onTreeSelectionChanged()
{
    if (m_clearing)
        return;

    QModelIndex current = ui->viewTableTree->currentIndex();
    if (!current.isValid())
        return;

    Table *table = m_treeModel->tableForIndex(current);
    if (table)
        m_document->setActiveTable(table);
}

void MainWindow::onActiveTableChanged(Table *table)
{
    if (m_connectedTable) {
        disconnect(m_connectedTable, &Table::modifiedChanged,
                   this, &MainWindow::updateStatusBar);
        disconnect(m_connectedTable, &Table::nameChanged,
                   this, &MainWindow::updateStatusBar);
        m_connectedTable = nullptr;
    }

    auto *frame = qobject_cast<TableFrame *>(ui->frameTable);
    if (!frame)
        return;

    if (table) {
        frame->setTableModel(table->model());
        connect(table, &Table::modifiedChanged,
                this, &MainWindow::updateStatusBar);
        connect(table, &Table::nameChanged,
                this, &MainWindow::updateStatusBar);
        m_connectedTable = table;
    } else {
        frame->setTableModel(nullptr);
    }

    ui->buttonTableDelete->setEnabled(table != nullptr);
    ui->buttonTableDuplicate->setEnabled(table != nullptr);

    updateStatusBar();
}

void MainWindow::onLockLayoutToggled(bool checked)
{
    if (m_syncingLockState)
        return;
    m_syncingLockState = true;

    ui->actionLockLayout->setChecked(checked);
    ui->buttonTableLockLayout->setChecked(checked);
    m_lockManager->setLocked(checked);

    if (m_lockManager->isLocked() != checked) {
        ui->actionLockLayout->setChecked(false);
        ui->buttonTableLockLayout->setChecked(false);
    }

    m_syncingLockState = false;
}

void MainWindow::updateStatusBar()
{
    Table *table = m_document->activeTable();
    int groupCount = m_document->groupCount();

    QString title = QStringLiteral("TabTab");
    if (m_document->hasModified())
        title += tr(" *");

    int tableCount = 0;
    for (int i = 0; i < groupCount; ++i)
        tableCount += m_document->group(i)->tableCount();

    if (groupCount > 0)
        title += tr(" — %1 group(s), %2 table(s)").arg(groupCount).arg(tableCount);

    setWindowTitle(title);

    if (!table) {
        QString msg = tr("No table selected");
        if (m_lockManager->isLocked())
            msg += tr(" [Layout: Locked]");
        statusBar()->showMessage(msg);
        return;
    }

    int rows = table->model()->rowCount();
    int cols = table->model()->columnCount();
    QString msg = tr("%1: %2 \u00D7 %3")
                      .arg(table->name())
                      .arg(rows)
                      .arg(cols);

    if (table->isModified())
        msg += tr(" [Modified]");

    if (m_lockManager->isLocked())
        msg += tr(" [Layout: Locked]");

    statusBar()->showMessage(msg);
}

QStringList MainWindow::supportedFormats() const
{
    return {QStringLiteral("*.csv"),
            QStringLiteral("*.tsv"),
            QStringLiteral("*.tab"),
            QStringLiteral("*.xtsv"),
            QStringLiteral("*.xlsx")};
}
