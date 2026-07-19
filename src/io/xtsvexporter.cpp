#include "xtsvexporter.h"

#include <QFile>
#include <QTextStream>

#include "core/celldata.h"
#include "core/document.h"
#include "core/group.h"
#include "core/table.h"
#include "core/tablemodel.h"

bool XtsvExporter::exportTable(Table *table, const QString &filePath)
{
    if (!table)
        return false;

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        return false;

    QTextStream stream(&file);

    QString groupName;
    auto *group = qobject_cast<Group *>(table->parent());
    if (group)
        groupName = group->name();
    if (groupName.isEmpty())
        groupName = table->name();

    stream << groupName << Qt::endl;

    TableModel *model = table->model();
    int rows = model->rowCount();
    int cols = model->columnCount();

    stream << table->name();
    for (int c = 0; c < cols; ++c) {
        stream << QLatin1Char('\t');
        stream << model->headerData(c, Qt::Horizontal, Qt::DisplayRole).toString();
    }
    stream << Qt::endl;

    for (int r = 0; r < rows; ++r) {
        QString rowHeader;
        if (model->hasRowHeaders())
            rowHeader = model->headerData(r, Qt::Vertical, Qt::DisplayRole).toString();
        stream << rowHeader;

        for (int c = 0; c < cols; ++c) {
            stream << QLatin1Char('\t');
            stream << model->cellAt(r, c).exportText();
        }
        stream << Qt::endl;
    }

    file.close();
    return true;
}

bool XtsvExporter::exportDocument(Document *document, const QString &filePath)
{
    if (!document || document->groupCount() == 0)
        return false;

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        return false;

    QTextStream stream(&file);

    for (int gi = 0; gi < document->groupCount(); ++gi) {
        Group *group = document->group(gi);

        if (group->isKeyValue()) {
            stream << group->name() << QLatin1Char('\t') << group->value() << Qt::endl;
            continue;
        }

        if (!group->isTableContainer())
            continue;

        stream << group->name() << Qt::endl;

        for (int ti = 0; ti < group->tableCount(); ++ti) {
            Table *table = group->table(ti);
            TableModel *model = table->model();
            int rows = model->rowCount();
            int cols = model->columnCount();

            stream << table->name();
            for (int c = 0; c < cols; ++c) {
                stream << QLatin1Char('\t')
                       << model->headerData(c, Qt::Horizontal, Qt::DisplayRole).toString();
            }
            stream << Qt::endl;

            for (int r = 0; r < rows; ++r) {
                QString rowHeader;
                if (model->hasRowHeaders())
                    rowHeader = model->headerData(r, Qt::Vertical, Qt::DisplayRole).toString();
                stream << rowHeader;

                for (int c = 0; c < cols; ++c) {
                    stream << QLatin1Char('\t')
                           << model->cellAt(r, c).exportText();
                }
                stream << Qt::endl;
            }

            stream << Qt::endl;
        }
    }

    file.close();
    return true;
}
