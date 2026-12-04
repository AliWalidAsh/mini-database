#ifndef SHELL_H
#define SHELL_H

#include <string>
#include "Database.h"
#include "RecordStore.h"
#include "CommandParser.h"
#include "ResultPrinter.h"
using namespace std;

// the command prompt: reads commands, runs them, HELP, RUN a file, EXIT
class Shell
{
private:
    Database* db;
    RecordStore* store;
    CommandParser parser;
    ResultPrinter printer;
    string dataFile;
    int runDepth;       // how many RUN files are inside each other right now

    bool runLine(string line, bool fromFile);   // false when the user types EXIT
    void runFile(string fileName);
    void help();

public:
    Shell(Database* d, RecordStore* s, string file);

    void run();
};

#endif
