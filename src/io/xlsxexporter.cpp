#include "xlsxexporter.h"

#include <QMap>

#include "xlsxdocument.h"

#include "core/celldata.h"
#include "core/document.h"
#include "core/group.h"
#include "core/table.h"
#include "core/tablemodel.h"

namespace {

void writeTableToDoc(QXlsx::Document &doc, Table *table)
{
    TableModel *model = table->model();
    int rows = model->rowCount();
    int cols = model->columnCount();
    bool hasRowHeaders = model->hasRowHeaders();
    int colOffset = hasRowHeaders ? 1 : 0;

    for (int c = 0; c < cols; ++c) {
        doc.write(1, c + colOffset + 1,
                  model->headerData(c, Qt::Horizontal, Qt::DisplayRole).toString());
    }

    for (int r = 0; r < rows; ++r) {
        if (hasRowHeaders) {
            doc.write(r + 2, 1,
                      model->headerData(r, Qt::Vertical, Qt::DisplayRole).toString());
        }

        for (int c = 0; c < cols; ++c) {
            CellData cell = model->cellAt(r, c);
            QString text = cell.exportText();
            int xlsxCol = c + colOffset + 1;
            int xlsxRow = r + 2;

            if (cell.type == CellData::Integer) {
                doc.write(xlsxRow, xlsxCol, QVariant(cell.intValue));
            } else if (cell.type == CellData::Double) {
                doc.write(xlsxRow, xlsxCol, QVariant(cell.doubleValue));
            } else if (!text.isEmpty()) {
                doc.write(xlsxRow, xlsxCol, QVariant(text));
            }
        }
    }
}

} // namespace

bool XlsxExporter::exportTable(Table *table, const QString &filePath)
{
    if (!table)
        return false;

    QXlsx::Document doc;

    QString sheetName = table->name();
    if (sheetName.isEmpty())
        sheetName = QStringLiteral("Sheet1");
    doc.addSheet(sheetName);

    writeTableToDoc(doc, table);

    return doc.saveAs(filePath);
}

bool XlsxExporter::exportDocument(Document *document, const QString &filePath)
{
    if (!document)
        return false;

    QList<Table *> allTables;
    for (int gi = 0; gi < document->groupCount(); ++gi) {
        Group *group = document->group(gi);
        for (int ti = 0; ti < group->tableCount(); ++ti) {
            Table *t = group->table(ti);
            if (t)
                allTables.append(t);
        }
    }

    if (allTables.isEmpty())
        return false;

    QMap<QString, int> nameCount;
    for (Table *t : allTables)
        nameCount[t->name()]++;

    QXlsx::Document doc;

    for (Table *t : allTables) {
        QString sheetName = t->name();
        if (nameCount[sheetName] > 1) {
            auto *group = qobject_cast<Group *>(t->parent());
            if (group)
                sheetName = group->name() + QStringLiteral(" - ") + t->name();
        }
        if (sheetName.isEmpty())
            sheetName = QStringLiteral("Sheet1");

        doc.addSheet(sheetName);
        writeTableToDoc(doc, t);
    }

    return doc.saveAs(filePath);
}
