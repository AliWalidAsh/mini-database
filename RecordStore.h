#ifndef RECORDSTORE_H
#define RECORDSTORE_H

#include <string>
#include <vector>
#include "Record.h"
using namespace std;

// keeps all the records in a vector and loads/saves the data file
class RecordStore
{
private:
    Schema schema;
    vector<Record> rows;

public:
    RecordStore();

    bool load(string fileName);
    bool save(string fileName);

    Schema& getSchema();
    int getRowCount();     // counts deleted rows too
    int getLiveCount();
    Record& getRow(int row);
    int findRow(string id);   // row of the record with this id, or -1

    int addRecord(vector<string> values, string& error);   // the new row, or -1
    bool setValue(int row, int field, string value, string& error);
    bool deleteRow(int row);

    string getKey(int row, int field);        // the value the way the indexes use it
    string makeKey(int field, string value);  // lowercase text, cleaned up numbers
};

#endif
