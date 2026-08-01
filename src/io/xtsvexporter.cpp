#include "xtsvexporter.h"

#include <QFile>
#include <QTextStream>

#include "core/celldata.h"
#include "core/document.h"
#include "core/group.h"
#include "core/table.h"
#include "core/tablemodel.h"

namespace {

void writeTableBody(QTextStream &stream, Table *table)
{
    TableModel *model = table->model();
    int rows = model->rowCount();
    int cols = model->columnCount();

    stream << table->name();
    for (int c = 0; c < cols; ++c) {
        stream << QLatin1Char('\t')
               << model->headerData(c, Qt::Horizontal, Qt::DisplayRole).toString();
    }
    stream << '\n';

    for (int r = 0; r < rows; ++r) {
        stream << model->headerData(r, Qt::Vertical, Qt::DisplayRole).toString();

        for (int c = 0; c < cols; ++c) {
            stream << QLatin1Char('\t')
                   << model->cellAt(r, c).exportText();
        }
        stream << '\n';
    }
}

} // namespace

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

    stream << groupName << '\n';
    writeTableBody(stream, table);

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
            stream << group->name() << QLatin1Char('\t') << group->value() << '\n';
            continue;
        }

        if (!group->isTableContainer())
            continue;

        for (int ti = 0; ti < group->tableCount(); ++ti) {
            stream << group->name() << '\n';
            writeTableBody(stream, group->table(ti));
            stream << '\n';
        }
    }

    file.close();
    return true;
}