QT += core gui widgets sql

TARGET = AIDeployStudio
TEMPLATE = app

CONFIG += c++11
DEFINES += QT_DEPRECATED_WARNINGS

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    guide_dialog.cpp \
    httpwin.cpp \
    runtime_control.cpp \
    src/claude/claude_page.cpp \
    src/claude/claude_httpwin.cpp \
    src/claude/claude_catalog.cpp \
    src/codex/codex_page.cpp \
    src/codex/codex_httpwin.cpp \
    src/codex/codex_catalog.cpp \
    src/openclaw/openclaw_page.cpp \
    src/openclaw/openclaw_httpwin.cpp \
    src/hermes/hermes_page.cpp \
    src/hermes/hermes_httpwin.cpp

HEADERS += \
    mainwindow.h \
    guide_dialog.h \
    httpwin.h \
    runtime_control.h \
    src/claude/claude_page.h \
    src/claude/claude_httpwin.h \
    src/claude/claude_catalog.h \
    src/codex/codex_page.h \
    src/codex/codex_httpwin.h \
    src/codex/codex_catalog.h \
    src/openclaw/openclaw_page.h \
    src/openclaw/openclaw_httpwin.h \
    src/hermes/hermes_page.h \
    src/hermes/hermes_httpwin.h

RC_FILE += app.rc

DESTDIR = dist
INCLUDEPATH += $$PWD

# WinHTTP：Windows 自带，做 HTTPS 连通测试用；shell32：ShellExecute 启动外部程序用
LIBS += -lwinhttp -lshell32