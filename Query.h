#ifndef QUERY_H
#define QUERY_H

#include <string>
#include <vector>
using namespace std;

// one condition like  type1 = fire  or  speed > 80
struct Condition
{
    int field;
    string op;      // = < <= > >=
    string value;
};

// a command after it is parsed
// type is the command word: FIND, RANGE, SORT, TOP, BOTTOM, MIN, MAX, STATS,
// GET, ADD, UPDATE, DELETE, SAVE, CREATE, DROP, INDEXES, TREE, FIELDS, RUN, HELP, EXIT
struct Query
{
    string type;
    bool bench;          // true for BENCH <query>

    Condition cond1;
    Condition cond2;
    bool hasCond1;
    bool hasCond2;

    int field;
    string low;
    string high;
    bool ascending;
    int k;               // -1 means no limit

    string id;
    string value;
    string kind;         // HASH or AVL
    string path;
    vector<string> values;   // for ADD
};

#endif
