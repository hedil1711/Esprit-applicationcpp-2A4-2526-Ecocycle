QT       += core gui widgets sql printsupport charts network serialport 3dcore 3drender 3dinput 3dlogic 3dextras

CONFIG += c++17

QT += printsupport
QT += network
SOURCES += \
    arduino.cpp \
    client.cpp \
    clienthistorydialog.cpp \
    emailcontrat.cpp \
    equipement.cpp \
    equipementai.cpp \
    main.cpp \
    login.cpp \
    mainwindow.cpp \
    connection.cpp \
    employe.cpp \
    mapwidget.cpp \
    poubelle.cpp \
    contrat.cpp \
    contratgenerator.cpp \
    poubelle3ddialog.cpp \
    produit.cpp \
    smtp.cpp \
    chatbot.cpp \
    stock3ddialog.cpp


HEADERS += \
    arduino.h \
    client.h \
    clienthistorydialog.h \
    emailcontrat.h \
    equipement.h \
    equipementai.h \
    login.h \
    mainwindow.h \
    connection.h \
    employe.h \
    mapwidget.h \
    poubelle.h \
    contrat.h \
    contratgenerator.h \
    poubelle3ddialog.h \
    produit.h \
    smtp.h \
    chatbot.h \
    stock3ddialog.h \
    configmanager.h

FORMS += \
    login.ui \
    mainwindow.ui

RESOURCES += \
    ressources.qrc
