#ifndef XLSXEXPORTER_H
#define XLSXEXPORTER_H

#include "fileexporter.h"

class XlsxExporter : public FileExporter
{
public:
    bool exportTable(Table *table, const QString &filePath) override;
    bool exportDocument(Document *document, const QString &filePath) override;
};

#endif // XLSXEXPORTER_H
