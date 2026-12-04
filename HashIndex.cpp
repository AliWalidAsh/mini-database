#include "HashIndex.h"
#include <iostream>

static bool isPrime(int n)
{
    if (n < 2)
        return false;
    for (int d = 2; d * d <= n; d++)
    {
        if (n % d == 0)
            return false;
    }
    return true;
}

HashIndex::HashIndex(int f)
{
    field = f;
    keyCount = 0;
    buckets.assign(11, nullptr);    // a small prime to start, grow() does the rest
}

HashIndex::~HashIndex()
{
    for (int i = 0; i < (int)buckets.size(); i++)
    {
        KeyNode* current = buckets[i];
        while (current != nullptr)
        {
            KeyNode* next = current->next;
            delete current;
            current = next;
        }
    }
}

// Horner's rule with base 31. we take the remainder at every step so it never gets big
int HashIndex::hash(string key)
{
    unsigned long long h = 0;
    for (int i = 0; i < (int)key.length(); i++)
        h = (h * 31 + (unsigned char)key[i]) % buckets.size();
    return (int)h;
}

// next prime that is at least double, then every node moves to its new bucket.
// we relink the old nodes instead of making new ones
void HashIndex::grow()
{
    int size = buckets.size() * 2;
    while (!isPrime(size))
        size++;

    vector<KeyNode*> old = buckets;
    buckets.assign(size, nullptr);

    for (int i = 0; i < (int)old.size(); i++)
    {
        KeyNode* current = old[i];
        while (current != nullptr)
        {
            KeyNode* next = current->next;
            int b = hash(current->key);
            current->next = buckets[b];
            buckets[b] = current;
            current = next;
        }
    }
}

string HashIndex::getKind()
{
    return "HASH";
}

int HashIndex::getField()
{
    return field;
}

void HashIndex::add(string key, int row)
{
    int b = hash(key);
    for (KeyNode* current = buckets[b]; current != nullptr; current = current->next)
    {
        if (current->key == key)
        {
            current->rows.push_back(row);
            return;
        }
    }

    KeyNode* node = new KeyNode;
    node->key = key;
    node->rows.push_back(row);
    node->next = buckets[b];
    buckets[b] = node;
    keyCount++;

    // load factor above 0.75 means the chains are getting long
    if (keyCount * 4 > (int)buckets.size() * 3)
        grow();
}

void HashIndex::remove(string key, int row)
{
    int b = hash(key);
    KeyNode* previous = nullptr;
    KeyNode* current = buckets[b];
    while (current != nullptr && current->key != key)
    {
        previous = current;
        current = current->next;
    }
    if (current == nullptr)
        return;

    for (int i = 0; i < (int)current->rows.size(); i++)
    {
        if (current->rows[i] == row)
        {
            current->rows.erase(current->rows.begin() + i);
            break;
        }
    }

    // no rows left with this value, so unlink the node
    if (current->rows.size() == 0)
    {
        if (previous == nullptr)
            buckets[b] = current->next;
        else
            previous->next = current->next;
        delete current;
        keyCount--;
    }
}

vector<int> HashIndex::findEqual(string key)
{
    for (KeyNode* current = buckets[hash(key)]; current != nullptr; current = current->next)
    {
        if (current->key == key)
            return current->rows;
    }
    return vector<int>();
}

// a hash table keeps no order, so all the ordered questions give nothing.
// Database checks supportsOrder() and never asks
bool HashIndex::supportsOrder()
{
    return false;
}

vector<int> HashIndex::findRange(string, string)
{
    return vector<int>();
}

vector<int> HashIndex::getSorted(bool)
{
    return vector<int>();
}

vector<int> HashIndex::getFirstK(int, bool)
{
    return vector<int>();
}

vector<int> HashIndex::getMin()
{
    return vector<int>();
}

vector<int> HashIndex::getMax()
{
    return vector<int>();
}

int HashIndex::countKeys()
{
    return keyCount;
}

void HashIndex::printInfo()
{
    int longest = 0;
    for (int i = 0; i < (int)buckets.size(); i++)
    {
        int length = 0;
        for (KeyNode* current = buckets[i]; current != nullptr; current = current->next)
            length++;
        if (length > longest)
            longest = length;
    }
    cout << "Hash index, " << keyCount << " values in " << buckets.size()
         << " buckets, longest chain " << longest << endl;
}
