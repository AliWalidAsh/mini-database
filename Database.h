#ifndef DATABASE_H
#define DATABASE_H

#include <string>
#include <vector>
#include "RecordStore.h"
#include "Index.h"
#include "Query.h"
using namespace std;

// what a query gives back
struct Result
{
    vector<int> rows;
    string method;      // which index was used, or full scan
    bool isStats;
    int count;
    double average;
    string error;       // empty if the query worked
};

// owns the indexes, keeps them up to date when records change,
// and runs queries with an index when there is a good one, or a full scan
class Database
{
private:
    RecordStore* store;
    vector<Index*> indexes;

    Index* findIndex(int field, bool needOrder);
    bool matches(int row, Condition c);
    vector<int> fullScan(Condition c);
    vector<int> allRows();
    vector<int> findRows(Condition c, string& method);
    int compareKeys(int field, string a, string b);
    bool checkValue(int field, string value, string& error);
    void mergeSort(vector<int>& rows, int field, bool ascending);
    void merge(vector<int>& rows, int left, int middle, int right, int field, bool ascending);
    void mergeSortPart(vector<int>& rows, int left, int right, int field, bool ascending);

public:
    Database(RecordStore* s);
    ~Database();

    bool createIndex(string kind, int field, string& error);
    bool dropIndex(string kind, int field, string& error);
    void listIndexes();
    void showTree(int field);

    bool addRecord(vector<string> values, string& error);
    bool updateRecord(string id, int field, string value, string& error);
    bool deleteRecord(string id, string& error);

    Result run(Query q);
    void bench(Query q, int times);
};

#endif
