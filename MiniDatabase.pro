TEMPLATE = app
CONFIG += console c++17
CONFIG -= app_bundle
CONFIG -= qt

SOURCES += \
    main.cpp \
    Record.cpp \
    RecordStore.cpp \
    HashIndex.cpp \
    AVLIndex.cpp \
    Database.cpp \
    CommandParser.cpp \
    ResultPrinter.cpp \
    Shell.cpp

HEADERS += \
    Record.h \
    RecordStore.h \
    Index.h \
    HashIndex.h \
    AVLIndex.h \
    Query.h \
    Database.h \
    CommandParser.h \
    ResultPrinter.h \
    Shell.h

DESTDIR = $$OUT_PWD

CONFIG += file_copies
COPIES += datafiles commandfiles

datafiles.files = $$files($$PWD/data/*)
datafiles.path = $$OUT_PWD/data

commandfiles.files = $$files($$PWD/commands/*)
commandfiles.path = $$OUT_PWD/commands