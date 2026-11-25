TEMPLATE = app

LIBS += -L../lib -lchess
INCLUDEPATH += ../lib

QMAKE_CXXFLAGS += -std=c++20

QMAKE_CXXFLAGS_RELEASE += -g -O3
QMAKE_CXXFLAGS_RELEASE -= -O2

PRE_TARGETDEPS += ../lib/libchess.a

SOURCES += main.cpp
