#include "csvparser.h"

#include <QFile>
#include <QFileInfo>
#include <QTextStream>

#include "core/celldata.h"
#include "core/group.h"
#include "core/table.h"
#include "core/tablemodel.h"

QVector<Group *> CsvParser::parse(const QString &filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return {};

    QTextStream stream(&file);
    QString content = stream.readAll();
    file.close();

    QStringList currentRow;
    QList<QStringList> allFields;
    int maxCols = 0;

    enum State { Normal, Quoted, PostQuote };
    State state = Normal;
    QString field;

    for (int i = 0; i < content.length(); ++i) {
        QChar ch = content[i];

        switch (state) {
        case Normal:
            if (ch == QLatin1Char(',')) {
                currentRow.append(field);
                field.clear();
            } else if (ch == QLatin1Char('\n') || ch == QLatin1Char('\r')) {
                if (ch == QLatin1Char('\r') && i + 1 < content.length()
                    && content[i + 1] == QLatin1Char('\n'))
                    ++i;
                currentRow.append(field);
                field.clear();
                if (!currentRow.isEmpty()) {
                    allFields.append(currentRow);
                    maxCols = qMax(maxCols, currentRow.size());
                    currentRow.clear();
                }
            } else if (ch == QLatin1Char('"')) {
                state = Quoted;
            } else {
                field += ch;
            }
            break;

        case Quoted:
            if (ch == QLatin1Char('"')) {
                state = PostQuote;
            } else {
                field += ch;
            }
            break;

        case PostQuote:
            if (ch == QLatin1Char('"')) {
                field += QLatin1Char('"');
                state = Quoted;
            } else if (ch == QLatin1Char(',')) {
                currentRow.append(field);
                field.clear();
                state = Normal;
            } else if (ch == QLatin1Char('\n') || ch == QLatin1Char('\r')) {
                if (ch == QLatin1Char('\r') && i + 1 < content.length()
                    && content[i + 1] == QLatin1Char('\n'))
                    ++i;
                currentRow.append(field);
                field.clear();
                allFields.append(currentRow);
                maxCols = qMax(maxCols, currentRow.size());
                currentRow.clear();
                state = Normal;
            }
            break;
        }
    }

    if (state == Quoted) {
        field += QLatin1Char('\n');
    } else if (state == PostQuote) {
        currentRow.append(field);
    } else if (!field.isEmpty() || state == Normal) {
        currentRow.append(field);
    }

    if (!currentRow.isEmpty()) {
        allFields.append(currentRow);
        maxCols = qMax(maxCols, currentRow.size());
    }

    if (allFields.isEmpty())
        return {};

    QStringList headers;
    const QStringList &firstRow = allFields.first();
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
    table->setImportFormat(QStringLiteral("CSV"));

    auto *model = table->model();
    model->setDimensions(allFields.size() - 1, maxCols);
    model->setColumnHeaders(headers);

    for (int r = 1; r < allFields.size(); ++r) {
        const QStringList &rowFields = allFields[r];
        for (int c = 0; c < maxCols; ++c) {
            if (c < rowFields.size())
                model->setCellAt(r - 1, c, CellData::parse(rowFields[c]));
        }
    }

    table->setModified(false);
    group->addTable(table);
    return {group};
}
