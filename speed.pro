QT       += core gui widgets network charts

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = speed
TEMPLATE = app

CONFIG += c++11

msvc: QMAKE_CXXFLAGS += /utf-8
win32-g++: QMAKE_CXXFLAGS += -finput-charset=UTF-8 -fexec-charset=UTF-8

LIBS += -lwininet

SOURCES += \
    main.cpp \
    dialog.cpp \
    appconfig.cpp \
    systemproxy.cpp \
    socks5.cpp \
    proxyserver.cpp \
    pacserver.cpp \
    speedtest.cpp

HEADERS += \
    dialog.h \
    appconfig.h \
    systemproxy.h \
    socks5.h \
    proxyserver.h \
    pacserver.h \
    speedtest.h