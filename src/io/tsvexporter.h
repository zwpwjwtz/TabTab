#ifndef TSVEXPORTER_H
#define TSVEXPORTER_H

#include "fileexporter.h"

class TsvExporter : public FileExporter
{
public:
    bool exportTable(Table *table, const QString &filePath) override;
};

#endif // TSVEXPORTER_H
