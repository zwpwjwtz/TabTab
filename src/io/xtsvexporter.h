#ifndef XTSVEXPORTER_H
#define XTSVEXPORTER_H

#include "fileexporter.h"

class XtsvExporter : public FileExporter
{
public:
    bool exportTable(Table *table, const QString &filePath) override;
    bool exportDocument(Document *document, const QString &filePath) override;
};

#endif // XTSVEXPORTER_H
