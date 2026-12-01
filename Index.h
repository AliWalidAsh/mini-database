#ifndef INDEX_H
#define INDEX_H

#include <string>
#include <vector>
using namespace std;

// the Index ADT, every kind of index (hash or AVL) has these
// an index stores row numbers from the RecordStore
// some indexes can't answer ordered questions (range, sorted, top k),
// supportsOrder() tells the Database so it does a full scan instead
class Index
{
public:
    virtual ~Index() {}

    virtual string getKind() = 0;    // "HASH" or "AVL"
    virtual int getField() = 0;

    virtual void add(string key, int row) = 0;
    virtual void remove(string key, int row) = 0;
    virtual vector<int> findEqual(string key) = 0;

    virtual bool supportsOrder() = 0;
    virtual vector<int> findRange(string low, string high) = 0;
    virtual vector<int> getSorted(bool ascending) = 0;
    virtual vector<int> getFirstK(int k, bool highest) = 0;
    virtual vector<int> getMin() = 0;
    virtual vector<int> getMax() = 0;

    virtual int countKeys() = 0;
    virtual void printInfo() = 0;
};

#endif
