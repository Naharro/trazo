QT += core gui quick quickcontrols2 testlib
CONFIG += c++17 testcase
TARGET = trazo_tests
TEMPLATE = app

INCLUDEPATH += ../src

HEADERS += ../src/backend.h ../src/drawings.h ../src/glyphs.h ../src/theme.h ../src/translator.h
SOURCES += trazo_tests.cpp ../src/backend.cpp ../src/drawings.cpp ../src/glyphs.cpp ../src/theme.cpp ../src/translator.cpp
