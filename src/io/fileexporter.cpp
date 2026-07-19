#include "fileexporter.h"

#include "core/document.h"
#include "csvexporter.h"
#include "tsvexporter.h"
#include "xtsvexporter.h"
#include "xlsxexporter.h"

bool FileExporter::exportDocument(Document *document, const QString &filePath)
{
    Q_UNUSED(document);
    Q_UNUSED(filePath);
    return false;
}

FileExporter *FileExporter::createForFormat(FileFormat format)
{
    switch (format) {
    case FileFormat::Csv:
        return new CsvExporter();
    case FileFormat::Tsv:
        return new TsvExporter();
    case FileFormat::Xtsv:
        return new XtsvExporter();
    case FileFormat::Xlsx:
        return new XlsxExporter();
    case FileFormat::Unknown:
        break;
    }
    return nullptr;
}
