#ifndef SCHEMAPARSER_H
#define SCHEMAPARSER_H

#include <QString>
#include <QStringList>

class Document;

enum class MergeMode {
    MergeNone,        // parse first valid sheet only
    MergeIndependent, // all sheets → one DATA group, tables prefixed on collision
    MergeByType       // merge by measurement type, row names prefixed
};

struct ParseResult {
    Document *document = nullptr;

    QStringList validSheetNames;    // sheets that were successfully parsed
    int measurementCount = 0;       // total measurements extracted

    QStringList skippedSheetNames;  // sheets excluded from parsing
    QStringList skipReasons;        // parallel: reason each sheet was skipped

    QStringList warnings;           // non-fatal issues encountered

    bool hasMultipleValid() const { return validSheetNames.size() > 1; }
};

class SchemaParser
{
public:
    SchemaParser() = default;
    virtual ~SchemaParser() = default;

    virtual ParseResult parse(const QString &filePath, MergeMode mode = MergeMode::MergeNone,
                               const QString &sheetFilter = QString()) = 0;
    virtual bool canHandle(const QString &filePath) const = 0;

    virtual QString schemaName() const = 0;
    virtual QString schemaDescription() const = 0;
    virtual QStringList supportedExtensions() const = 0;
};

#endif // SCHEMAPARSER_H