#ifndef TECANICONTROLPARSER_H
#define TECANICONTROLPARSER_H

#include "schemaparser.h"

class TecanIControlParser : public SchemaParser
{
public:
    ParseResult parse(const QString &filePath, MergeMode mode = MergeMode::MergeNone,
                       const QString &sheetFilter = QString()) override;
    bool canHandle(const QString &filePath) const override;

    QString schemaName() const override;
    QString schemaDescription() const override;
    QStringList supportedExtensions() const override;
};

#endif // TECANICONTROLPARSER_H