#include "AVLIndex.h"
#include <iostream>
#include <algorithm>

// we started from the AVL Trees.cpp code from the lecture and changed it:
// - keys are strings so it works for any field, compare() decides the order
// - many records can have the same value, so instead of skipping duplicates
//   one node keeps all their row numbers in a vector
// - a node is only deleted when its last row is removed

AVLIndex::AVLIndex(int f, bool number)
{
    root = nullptr;
    field = f;
    isNumber = number;
}

AVLIndex::~AVLIndex()
{
    destroy(root);
}

void AVLIndex::destroy(AVLNode* node)
{
    if (node == nullptr)
        return;
    destroy(node->left);
    destroy(node->right);
    delete node;
}

// true if s is a number like 12, -3 or 4.5, so stod() never gets something it can't read
bool looksLikeNumber(string s)
{
    if (s.length() == 0)
        return false;
    int start = 0;
    if (s[0] == '-')
        start = 1;
    if (start == (int)s.length())
        return false;
    bool dot = false;
    for (int i = start; i < (int)s.length(); i++)
    {
        if (s[i] == '.' && !dot)
            dot = true;
        else if (s[i] < '0' || s[i] > '9')
            return false;
    }
    return true;
}

// number fields have to be compared as numbers, as strings "100" < "9"
int AVLIndex::compare(string a, string b)
{
    // if a number field has an empty or broken value we fall back to comparing text
    if (isNumber && looksLikeNumber(a) && looksLikeNumber(b))
    {
        double x = stod(a);
        double y = stod(b);
        if (x < y)
            return -1;
        if (x > y)
            return 1;
        return 0;
    }

    if (a < b)
        return -1;
    if (a > b)
        return 1;
    return 0;
}

int AVLIndex::height(AVLNode* node)
{
    if (node == nullptr)
        return 0;
    return node->height;
}

int AVLIndex::getBalance(AVLNode* node)
{
    if (node == nullptr)
        return 0;
    return height(node->left) - height(node->right);
}

AVLNode* AVLIndex::rotateRight(AVLNode* y)
{
    AVLNode* x = y->left;
    AVLNode* T2 = x->right;

    x->right = y;
    y->left = T2;

    y->height = 1 + max(height(y->left), height(y->right));
    x->height = 1 + max(height(x->left), height(x->right));
    return x;
}

AVLNode* AVLIndex::rotateLeft(AVLNode* x)
{
    AVLNode* y = x->right;
    AVLNode* T2 = y->left;

    y->left = x;
    x->right = T2;

    x->height = 1 + max(height(x->left), height(x->right));
    y->height = 1 + max(height(y->left), height(y->right));
    return y;
}

// the 4 cases from the lecture. we check the child's balance instead of
// comparing keys (like the lecture's delete does) so insert and delete can share it
AVLNode* AVLIndex::balance(AVLNode* node)
{
    node->height = 1 + max(height(node->left), height(node->right));
    int b = getBalance(node);

    // left left
    if (b > 1 && getBalance(node->left) >= 0)
        return rotateRight(node);

    // left right
    if (b > 1 && getBalance(node->left) < 0)
    {
        node->left = rotateLeft(node->left);
        return rotateRight(node);
    }

    // right right
    if (b < -1 && getBalance(node->right) <= 0)
        return rotateLeft(node);

    // right left
    if (b < -1 && getBalance(node->right) > 0)
    {
        node->right = rotateRight(node->right);
        return rotateLeft(node);
    }

    return node;
}

AVLNode* AVLIndex::insert(AVLNode* node, string key, int row)
{
    if (node == nullptr)
    {
        AVLNode* n = new AVLNode;
        n->key = key;
        n->rows.push_back(row);
        n->left = nullptr;
        n->right = nullptr;
        n->height = 1;
        return n;
    }

    int c = compare(key, node->key);
    if (c < 0)
        node->left = insert(node->left, key, row);
    else if (c > 0)
        node->right = insert(node->right, key, row);
    else
    {
        // same value, the tree shape doesn't change
        node->rows.push_back(row);
        return node;
    }

    return balance(node);
}

AVLNode* AVLIndex::minNode(AVLNode* node)
{
    AVLNode* current = node;
    while (current->left != nullptr)
        current = current->left;
    return current;
}

// deletes the whole node with this key (same steps as the lecture)
AVLNode* AVLIndex::deleteNode(AVLNode* node, string key)
{
    if (node == nullptr)
        return node;

    int c = compare(key, node->key);
    if (c < 0)
        node->left = deleteNode(node->left, key);
    else if (c > 0)
        node->right = deleteNode(node->right, key);
    else
    {
        if (node->left == nullptr || node->right == nullptr)
        {
            AVLNode* temp;
            if (node->left != nullptr)
                temp = node->left;
            else
                temp = node->right;

            if (temp == nullptr)
            {
                temp = node;
                node = nullptr;
            }
            else
                *node = *temp;
            delete temp;
        }
        else
        {
            // copy the rows too, not only the key, or they get lost
            AVLNode* temp = minNode(node->right);
            node->key = temp->key;
            node->rows = temp->rows;
            node->right = deleteNode(node->right, temp->key);
        }
    }

    if (node == nullptr)
        return node;

    return balance(node);
}

// takes one row out of its node, and only deletes the node if it has no rows left
AVLNode* AVLIndex::removeRow(AVLNode* node, string key, int row)
{
    AVLNode* current = node;
    while (current != nullptr)
    {
        int c = compare(key, current->key);
        if (c == 0)
            break;
        if (c < 0)
            current = current->left;
        else
            current = current->right;
    }
    if (current == nullptr)
        return node;

    for (int i = 0; i < (int)current->rows.size(); i++)
    {
        if (current->rows[i] == row)
        {
            current->rows.erase(current->rows.begin() + i);
            break;
        }
    }

    if (current->rows.size() == 0)
        return deleteNode(node, key);
    return node;
}

string AVLIndex::getKind()
{
    return "AVL";
}

int AVLIndex::getField()
{
    return field;
}

void AVLIndex::add(string key, int row)
{
    root = insert(root, key, row);
}

void AVLIndex::remove(string key, int row)
{
    root = removeRow(root, key, row);
}

vector<int> AVLIndex::findEqual(string key)
{
    AVLNode* current = root;
    while (current != nullptr)
    {
        int c = compare(key, current->key);
        if (c == 0)
            return current->rows;
        if (c < 0)
            current = current->left;
        else
            current = current->right;
    }
    vector<int> none;
    return none;
}

bool AVLIndex::supportsOrder()
{
    return true;
}

// we skip a whole subtree when it can't have anything in the range,
// so we don't visit every node like a full scan would
void AVLIndex::collectRange(AVLNode* node, string low, string high, vector<int>& result)
{
    if (node == nullptr)
        return;

    if (compare(low, node->key) < 0)
        collectRange(node->left, low, high, result);

    if (compare(low, node->key) <= 0 && compare(node->key, high) <= 0)
    {
        for (int i = 0; i < (int)node->rows.size(); i++)
            result.push_back(node->rows[i]);
    }

    if (compare(node->key, high) < 0)
        collectRange(node->right, low, high, result);
}

vector<int> AVLIndex::findRange(string low, string high)
{
    vector<int> result;
    collectRange(root, low, high, result);
    return result;
}

// in-order gives the values small to big, so for descending we just go right first
void AVLIndex::inorder(AVLNode* node, bool ascending, vector<int>& result)
{
    if (node == nullptr)
        return;

    if (ascending)
        inorder(node->left, ascending, result);
    else
        inorder(node->right, ascending, result);

    for (int i = 0; i < (int)node->rows.size(); i++)
        result.push_back(node->rows[i]);

    if (ascending)
        inorder(node->right, ascending, result);
    else
        inorder(node->left, ascending, result);
}

vector<int> AVLIndex::getSorted(bool ascending)
{
    vector<int> result;
    inorder(root, ascending, result);
    return result;
}

// same as inorder but it stops once we have k rows
void AVLIndex::firstK(AVLNode* node, int k, bool highest, vector<int>& result)
{
    if (node == nullptr || (int)result.size() >= k)
        return;

    if (highest)
        firstK(node->right, k, highest, result);
    else
        firstK(node->left, k, highest, result);

    for (int i = 0; i < (int)node->rows.size() && (int)result.size() < k; i++)
        result.push_back(node->rows[i]);

    if (highest)
        firstK(node->left, k, highest, result);
    else
        firstK(node->right, k, highest, result);
}

vector<int> AVLIndex::getFirstK(int k, bool highest)
{
    vector<int> result;
    firstK(root, k, highest, result);
    return result;
}

vector<int> AVLIndex::getMin()
{
    vector<int> none;
    if (root == nullptr)
        return none;
    return minNode(root)->rows;
}

vector<int> AVLIndex::getMax()
{
    vector<int> none;
    if (root == nullptr)
        return none;

    AVLNode* current = root;
    while (current->right != nullptr)
        current = current->right;
    return current->rows;
}

int AVLIndex::countNodes(AVLNode* node)
{
    if (node == nullptr)
        return 0;
    return 1 + countNodes(node->left) + countNodes(node->right);
}

int AVLIndex::countNodes()
{
    return countNodes(root);
}

int AVLIndex::countKeys()
{
    return countNodes(root);
}

int AVLIndex::getHeight()
{
    return height(root);
}

// draws the tree on its side: the root is on the left, the right child is above
// and the left child below. each level is 6 spaces more to the right
void AVLIndex::draw(AVLNode* node, int depth)
{
    if (node == nullptr)
        return;

    draw(node->right, depth + 1);
    for (int i = 0; i < depth; i++)
        cout << "      ";
    cout << node->key << " (" << node->rows.size() << ")" << endl;
    draw(node->left, depth + 1);
}

void AVLIndex::printInfo()
{
    int nodes = countNodes(root);
    cout << "AVL index, height " << getHeight() << ", " << nodes << " nodes" << endl;

    // 31 nodes is a full tree of height 5, more than that doesn't fit on the screen
    if (nodes == 0)
        cout << "(the tree is empty)" << endl;
    else if (nodes <= 31)
        draw(root, 0);
    else
        cout << "(too big to draw, more than 31 nodes)" << endl;
}
