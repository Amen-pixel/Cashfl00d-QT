QT += core gui sql widgets
CONFIG += c++17
TEMPLATE = app
TARGET = Cashfl00d

SOURCES += \
    main.cpp \
    database/databasemanager.cpp \
    ui/categorie.cpp \
    ui/modificatiobbudget.cpp \
    ui/modificationcompte.cpp \
    ui/pagebudget.cpp \
    ui/pagecategorie.cpp \
    ui/pagecompte.cpp \
    utils/alertebudget.cpp \
    utils/formatage.cpp

HEADERS += \
    database/databasemanager.h \
    ui/categorie.h \
    ui/modificatiobbudget.h \
    ui/modificationcompte.h \
    ui/pagebudget.h \
    ui/pagecategorie.h \
    ui/pagecompte.h \
    utils/alertebudget.h \
    utils/formatage.h

RESOURCES += ressources.qrc
DISTFILES += database/schema.sql