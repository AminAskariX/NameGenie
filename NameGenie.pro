QT += core sql gui widgets
CONFIG += c++17
TARGET = NameGenie
TEMPLATE = app
SOURCES += src/main.cpp \
           src/FileRenamer.cpp
HEADERS += src/FileRenamer.h
HEADERS += src/Localization.h
HEADERS += src/HistoryStore.h
