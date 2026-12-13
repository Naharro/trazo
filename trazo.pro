QT += core gui gui-private qml quick quickcontrols2

CONFIG += c++17 release
TARGET = trazo
TEMPLATE = app

HEADERS += \
    src/backend.h \
    src/glyphs.h \
    src/theme.h \
    src/touchfix.h \
    src/traceview.h \
    src/translator.h

SOURCES += \
    src/main.cpp \
    src/backend.cpp \
    src/glyphs.cpp \
    src/theme.cpp \
    src/touchfix.cpp \
    src/traceview.cpp \
    src/translator.cpp

RESOURCES += src/resources.qrc
