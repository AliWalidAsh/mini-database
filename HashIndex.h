#ifndef HASHINDEX_H
#define HASHINDEX_H

#include <string>
#include <vector>
#include "Index.h"
using namespace std;

// one value in the table and all the rows that have it
struct KeyNode
{
    string key;
    vector<int> rows;
    KeyNode* next;
};

// hash index: hash table with chaining (a linked list in every bucket)
// good for exact match, can't do ordered questions
class HashIndex : public Index
{
private:
    vector<KeyNode*> buckets;
    int keyCount;
    int field;

    int hash(string key);
    void grow();

public:
    HashIndex(int f);
    ~HashIndex();

    string getKind();
    int getField();

    void add(string key, int row);
    void remove(string key, int row);
    vector<int> findEqual(string key);

    bool supportsOrder();
    vector<int> findRange(string low, string high);
    vector<int> getSorted(bool ascending);
    vector<int> getFirstK(int k, bool highest);
    vector<int> getMin();
    vector<int> getMax();

    int countKeys();
    void printInfo();
};

#endif
