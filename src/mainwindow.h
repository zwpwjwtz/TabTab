#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class Document;
class Group;
class Table;
class ProjectTreeModel;
class TreeContextMenu;
class LayoutLockManager;
class SchemaParser;
struct ParseResult;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    void importFile(const QString &filePath);

protected:
    void closeEvent(QCloseEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private slots:
    void onActionNew();
    void onActionOpen();
    void onActionImportWithSchema();
    void onActionExport();
    void onActionExportSingle();

    void onAddGroup();
    void onAddTable();
    void onAddMetaData();
    void onAddButtonClicked();
    void onDeleteSelected();
    void onDuplicateTable();
    void onRename();

    void onCopy();
    void onPaste();

    void onTreeSelectionChanged();
    void onActiveTableChanged(Table *table);
    void onLockLayoutToggled(bool checked);

private:
    void setupShortcuts();
    void setupConnections();
    void updateStatusBar();

    bool maybeSave();

    ParseResult resolveMultiSheetImport(SchemaParser *parser, const QString &filePath,
                                         const ParseResult &initial);
    QStringList supportedFormats() const;

    Ui::MainWindow *ui;
    Document *m_document;
    ProjectTreeModel *m_treeModel;
    TreeContextMenu *m_contextMenu;
    LayoutLockManager *m_lockManager;
    Table *m_connectedTable = nullptr;
    bool m_syncingLockState = false;
    bool m_clearing = false;
};

#endif // MAINWINDOW_H
