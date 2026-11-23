QT += gui qml quick webenginequick network
CONFIG += c++17
LIBS += -lLayerShellQtInterface

SOURCES += src/main.cpp
RESOURCES += src/qml.qrc

TARGET = omarchy-html-wallpaper
DESTDIR = $$PWD/bin
