#ifndef RESULTPRINTER_H
#define RESULTPRINTER_H

#include "RecordStore.h"
#include "Database.h"
using namespace std;

// prints records as a table, and the method line under every result
class ResultPrinter
{
public:
    void printRows(RecordStore& store, Result r, int maxRows);
    void printRecord(RecordStore& store, int row);
};

#endif
