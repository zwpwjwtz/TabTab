#include "tecanicontrolparser.h"

#include <QDate>
#include <QFileInfo>
#include <QMap>
#include <QSet>
#include <QVariant>

#include "xlsxdocument.h"
#include "xlsxworksheet.h"
#include "xlsxcellrange.h"

#include "core/celldata.h"
#include "core/document.h"
#include "core/group.h"
#include "core/table.h"
#include "core/tablemodel.h"

static bool cellContains(const QString &cell, const QString &sub, Qt::CaseSensitivity cs = Qt::CaseInsensitive)
{
    return cell.contains(sub, cs);
}

static QString excelSerialToDate(const QString &val)
{
    bool ok = false;
    int serial = val.toInt(&ok);
    if (!ok || serial < 1 || serial > 100000)
        return val;
    QDate epoch(1899, 12, 30);
    QDate date = epoch.addDays(serial);
    return date.toString(QStringLiteral("yyyy-MM-dd"));
}

static QList<QStringList> readSheetRows(QXlsx::Worksheet *ws)
{
    QList<QStringList> allRows;
    if (!ws)
        return allRows;

    QXlsx::CellRange dim = ws->dimension();
    if (!dim.isValid())
        return allRows;

    for (int r = dim.firstRow(); r <= dim.lastRow(); ++r) {
        QStringList row;
        for (int c = dim.firstColumn(); c <= dim.lastColumn(); ++c) {
            QVariant val = ws->cellAt(r, c) ? ws->cellAt(r, c)->value() : QVariant();
            row.append(val.toString().trimmed());
        }
        while (!row.isEmpty() && row.last().isEmpty())
            row.removeLast();

        if (!row.isEmpty())
            allRows.append(row);
    }
    return allRows;
}

static bool rowStartsWith(const QList<QStringList> &rows, int r, const QString &prefix)
{
    if (r < 0 || r >= rows.size())
        return false;
    return rows[r].value(0).startsWith(prefix, Qt::CaseInsensitive);
}

static bool hasTecanSignature(const QList<QStringList> &rows)
{
    for (int r = 0; r < qMin(rows.size(), 5); ++r) {
        if (cellContains(rows[r].value(0), QStringLiteral("Application: Tecan i-control")))
            return true;
    }
    return false;
}

struct CollectedRows {
    QList<QStringList> rows;
    QList<int> labelRows;
    QList<int> gridHeaderRows;
};

static CollectedRows collectRows(const QList<QStringList> &rows)
{
    CollectedRows cr;
    cr.rows = rows;
    for (int r = 0; r < rows.size(); ++r) {
        if (rowStartsWith(rows, r, QStringLiteral("Label:")))
            cr.labelRows.append(r);
        if (rows[r].value(0) == QStringLiteral("<>")
            && !rows[r].value(1).isEmpty()
            && rows[r].value(1).toInt() > 0)
            cr.gridHeaderRows.append(r);
    }
    return cr;
}

// --- config parsing ---

struct MeasurementConfig {
    QString label;
    QString mode;
    QString excitationWavelength;
    QString emissionWavelength;
    QString measurementWavelength;
    QString gain;
};

static MeasurementConfig parseConfig(int lblRow, int endRow, const QList<QStringList> &rows)
{
    MeasurementConfig cfg;
    for (int r = lblRow; r <= endRow && r < rows.size(); ++r) {
        const QStringList &row = rows[r];
        QString key = row.value(0);
        QString val;
        // Find first non-empty cell after the key column
        for (int c = 1; c < row.size(); ++c) {
            if (!row[c].isEmpty()) {
                val = row[c];
                break;
            }
        }

        if (key.startsWith(QStringLiteral("Label:"), Qt::CaseInsensitive))
            cfg.label = key.mid(6).trimmed();
        else if (key.compare(QStringLiteral("Mode"), Qt::CaseInsensitive) == 0)
            cfg.mode = val;
        else if (cellContains(key, QStringLiteral("Excitation"), Qt::CaseInsensitive)
                 && cellContains(key, QStringLiteral("Wavelength"), Qt::CaseInsensitive))
            cfg.excitationWavelength = val;
        else if (cellContains(key, QStringLiteral("Emission"), Qt::CaseInsensitive)
                 && cellContains(key, QStringLiteral("Wavelength"), Qt::CaseInsensitive))
            cfg.emissionWavelength = val;
        else if (cellContains(key, QStringLiteral("Measurement"), Qt::CaseInsensitive)
                 && cellContains(key, QStringLiteral("Wavelength"), Qt::CaseInsensitive))
            cfg.measurementWavelength = val;
        else if (key.compare(QStringLiteral("Gain"), Qt::CaseInsensitive) == 0)
            cfg.gain = val;
    }
    return cfg;
}

static QString generateTableName(const MeasurementConfig &cfg)
{
    if (cellContains(cfg.mode, QStringLiteral("Absorbance"))
        && !cfg.measurementWavelength.isEmpty()) {
        return QStringLiteral("OD") + cfg.measurementWavelength;
    }
    if (cellContains(cfg.mode, QStringLiteral("Fluorescence"))
        && !cfg.excitationWavelength.isEmpty()
        && !cfg.emissionWavelength.isEmpty()) {
        return QStringLiteral("FLUO") + cfg.excitationWavelength
               + QStringLiteral("/") + cfg.emissionWavelength;
    }
    return cfg.label;
}

// --- grid parsing ---

struct GridData {
    QStringList colHeaders;
    QStringList rowHeaders;
    QList<QStringList> data;
};

static GridData parseGrid(int gridRow, const QList<QStringList> &rows)
{
    GridData gd;
    if (gridRow < 0 || gridRow >= rows.size())
        return gd;

    const QStringList &header = rows[gridRow];
    for (int c = 1; c < header.size(); ++c) {
        bool ok = false;
        header[c].toInt(&ok);
        if (ok)
            gd.colHeaders.append(header[c]);
        else
            break;
    }

    int maxCols = gd.colHeaders.size();

    for (int r = gridRow + 1; r < rows.size(); ++r) {
        const QStringList &row = rows[r];
        QString firstCell = row.value(0);
        if (firstCell.isEmpty())
            break;
        if (firstCell == QStringLiteral("<>")
            || firstCell.startsWith(QStringLiteral("Label:"), Qt::CaseInsensitive)
            || firstCell.startsWith(QStringLiteral("End Time:"), Qt::CaseInsensitive))
            break;

        gd.rowHeaders.append(firstCell);

        QStringList dataRow;
        for (int c = 0; c < maxCols; ++c)
            dataRow.append(row.value(c + 1));
        gd.data.append(dataRow);
    }

    return gd;
}

struct SheetMeasurement {
    QString sheetName;
    MeasurementConfig config;
    GridData grid;
};

// --- TecanIControlParser ---

QString TecanIControlParser::schemaName() const
{
    return QStringLiteral("Tecan i-control");
}

QString TecanIControlParser::schemaDescription() const
{
    return QStringLiteral("Tecan i-control plate reader output (XLSX)");
}

QStringList TecanIControlParser::supportedExtensions() const
{
    return {QStringLiteral("xlsx")};
}

bool TecanIControlParser::canHandle(const QString &filePath) const
{
    QFileInfo fi(filePath);
    if (fi.suffix().compare(QStringLiteral("xlsx"), Qt::CaseInsensitive) != 0)
        return false;

    QXlsx::Document doc(filePath);
    if (!doc.load())
        return false;

    for (const QString &name : doc.sheetNames()) {
        doc.selectSheet(name);
        QXlsx::Worksheet *ws = doc.currentWorksheet();
        if (!ws)
            continue;

        QXlsx::CellRange dim = ws->dimension();
        if (!dim.isValid())
            continue;

        for (int r = dim.firstRow(); r <= qMin(dim.lastRow(), 5); ++r) {
            for (int c = dim.firstColumn(); c <= qMin(dim.lastColumn(), 5); ++c) {
                QVariant val = ws->cellAt(r, c) ? ws->cellAt(r, c)->value() : QVariant();
                if (cellContains(val.toString(), QStringLiteral("Application: Tecan i-control")))
                    return true;
            }
        }
    }
    return false;
}

ParseResult TecanIControlParser::parse(const QString &filePath, MergeMode mode,
                                        const QString &sheetFilter)
{
    ParseResult result;

    QXlsx::Document xlsx(filePath);
    if (!xlsx.load()) {

        result.warnings.append(QStringLiteral("Failed to load XLSX file"));

        return result;
    }

    QStringList sheetNames = xlsx.sheetNames();

    // Phase 1: scan all sheets, classify, and read rows for valid ones

    struct SheetData {

        QString name;

        bool valid = false;

        QString skipReason;

        CollectedRows collected;
    };

    QList<SheetData> sheetDataList;

    SheetData *firstValid = nullptr;

    for (const QString &name : sheetNames) {

        SheetData sd;

        sd.name = name;

        xlsx.selectSheet(name);
        QXlsx::Worksheet *ws = xlsx.currentWorksheet();
        if (!ws) {
            sd.skipReason = QStringLiteral("cannot read sheet");
            sheetDataList.append(sd);
            continue;
        }

        QList<QStringList> rows = readSheetRows(ws);
        if (rows.isEmpty()) {
            sd.skipReason = QStringLiteral("empty sheet");
            sheetDataList.append(sd);
            continue;
        }

        if (!hasTecanSignature(rows)) {
            sd.skipReason = QStringLiteral("unsupported format");
            sheetDataList.append(sd);
            continue;
        }

        sd.valid = true;
        sd.collected = collectRows(rows);
        sheetDataList.append(sd);
    }

    for (SheetData &sd : sheetDataList) {
        if (sd.valid) {
            firstValid = &sd;
            break;
        }
    }

    // Fill ParseResult scan information
    for (const SheetData &sd : sheetDataList) {
        if (sd.valid) {
            result.validSheetNames.append(sd.name);
            int n = sd.collected.labelRows.size();
            result.measurementCount += n;
        } else {
            result.skippedSheetNames.append(sd.name);
            result.skipReasons.append(sd.skipReason);
        }
    }

    // Determine active sheets based on merge mode
    QList<SheetData *> active;
    if (mode == MergeMode::MergeNone) {
        if (sheetFilter.isEmpty()) {
            if (firstValid)
                active.append(firstValid);
        } else {
            for (SheetData &sd : sheetDataList) {
                if (sd.valid && sd.name == sheetFilter) {
                    active.append(&sd);
                    break;
                }
            }
        }
    } else {
        for (SheetData &sd : sheetDataList) {
            if (sd.valid)
                active.append(&sd);
        }
    }

    if (active.isEmpty())
        return result;

    // Collect all measurements from active sheets
    QList<SheetMeasurement> allMeasurements;
    for (SheetData *sd : active) {
        const CollectedRows &cr = sd->collected;
        for (int li = 0; li < cr.labelRows.size(); ++li) {
            int lblRow = cr.labelRows[li];
            int gridRow = -1;
            for (int g : cr.gridHeaderRows) {
                if (g > lblRow) {
                    gridRow = g;
                    break;
                }
            }
            if (gridRow < 0)
                continue;

            MeasurementConfig cfg = parseConfig(lblRow, gridRow - 1, cr.rows);
            GridData gd = parseGrid(gridRow, cr.rows);

            SheetMeasurement sm;
            sm.sheetName = sd->name;
            sm.config = cfg;
            sm.grid = gd;
            allMeasurements.append(sm);
        }
    }

    if (allMeasurements.isEmpty()) {
        result.warnings.append(QStringLiteral("no valid measurements found"));
        return result;
    }

    // Build output Document
    auto *outDoc = new Document();

    // Metadata from first valid sheet
    {
        const QList<QStringList> &rows = active.first()->collected.rows;

        {
            auto *raw = new Group(QStringLiteral("RAW"));
            raw->setValue(QFileInfo(filePath).fileName());
            outDoc->addGroup(raw);
        }

        int firstLabelRow = active.first()->collected.labelRows.value(0);
        int scanEnd = firstLabelRow > 0 ? firstLabelRow : rows.size();

        for (int r = 0; r < scanEnd && r < rows.size(); ++r) {
            const QStringList &row = rows[r];
            QString key = row.value(0).trimmed();
            QString valB = row.value(1).trimmed();

            if (key.startsWith(QStringLiteral("Date:"))) {
                auto *g = new Group(QStringLiteral("Date"));
                QString dv = !valB.isEmpty() ? excelSerialToDate(valB)
                                            : excelSerialToDate(key.mid(5).trimmed());
                g->setValue(dv);
                outDoc->addGroup(g);
            } else if (key.startsWith(QStringLiteral("Device:"))) {
                auto *g = new Group(QStringLiteral("Instrument"));
                QString dev = key.mid(7).trimmed();
                g->setValue(dev);
                outDoc->addGroup(g);
            }
        }
    }

    // GAIN KV groups (deduplicated by table name)
    QSet<QString> seenGains;
    for (const SheetMeasurement &sm : allMeasurements) {
        if (sm.config.gain.isEmpty())
            continue;
        QString tname = generateTableName(sm.config);
        QString gainKey = QStringLiteral("Gain(") + tname + QStringLiteral(")");
        if (!seenGains.contains(gainKey)) {
            seenGains.insert(gainKey);
            auto *g = new Group(gainKey);
            g->setValue(sm.config.gain);
            outDoc->addGroup(g);
        }
    }

    // DATA group
    auto *dataGroup = new Group(QStringLiteral("DATA"));
    outDoc->addGroup(dataGroup);

    if (mode == MergeMode::MergeByType) {
        QMap<QString, QList<SheetMeasurement>> byType;
        for (const SheetMeasurement &sm : allMeasurements)
            byType[generateTableName(sm.config)].append(sm);

        for (auto it = byType.constBegin(); it != byType.constEnd(); ++it) {
            const QString &typeName = it.key();
            const QList<SheetMeasurement> &list = it.value();

            int totalRows = 0;
            int cols = 0;
            for (const SheetMeasurement &sm2 : list) {
                totalRows += sm2.grid.data.size();
                if (!sm2.grid.colHeaders.isEmpty())
                    cols = sm2.grid.colHeaders.size();
            }

            auto *table = new Table(typeName);
            auto *model = table->model();
            model->setHasRowHeaders(true);
            model->setDimensions(totalRows, cols);
            if (!list.isEmpty() && !list.first().grid.colHeaders.isEmpty())
                model->setColumnHeaders(list.first().grid.colHeaders);

            int outRow = 0;
            QStringList rowHeaders;
            for (const SheetMeasurement &sm2 : list) {
                for (int r = 0; r < sm2.grid.data.size(); ++r) {
                    QString prefix = sm2.sheetName + QStringLiteral("-");
                    rowHeaders.append(prefix + sm2.grid.rowHeaders.value(r));
                    for (int c = 0; c < cols && c < sm2.grid.data[r].size(); ++c)
                        model->setCellAt(outRow, c, CellData::parse(sm2.grid.data[r][c]));
                    ++outRow;
                }
            }
            model->setRowHeaders(rowHeaders);
            table->setModified(false);
            dataGroup->addTable(table);
        }
    } else {
        QMap<QString, int> nameCount;
        for (const SheetMeasurement &sm : allMeasurements)
            nameCount[generateTableName(sm.config)]++;

        QMap<QString, int> nameOcc;
        for (const SheetMeasurement &sm : allMeasurements) {
            QString baseName = generateTableName(sm.config);
            QString tableName = baseName;

            if (mode == MergeMode::MergeIndependent && nameCount[baseName] > 1) {
                int idx = nameOcc[baseName]++;
                if (idx > 0)
                    tableName = sm.sheetName + QStringLiteral("-") + baseName;
            }

            int rows = sm.grid.data.size();
            int cols = sm.grid.colHeaders.size();

            auto *table = new Table(tableName);
            auto *model = table->model();
            model->setHasRowHeaders(true);
            model->setDimensions(rows, cols);
            model->setColumnHeaders(sm.grid.colHeaders);

            QStringList rowHeaders;
            for (int r = 0; r < rows; ++r) {
                rowHeaders.append(sm.grid.rowHeaders.value(r));
                for (int c = 0; c < cols && c < sm.grid.data[r].size(); ++c)
                    model->setCellAt(r, c, CellData::parse(sm.grid.data[r][c]));
            }
            model->setRowHeaders(rowHeaders);
            table->setModified(false);
            dataGroup->addTable(table);
        }
    }

    result.document = outDoc;
    return result;
}