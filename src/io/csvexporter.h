#ifndef CSVEXPORTER_H
#define CSVEXPORTER_H

#include "fileexporter.h"

class CsvExporter : public FileExporter
{
public:
    bool exportTable(Table *table, const QString &filePath) override;

private:
    static QString escapeField(const QString &field);
};

#endif // CSVEXPORTER_H
