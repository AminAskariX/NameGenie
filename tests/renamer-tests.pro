QT += core sql testlib network
QT -= gui
CONFIG += console testcase c++17
TEMPLATE = app
TARGET = renamer-tests
SOURCES += test_renamer.cpp ../src/FileRenamer.cpp
HEADERS += ../src/FileRenamer.h
HEADERS += ../src/HistoryStore.h

HEADERS += ../src/Localization.h

HEADERS += ../src/Presets.h ../src/UpdateClient.h
