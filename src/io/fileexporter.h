#ifndef FILEEXPORTER_H
#define FILEEXPORTER_H

#include <QString>
#include "fileparser.h"

class Table;
class Document;

class FileExporter
{
public:
    FileExporter() = default;
    virtual ~FileExporter() = default;

    virtual bool exportTable(Table *table, const QString &filePath) = 0;
    virtual bool exportDocument(Document *document, const QString &filePath);

    static FileExporter *createForFormat(FileFormat format);
};

#endif // FILEEXPORTER_H
