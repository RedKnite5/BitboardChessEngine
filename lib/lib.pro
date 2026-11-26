TEMPLATE = lib
CONFIG += staticlib
TARGET = chess

QT += core gui
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets
CONFIG += c++20

QMAKE_CXXFLAGS += -fconstexpr-ops-limit=100000000  # 100 million

QMAKE_CXXFLAGS += -std=c++20
QMAKE_CXXFLAGS_RELEASE += -O3 -flto=auto -fuse-linker-plugin -ffat-lto-objects
QMAKE_CFLAGS_RELEASE   += -O3 -flto=auto -fuse-linker-plugin -ffat-lto-objects
QMAKE_LFLAGS_RELEASE   += -O3 -flto=auto -fuse-linker-plugin

QMAKE_CXXFLAGS_RELEASE -= -O2
QMAKE_CFLAGS_RELEASE -= -O2
QMAKE_LFLAGS_RELEASE -= -O2

#QMAKE_CXXFLAGS_RELEASE += -g

RESOURCES += resources.qrc

SOURCES += \
    mainwindow.cpp \
    draggable.cpp \
    board.cpp \
    search.cpp \
    engine_worker.cpp \
    pesto_eval.cpp

HEADERS += \
    mainwindow.h \
    draggable.h \
    board.h \
    attack_tables.h \
    search.h \
    engine_worker.h \
    pesto_eval.h \
    evaluate_tables.h

FORMS += \
    mainwindow.ui

