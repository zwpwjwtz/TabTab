QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets
greaterThan(QT_MAJOR_VERSION, 4): lessThan(QT_MAJOR_VERSION, 6): QT += gui-private
greaterThan(QT_MAJOR_VERSION, 5): QT += core-private

CONFIG += c++17

VERSION = 1.0.0
DEFINES += APP_VERSION=\\\"$${VERSION}\\\"

# QXlsx
INCLUDEPATH += $$PWD/3rdparty/QXlsx/header

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    widget/tableframe.cpp \
    widget/projecttreemodel.cpp \
    widget/treecontextmenu.cpp \
    core/tablemodel.cpp \
    core/table.cpp \
    core/group.cpp \
    core/document.cpp \
    core/layoutlockmanager.cpp \
    io/fileparser.cpp \
    io/fileexporter.cpp \
    io/csvparser.cpp \
    io/csvexporter.cpp \
    io/tsvparser.cpp \
    io/tsvexporter.cpp \
    io/xtsvparser.cpp \
    io/xtsvexporter.cpp \
    io/xlsxparser.cpp \
    io/xlsxexporter.cpp \
    io/schemaregistry.cpp \
    io/tecanicontrolparser.cpp \
    3rdparty/QXlsx/source/xlsxabstractooxmlfile.cpp \
    3rdparty/QXlsx/source/xlsxabstractsheet.cpp \
    3rdparty/QXlsx/source/xlsxcell.cpp \
    3rdparty/QXlsx/source/xlsxcellformula.cpp \
    3rdparty/QXlsx/source/xlsxcelllocation.cpp \
    3rdparty/QXlsx/source/xlsxcellrange.cpp \
    3rdparty/QXlsx/source/xlsxcellreference.cpp \
    3rdparty/QXlsx/source/xlsxchart.cpp \
    3rdparty/QXlsx/source/xlsxchartsheet.cpp \
    3rdparty/QXlsx/source/xlsxcolor.cpp \
    3rdparty/QXlsx/source/xlsxconditionalformatting.cpp \
    3rdparty/QXlsx/source/xlsxcontenttypes.cpp \
    3rdparty/QXlsx/source/xlsxdatavalidation.cpp \
    3rdparty/QXlsx/source/xlsxdatetype.cpp \
    3rdparty/QXlsx/source/xlsxdocpropsapp.cpp \
    3rdparty/QXlsx/source/xlsxdocpropscore.cpp \
    3rdparty/QXlsx/source/xlsxdocument.cpp \
    3rdparty/QXlsx/source/xlsxdrawing.cpp \
    3rdparty/QXlsx/source/xlsxdrawinganchor.cpp \
    3rdparty/QXlsx/source/xlsxformat.cpp \
    3rdparty/QXlsx/source/xlsxmediafile.cpp \
    3rdparty/QXlsx/source/xlsxnumformatparser.cpp \
    3rdparty/QXlsx/source/xlsxrelationships.cpp \
    3rdparty/QXlsx/source/xlsxrichstring.cpp \
    3rdparty/QXlsx/source/xlsxsharedstrings.cpp \
    3rdparty/QXlsx/source/xlsxsimpleooxmlfile.cpp \
    3rdparty/QXlsx/source/xlsxstyles.cpp \
    3rdparty/QXlsx/source/xlsxtheme.cpp \
    3rdparty/QXlsx/source/xlsxutility.cpp \
    3rdparty/QXlsx/source/xlsxworkbook.cpp \
    3rdparty/QXlsx/source/xlsxworksheet.cpp \
    3rdparty/QXlsx/source/xlsxzipreader.cpp \
    3rdparty/QXlsx/source/xlsxzipwriter.cpp \
    3rdparty/QXlsx/source/xlsxreadsax.cpp

HEADERS += \
    mainwindow.h \
    widget/tableframe.h \
    widget/projecttreemodel.h \
    widget/treecontextmenu.h \
    core/celldata.h \
    core/tablemodel.h \
    core/table.h \
    core/group.h \
    core/document.h \
    core/layoutlockmanager.h \
    io/fileparser.h \
    io/fileexporter.h \
    io/csvparser.h \
    io/csvexporter.h \
    io/tsvparser.h \
    io/tsvexporter.h \
    io/xtsvparser.h \
    io/xtsvexporter.h \
    io/xlsxparser.h \
    io/xlsxexporter.h \
    io/schemaparser.h \
    io/schemaregistry.h \
    io/tecanicontrolparser.h \
    3rdparty/QXlsx/header/xlsxabstractooxmlfile.h \
    3rdparty/QXlsx/header/xlsxabstractooxmlfile_p.h \
    3rdparty/QXlsx/header/xlsxabstractsheet.h \
    3rdparty/QXlsx/header/xlsxabstractsheet_p.h \
    3rdparty/QXlsx/header/xlsxcell.h \
    3rdparty/QXlsx/header/xlsxcell_p.h \
    3rdparty/QXlsx/header/xlsxcellformula.h \
    3rdparty/QXlsx/header/xlsxcellformula_p.h \
    3rdparty/QXlsx/header/xlsxcelllocation.h \
    3rdparty/QXlsx/header/xlsxcellrange.h \
    3rdparty/QXlsx/header/xlsxcellreference.h \
    3rdparty/QXlsx/header/xlsxchart.h \
    3rdparty/QXlsx/header/xlsxchart_p.h \
    3rdparty/QXlsx/header/xlsxchartsheet.h \
    3rdparty/QXlsx/header/xlsxchartsheet_p.h \
    3rdparty/QXlsx/header/xlsxcolor_p.h \
    3rdparty/QXlsx/header/xlsxconditionalformatting.h \
    3rdparty/QXlsx/header/xlsxconditionalformatting_p.h \
    3rdparty/QXlsx/header/xlsxcontenttypes_p.h \
    3rdparty/QXlsx/header/xlsxdatavalidation.h \
    3rdparty/QXlsx/header/xlsxdatavalidation_p.h \
    3rdparty/QXlsx/header/xlsxdatetype.h \
    3rdparty/QXlsx/header/xlsxdocpropsapp_p.h \
    3rdparty/QXlsx/header/xlsxdocpropscore_p.h \
    3rdparty/QXlsx/header/xlsxdocument.h \
    3rdparty/QXlsx/header/xlsxdocument_p.h \
    3rdparty/QXlsx/header/xlsxdrawing_p.h \
    3rdparty/QXlsx/header/xlsxdrawinganchor_p.h \
    3rdparty/QXlsx/header/xlsxformat.h \
    3rdparty/QXlsx/header/xlsxformat_p.h \
    3rdparty/QXlsx/header/xlsxglobal.h \
    3rdparty/QXlsx/header/xlsxmediafile_p.h \
    3rdparty/QXlsx/header/xlsxnumformatparser_p.h \
    3rdparty/QXlsx/header/xlsxrelationships_p.h \
    3rdparty/QXlsx/header/xlsxrichstring.h \
    3rdparty/QXlsx/header/xlsxrichstring_p.h \
    3rdparty/QXlsx/header/xlsxsharedstrings_p.h \
    3rdparty/QXlsx/header/xlsxsimpleooxmlfile_p.h \
    3rdparty/QXlsx/header/xlsxstyles_p.h \
    3rdparty/QXlsx/header/xlsxtheme_p.h \
    3rdparty/QXlsx/header/xlsxutility_p.h \
    3rdparty/QXlsx/header/xlsxworkbook.h \
    3rdparty/QXlsx/header/xlsxworkbook_p.h \
    3rdparty/QXlsx/header/xlsxworksheet.h \
    3rdparty/QXlsx/header/xlsxworksheet_p.h \
    3rdparty/QXlsx/header/xlsxzipreader_p.h \
    3rdparty/QXlsx/header/xlsxzipwriter_p.h \
    3rdparty/QXlsx/header/xlsxreadsax.h

FORMS += \
    mainwindow.ui \
    widget/tableframe.ui

TRANSLATIONS += \
    translation/TabTab_zh_CN.ts
CONFIG += lrelease
CONFIG += embed_translations

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

RESOURCES += \
    resource.qrc
