#include "csvexporter.h"

#include <QFile>
#include <QTextStream>

#include "core/celldata.h"
#include "core/table.h"
#include "core/tablemodel.h"

bool CsvExporter::exportTable(Table *table, const QString &filePath)
{
    if (!table)
        return false;

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        return false;

    QTextStream stream(&file);
    TableModel *model = table->model();

    int rows = model->rowCount();
    int cols = model->columnCount();
    bool hasRowHeaders = model->hasRowHeaders();

    if (hasRowHeaders)
        stream << QLatin1Char(',');

    for (int c = 0; c < cols; ++c) {
        if (c > 0)
            stream << QLatin1Char(',');
        stream << escapeField(model->headerData(c, Qt::Horizontal, Qt::DisplayRole).toString());
    }
    stream << Qt::endl;

    for (int r = 0; r < rows; ++r) {
        if (hasRowHeaders) {
            stream << escapeField(model->headerData(r, Qt::Vertical, Qt::DisplayRole).toString())
                   << QLatin1Char(',');
        }
        for (int c = 0; c < cols; ++c) {
            if (c > 0)
                stream << QLatin1Char(',');
            stream << escapeField(model->cellAt(r, c).exportText());
        }
        stream << Qt::endl;
    }

    file.close();
    return true;
}

QString CsvExporter::escapeField(const QString &field)
{
    if (field.contains(QLatin1Char(','))
        || field.contains(QLatin1Char('"'))
        || field.contains(QLatin1Char('\n'))
        || field.contains(QLatin1Char('\r'))) {
        QString escaped = field;
        escaped.replace(QStringLiteral("\""), QStringLiteral("\"\""));
        return QLatin1Char('"') + escaped + QLatin1Char('"');
    }
    return field;
}
