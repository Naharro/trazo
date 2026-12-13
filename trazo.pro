QT += core gui qml quick quickcontrols2

CONFIG += c++17 release
TARGET = trazo
TEMPLATE = app

HEADERS += \
    src/backend.h \
    src/drawings.h \
    src/glyphs.h \
    src/theme.h \
    src/traceview.h \
    src/translator.h

SOURCES += \
    src/main.cpp \
    src/backend.cpp \
    src/drawings.cpp \
    src/glyphs.cpp \
    src/theme.cpp \
    src/traceview.cpp \
    src/translator.cpp

RESOURCES += src/resources.qrc
