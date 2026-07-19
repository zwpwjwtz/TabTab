#ifndef CSVPARSER_H
#define CSVPARSER_H

#include "fileparser.h"

class CsvParser : public FileParser
{
public:
    QVector<Group *> parse(const QString &filePath) override;
};

#endif // CSVPARSER_H
