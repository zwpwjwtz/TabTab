#ifndef FILEPARSER_H
#define FILEPARSER_H

#include <QVector>
#include <QString>

class Group;

enum class FileFormat {
    Csv,
    Tsv,
    Xtsv,
    Xlsx,
    Unknown
};

class FileParser
{
public:
    FileParser() = default;
    virtual ~FileParser() = default;

    virtual QVector<Group *> parse(const QString &filePath) = 0;

    static FileFormat detectFormat(const QString &filePath);
    static FileParser *createForFile(const QString &filePath);
    static FileParser *createForFormat(FileFormat format);
};

#endif // FILEPARSER_H
