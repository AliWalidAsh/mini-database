#ifndef RECORD_H
#define RECORD_H

#include <string>
#include <vector>
using namespace std;

// the fields of the dataset: their names and if each one is a number
struct Schema
{
    vector<string> names;
    vector<bool> isNumber;

    int findField(string name);   // field number, or -1 if there is no such field
};

// one record, values[0] is the unique id
// deleted records stay in the vector so row numbers never change
struct Record
{
    vector<string> values;
    bool deleted;
};

#endif
