#include "xlsxparser.h"

#include <QFileInfo>

#include "xlsxdocument.h"
#include "xlsxworksheet.h"
#include "xlsxcellrange.h"

#include "core/celldata.h"
#include "core/group.h"
#include "core/table.h"
#include "core/tablemodel.h"

using namespace QXlsx;

static int findLastNonEmptyRow(TableModel *model, int fromRow, int colCount)
{
    for (int r = fromRow; r >= 0; --r) {
        for (int c = 0; c < colCount; ++c) {
            if (!model->cellAt(r, c).raw.isEmpty())
                return r;
        }
    }
    return -1;
}

QVector<Group *> XlsxParser::parse(const QString &filePath)
{
    Document doc(filePath);
    if (!doc.load())
        return {};

    QStringList sheetNames = doc.sheetNames();
    if (sheetNames.isEmpty())
        return {};

    QString groupName = QFileInfo(filePath).completeBaseName();
    auto *group = new Group(groupName);

    for (const QString &sheetName : sheetNames) {
        doc.selectSheet(sheetName);
        Worksheet *ws = doc.currentWorksheet();
        if (!ws)
            continue;

        CellRange dim = ws->dimension();
        if (!dim.isValid())
            continue;

        int rowCount = dim.rowCount();
        int colCount = dim.columnCount();
        int firstRow = dim.firstRow();
        int firstCol = dim.firstColumn();

        auto *table = new Table(sheetName);
        table->setSourceFilePath(filePath);
        table->setImportFormat(QStringLiteral("XLSX"));

        auto *model = table->model();
        model->setDimensions(rowCount - 1, colCount);

        QStringList headers;
        for (int c = 0; c < colCount; ++c) {
            QVariant val = doc.read(firstRow, firstCol + c);
            headers.append(val.toString());
        }
        model->setColumnHeaders(headers);

        for (int r = 1; r < rowCount; ++r) {
            for (int c = 0; c < colCount; ++c) {
                QVariant val = doc.read(firstRow + r, firstCol + c);
                if (val.isValid())
                    model->setCellAt(r - 1, c, CellData::parse(val.toString()));
            }
        }

        int lastNonEmpty = findLastNonEmptyRow(model, rowCount - 2, colCount);
        if (lastNonEmpty < 0) {
            model->setDimensions(0, colCount);
        } else if (lastNonEmpty < rowCount - 2) {
            model->setDimensions(lastNonEmpty + 1, colCount);
        }

        table->setModified(false);
        group->addTable(table);
    }

    return {group};
}
