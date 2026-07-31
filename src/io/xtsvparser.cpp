#include "xtsvparser.h"

#include <QFile>
#include <QFileInfo>
#include <QTextStream>

#include "core/celldata.h"
#include "core/group.h"
#include "core/table.h"
#include "core/tablemodel.h"

QVector<Group *> XtsvParser::parse(const QString &filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return {};

    QTextStream stream(&file);

    QVector<Group *> groups;
    QMap<QString, Group *> groupMap;

    Group *currentGroup = nullptr;
    Table *currentTable = nullptr;
    TableModel *currentModel = nullptr;
    int currentRow = 0;

    auto finalizeTable = [&]() {
        if (currentTable && currentModel && currentRow > 0) {
            currentTable->setModified(false);
        }
        currentTable = nullptr;
        currentModel = nullptr;
        currentRow = 0;
    };

    while (!stream.atEnd()) {
        QString rawLine = stream.readLine();

        if (rawLine.trimmed().isEmpty()) {
            finalizeTable();
            continue;
        }

        QStringList cells = rawLine.split(QLatin1Char('\t'));

        if (currentTable) {
            QString rowName = cells.value(0);
            QStringList dataCells;
            for (int i = 1; i < cells.size(); ++i)
                dataCells.append(cells.value(i));

            int cols = qMax(currentModel->columnCount(), dataCells.size());
            if (cols == 0)
                cols = 1;

            currentModel->setDimensions(currentRow + 1, cols);

            QStringList rowHeaders = currentModel->rowHeaders();
            while (rowHeaders.size() <= currentRow)
                rowHeaders.append(QString());
            rowHeaders[currentRow] = rowName;
            currentModel->setRowHeaders(rowHeaders);

            for (int c = 0; c < cols; ++c) {
                if (c < dataCells.size() && !dataCells[c].isEmpty())
                    currentModel->setCellAt(currentRow, c, CellData::parse(dataCells[c]));
            }

            ++currentRow;
            continue;
        }

        while (!cells.isEmpty() && cells.last().isEmpty())
            cells.removeLast();

        if (cells.isEmpty())
            continue;

        if (cells.size() == 1) {
            finalizeTable();
            QString name = cells[0];
            if (groupMap.contains(name)) {
                currentGroup = groupMap[name];
            } else {
                currentGroup = new Group(name);
                groups.append(currentGroup);
                groupMap[name] = currentGroup;
            }
            continue;
        }

        if (cells.size() == 2) {
            finalizeTable();
            QString name = cells[0];
            QString value = cells[1];

            auto *kvGroup = new Group(name);
            kvGroup->setValue(value);
            groups.append(kvGroup);
            groupMap[name] = kvGroup;
            currentGroup = nullptr;
            continue;
        }

        {
            if (!currentGroup) {
                currentGroup = new Group(QFileInfo(filePath).completeBaseName());
                groups.append(currentGroup);
            }

            QString tableName = cells[0];
            QStringList colNames;
            for (int i = 1; i < cells.size(); ++i)
                colNames.append(cells[i]);

            currentTable = new Table(tableName);
            currentTable->setSourceFilePath(filePath);
            currentTable->setImportFormat(QStringLiteral("XTSV"));
            currentModel = currentTable->model();
            currentModel->setHasRowHeaders(true);
            currentModel->setColumnHeaders(colNames);
            currentRow = 0;

            currentGroup->addTable(currentTable);
        }
    }

    finalizeTable();

    file.close();
    return groups;
}
