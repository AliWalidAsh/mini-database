#ifndef COMMANDPARSER_H
#define COMMANDPARSER_H

#include <string>
#include <vector>
#include "Record.h"
#include "Query.h"
using namespace std;

// turns one typed line into a Query
// returns false and fills error if the line is wrong
class CommandParser
{
private:
    Schema* schema;

    vector<string> splitWords(string line);

public:
    CommandParser(Schema* s);

    bool parse(string line, Query& q, string& error);
};

#endif
