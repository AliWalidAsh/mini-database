#ifndef AVLINDEX_H
#define AVLINDEX_H

#include <string>
#include <vector>
#include "Index.h"
using namespace std;

// one value in the tree and all the rows that have it
struct AVLNode
{
    string key;
    double number;    // used when the field is a number
    vector<int> rows;
    AVLNode* left;
    AVLNode* right;
    int height;
};

// AVL index: AVL tree ordered by one field (based on the AVL code from the lecture)
// good for ranges, sorting, min/max and top k
class AVLIndex : public Index
{
private:
    AVLNode* root;
    int field;
    bool isNumber;

    int height(AVLNode* node);
    int getBalance(AVLNode* node);
    AVLNode* rotateRight(AVLNode* y);
    AVLNode* rotateLeft(AVLNode* x);
    AVLNode* insert(AVLNode* node, string key, int row);
    AVLNode* removeRow(AVLNode* node, string key, int row);
    int compare(string a, string b);
    void destroy(AVLNode* node);

public:
    AVLIndex(int f, bool number);
    ~AVLIndex();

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

    int getHeight();
    int countNodes();
};

#endif
