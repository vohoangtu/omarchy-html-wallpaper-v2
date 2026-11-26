QT += gui qml quick webenginequick network
CONFIG += c++17
LIBS += -lLayerShellQtInterface

SOURCES += src/main.cpp src/systemstats.cpp
HEADERS += src/systemstats.h
RESOURCES += src/qml.qrc

TARGET = omarchy-html-wallpaper
DESTDIR = $$PWD/bin
