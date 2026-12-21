QT += core sql gui widgets network concurrent
CONFIG += c++17
TARGET = NameGenie
TEMPLATE = app
SOURCES += src/main.cpp \
           src/FileRenamer.cpp
HEADERS += src/FileRenamer.h
HEADERS += src/Localization.h
HEADERS += src/HistoryStore.h

HEADERS += src/Presets.h src/UpdateClient.h
RESOURCES += resources/brand.qrc
win32:RC_ICONS = resources/namegenie.ico
