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
