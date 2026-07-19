#ifndef TSVPARSER_H
#define TSVPARSER_H

#include "fileparser.h"

class TsvParser : public FileParser
{
public:
    QVector<Group *> parse(const QString &filePath) override;
};

#endif // TSVPARSER_H
