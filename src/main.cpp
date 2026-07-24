#include "mainwindow.h"

#include <QApplication>
#include <QLocale>
#include <QTranslator>

#include "io/schemaregistry.h"
#include "io/tecanicontrolparser.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    SchemaRegistry::instance().registerParser(new TecanIControlParser());

    QTranslator translator;
    const QStringList uiLanguages = QLocale::system().uiLanguages();
    for (const QString &locale : uiLanguages) {
        const QString baseName = "TabTab_" + QLocale(locale).name();
        if (translator.load(":/i18n/" + baseName)) {
            a.installTranslator(&translator);
            break;
        }
    }
    MainWindow w;
    w.show();
    return a.exec();
}
