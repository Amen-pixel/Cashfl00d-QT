QT       += core gui widgets sql charts printsupport
CONFIG   += c++17
TEMPLATE  = app
TARGET    = Cashfl00d

# Permet d'écrire #include "databasemanager.h" ou "database/databasemanager.h"
INCLUDEPATH += $$PWD/src \
               $$PWD/src/database \
               $$PWD/src/ui \
               $$PWD/src/utils

SOURCES += \
    src/ui/analysepage.cpp \
    src/ui/chartfactory.cpp \
    src/ui/chartspage.cpp \
    src/ui/dashboardpage.cpp \
    src/ui/gaugewidget.cpp \
    src/ui/goalspage.cpp \
    src/ui/mainwindow.cpp \
    src/ui/recurringdialog.cpp \
    src/ui/recurringpage.cpp \
    src/ui/settingspage.cpp \
    src/utils/importexport.cpp \
    src/utils/reportexporter.cpp \
    src/utils/statsengine.cpp \
    src/utils/theme.cpp \
    src/main.cpp \
    src/database/databasemanager.cpp \
    src/ui/categorie.cpp \
    src/ui/modificatiobbudget.cpp \
    src/ui/modificationcompte.cpp \
    src/ui/pagebudget.cpp \
    src/ui/pagecategorie.cpp \
    src/ui/pagecompte.cpp \
    src/ui/transactiondialog.cpp \
    src/ui/transactionproxymodel.cpp \
    src/ui/transactiontablemodel.cpp \
    src/ui/transactionswidget.cpp \
    src/utils/alertebudget.cpp \
    src/utils/formatage.cpp \
    src/utils/formatutils.cpp \
    src/utils/demodata.cpp

HEADERS += \
    src/ui/analysepage.h \
    src/ui/chartfactory.h \
    src/ui/chartspage.h \
    src/ui/dashboardpage.h \
    src/ui/gaugewidget.h \
    src/ui/goalspage.h \
    src/ui/mainwindow.h \
    src/ui/recurringdialog.h \
    src/ui/recurringpage.h \
    src/ui/settingspage.h \
    src/utils/importexport.h \
    src/utils/reportexporter.h \
    src/utils/statsengine.h \
    src/utils/theme.h \
    src/database/databasemanager.h \
    src/ui/categorie.h \
    src/ui/modificatiobbudget.h \
    src/ui/modificationcompte.h \
    src/ui/pagebudget.h \
    src/ui/pagecategorie.h \
    src/ui/pagecompte.h \
    src/ui/transactiondialog.h \
    src/ui/transactionproxymodel.h \
    src/ui/transactiontablemodel.h \
    src/ui/transactionswidget.h \
    src/utils/alertebudget.h \
    src/utils/formatage.h \
    src/utils/formatutils.h \
    src/utils/demodata.h

RESOURCES += src/ressources.qrc
DISTFILES += src/database/schema.sql
