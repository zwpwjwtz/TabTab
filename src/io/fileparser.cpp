#include "fileparser.h"

#include <QFileInfo>

#include "csvparser.h"
#include "tsvparser.h"
#include "xtsvparser.h"
#include "xlsxparser.h"

FileFormat FileParser::detectFormat(const QString &filePath)
{
    QFileInfo fi(filePath);
    QString suffix = fi.suffix().toLower();

    if (suffix == QStringLiteral("csv"))
        return FileFormat::Csv;
    if (suffix == QStringLiteral("tsv") || suffix == QStringLiteral("tab"))
        return FileFormat::Tsv;
    if (suffix == QStringLiteral("xtsv"))
        return FileFormat::Xtsv;
    if (suffix == QStringLiteral("xlsx"))
        return FileFormat::Xlsx;

    return FileFormat::Unknown;
}

FileParser *FileParser::createForFile(const QString &filePath)
{
    return createForFormat(detectFormat(filePath));
}

FileParser *FileParser::createForFormat(FileFormat format)
{
    switch (format) {
    case FileFormat::Csv:
        return new CsvParser();
    case FileFormat::Tsv:
        return new TsvParser();
    case FileFormat::Xtsv:
        return new XtsvParser();
    case FileFormat::Xlsx:
        return new XlsxParser();
    case FileFormat::Unknown:
        break;
    }
    return nullptr;
}
