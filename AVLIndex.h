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
    AVLNode* deleteNode(AVLNode* node, string key);
    AVLNode* minNode(AVLNode* node);
    AVLNode* balance(AVLNode* node);
    int compare(string a, string b);
    void destroy(AVLNode* node);

    void collectRange(AVLNode* node, string low, string high, vector<int>& result);
    void inorder(AVLNode* node, bool ascending, vector<int>& result);
    void firstK(AVLNode* node, int k, bool highest, vector<int>& result);
    int countNodes(AVLNode* node);
    void draw(AVLNode* node, int depth);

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
