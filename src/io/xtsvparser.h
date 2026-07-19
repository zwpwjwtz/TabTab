#ifndef XTSVPARSER_H
#define XTSVPARSER_H

#include "fileparser.h"

class XtsvParser : public FileParser
{
public:
    QVector<Group *> parse(const QString &filePath) override;
};

#endif // XTSVPARSER_H
