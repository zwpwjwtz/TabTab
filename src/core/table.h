#ifndef TABLE_H
#define TABLE_H

#include <QObject>
#include <QString>

class TableModel;

class Table : public QObject
{
    Q_OBJECT

public:
    explicit Table(const QString &name = QString(), QObject *parent = nullptr);
    ~Table();

    QString name() const;
    void setName(const QString &name);

    TableModel *model() const;

    QString sourceFilePath() const;
    void setSourceFilePath(const QString &path);

    QString importFormat() const;
    void setImportFormat(const QString &format);

    bool isModified() const;
    void setModified(bool modified);

signals:
    void nameChanged(const QString &name);
    void modifiedChanged(bool modified);

private slots:
    void onModelModified();

private:
    QString m_name;
    TableModel *m_model;
    QString m_sourceFilePath;
    QString m_importFormat;
    bool m_modified = false;
};

#endif // TABLE_H
