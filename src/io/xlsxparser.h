#ifndef XLSXPARSER_H
#define XLSXPARSER_H

#include "fileparser.h"

class XlsxParser : public FileParser
{
public:
    QVector<Group *> parse(const QString &filePath) override;
};

#endif // XLSXPARSER_H
