#ifndef CELLDATA_H
#define CELLDATA_H

#include <QString>

struct CellData
{
    enum Type { Null, Integer, Double, String };

    Type type = Null;
    qint64 intValue = 0;
    double doubleValue = 0.0;
    QString stringValue;
    QString unit;
    QString raw;

    static CellData parse(const QString &text);
    static CellData parseRaw(const QString &text);

    QString displayText() const;
    QString exportText() const;

private:
    static int findFirstNonNumeric(const QString &text);
};

// --- inline implementations ---

inline CellData CellData::parse(const QString &text)
{
    CellData cd;
    cd.raw = text;

    if (text.isEmpty())
        return cd;

    if (text == QStringLiteral("None") || text == QStringLiteral("none")) {
        cd.type = Null;
        cd.stringValue = text;
        return cd;
    }

    bool ok = false;
    qint64 iv = text.toLongLong(&ok);
    if (ok) {
        cd.type = Integer;
        cd.intValue = iv;
        cd.stringValue = text;
        return cd;
    }

    double dv = text.toDouble(&ok);
    if (ok) {
        cd.type = Double;
        cd.doubleValue = dv;
        cd.stringValue = text;
        return cd;
    }

    int pos = findFirstNonNumeric(text);
    if (pos > 0) {
        QString numericPart = text.left(pos);
        QString unitPart = text.mid(pos);

        iv = numericPart.toLongLong(&ok);
        if (ok) {
            cd.type = Integer;
            cd.intValue = iv;
            cd.unit = unitPart;
            cd.stringValue = numericPart;
            return cd;
        }

        dv = numericPart.toDouble(&ok);
        if (ok) {
            cd.type = Double;
            cd.doubleValue = dv;
            cd.unit = unitPart;
            cd.stringValue = numericPart;
            return cd;
        }
    }

    cd.type = String;
    cd.stringValue = text;
    return cd;
}

inline CellData CellData::parseRaw(const QString &text)
{
    CellData cd;
    cd.type = String;
    cd.stringValue = text;
    cd.raw = text;
    return cd;
}

inline QString CellData::displayText() const
{
    if (type == Null)
        return {};
    return raw;
}

inline QString CellData::exportText() const
{
    return raw;
}

inline int CellData::findFirstNonNumeric(const QString &text)
{
    for (int i = 0; i < text.length(); ++i) {
        QChar ch = text[i];
        if (ch.isDigit() || ch == QLatin1Char('.'))
            continue;
        if ((ch == QLatin1Char('+') || ch == QLatin1Char('-'))
            && i + 1 < text.length() && text[i + 1].isDigit())
            continue;
        if ((ch == QLatin1Char('e') || ch == QLatin1Char('E')) && i > 0)
            continue;
        return i;
    }
    return text.length();
}

#endif // CELLDATA_H
