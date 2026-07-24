#include "schemaregistry.h"

#include "schemaparser.h"

SchemaRegistry &SchemaRegistry::instance()
{
    static SchemaRegistry reg;
    return reg;
}

void SchemaRegistry::registerParser(SchemaParser *parser)
{
    m_parsers.append(parser);
}

QList<SchemaParser *> SchemaRegistry::parsers() const
{
    return m_parsers;
}

SchemaParser *SchemaRegistry::findForFile(const QString &filePath) const
{
    for (SchemaParser *p : m_parsers) {
        if (p->canHandle(filePath))
            return p;
    }
    return nullptr;
}

SchemaRegistry::~SchemaRegistry()
{
    qDeleteAll(m_parsers);
    m_parsers.clear();
}