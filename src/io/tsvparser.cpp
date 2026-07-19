#include "tsvparser.h"

#include <QFile>
#include <QFileInfo>
#include <QTextStream>

#include "core/celldata.h"
#include "core/group.h"
#include "core/table.h"
#include "core/tablemodel.h"

QVector<Group *> TsvParser::parse(const QString &filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return {};

    QTextStream stream(&file);

    int maxCols = 0;
    QList<QStringList> parsedRows;

    while (!stream.atEnd()) {
        QString line = stream.readLine();
        if (line.isEmpty())
            continue;

        QStringList fields = line.split(QLatin1Char('\t'));
        parsedRows.append(fields);
        maxCols = qMax(maxCols, fields.size());
    }

    file.close();

    if (parsedRows.isEmpty())
        return {};

    QStringList headers;
    const QStringList &firstRow = parsedRows.first();
    for (int c = 0; c < maxCols; ++c) {
        if (c < firstRow.size())
            headers.append(firstRow[c]);
        else
            headers.append(QString::number(c + 1));
    }

    QString groupName = QFileInfo(filePath).completeBaseName();
    auto *group = new Group(groupName);
    auto *table = new Table(groupName);
    table->setSourceFilePath(filePath);
    table->setImportFormat(QStringLiteral("TSV"));

    auto *model = table->model();
    model->setDimensions(parsedRows.size() - 1, maxCols);
    model->setColumnHeaders(headers);

    for (int r = 1; r < parsedRows.size(); ++r) {
        const QStringList &rowFields = parsedRows[r];
        for (int c = 0; c < maxCols; ++c) {
            if (c < rowFields.size())
                model->setCellAt(r - 1, c, CellData::parse(rowFields[c]));
        }
    }

    table->setModified(false);
    group->addTable(table);
    return {group};
}
