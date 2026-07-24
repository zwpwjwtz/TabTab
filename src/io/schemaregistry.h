#ifndef SCHEMAREGISTRY_H
#define SCHEMAREGISTRY_H

#include <QList>

class SchemaParser;
class Document;

class SchemaRegistry
{
public:
    static SchemaRegistry &instance();

    void registerParser(SchemaParser *parser);
    QList<SchemaParser *> parsers() const;
    SchemaParser *findForFile(const QString &filePath) const;

    ~SchemaRegistry();

private:
    SchemaRegistry() = default;
    SchemaRegistry(const SchemaRegistry &) = delete;
    SchemaRegistry &operator=(const SchemaRegistry &) = delete;

    QList<SchemaParser *> m_parsers;
};

#endif // SCHEMAREGISTRY_H