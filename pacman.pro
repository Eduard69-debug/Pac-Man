QT += core gui widgets

CONFIG += c++17

TARGET = QtPacMan
TEMPLATE = app

SOURCES += \
    main.cpp \
    Entity.cpp \
    GameWidget.cpp

HEADERS += \
    GameConstants.h \
    Entity.h \
    Collectible.h \
    GameWidget.h
