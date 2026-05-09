QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

SOURCES += \
    main.cpp \
    montecarlowidget.cpp \
    errorcurvewidget.cpp

HEADERS += \
    montecarlowidget.h \
    errorcurvewidget.h

TARGET = MonteCarloPi
TEMPLATE = app
