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

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void onActionNew();
    void onActionOpen();
    void onActionExport();
    void onActionExportSingle();

    void onAddGroup();
    void onAddTable();
    void onDeleteSelected();
    void onDuplicateTable();
    void onRename();

    void onCopy();
    void onPaste();

    void onTreeSelectionChanged();
    void onActiveTableChanged(Table *table);

private:
    void setupShortcuts();
    void setupConnections();
    void updateStatusBar();

    bool maybeSave();

    void importFile(const QString &filePath);
    QStringList supportedFormats() const;

    Ui::MainWindow *ui;
    Document *m_document;
    ProjectTreeModel *m_treeModel;
    TreeContextMenu *m_contextMenu;
    Table *m_connectedTable = nullptr;
};

#endif // MAINWINDOW_H
