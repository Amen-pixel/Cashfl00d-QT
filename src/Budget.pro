QT += core gui
QT += sql
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++11

SOURCES += \
    database/databasemanager.cpp \
    main.cpp \
    mainwindow.cpp \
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
    mainwindow.h \
    ui/categorie.h \
    ui/modificatiobbudget.h \
    ui/modificationcompte.h \
    ui/pagebudget.h \
    ui/pagecategorie.h \
    ui/pagecompte.h \
    utils/alertebudget.h \
    utils/formatage.h

FORMS += \
    mainwindow.ui

qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

RESOURCES += ressources.qrc

DISTFILES += \
    database/schema.sql

RESOURCES += \
    Ressource.qrc
