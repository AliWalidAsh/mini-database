#include "Database.h"
#include "HashIndex.h"
#include "AVLIndex.h"
#include <iostream>
#include <chrono>

Database::Database(RecordStore* s)
{
    store = s;
}

Database::~Database()
{
    for (int i = 0; i < (int)indexes.size(); i++)
        delete indexes[i];
}

// ---------- small helpers ----------

// true if s is a number like 12, -3 or 4.5 (we check it ourselves so stod never crashes)
bool isNumberText(string s)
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

int Database::compareKeys(int field, string a, string b)
{
    if (store->getSchema().isNumber[field] && isNumberText(a) && isNumberText(b))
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

bool Database::checkValue(int field, string value, string& error)
{
    Schema& schema = store->getSchema();
    if (field < 0 || field >= (int)schema.names.size())
    {
        error = "there is no such field";
        return false;
    }
    if (schema.isNumber[field] && !isNumberText(value))
    {
        error = schema.names[field] + " is a number field, " + value + " is not a number";
        return false;
    }
    return true;
}

vector<int> Database::allRows()
{
    vector<int> rows;
    for (int i = 0; i < store->getRowCount(); i++)
    {
        if (!store->getRow(i).deleted)
            rows.push_back(i);
    }
    return rows;
}

bool Database::matches(int row, Condition c)
{
    string key = store->getKey(row, c.field);
    string value = store->makeKey(c.field, c.value);
    int r = compareKeys(c.field, key, value);

    if (c.op == "=")
        return r == 0;
    if (c.op == "<")
        return r < 0;
    if (c.op == "<=")
        return r <= 0;
    if (c.op == ">")
        return r > 0;
    if (c.op == ">=")
        return r >= 0;
    return false;
}

vector<int> Database::fullScan(Condition c)
{
    vector<int> result;
    for (int i = 0; i < store->getRowCount(); i++)
    {
        if (!store->getRow(i).deleted && matches(i, c))
            result.push_back(i);
    }
    return result;
}

// ---------- index management ----------

// for = any index works but we prefer the hash one (O(1) instead of O(log n)).
// for ordered questions only an index that supportsOrder() can be used
Index* Database::findIndex(int field, bool needOrder)
{
    Index* found = nullptr;
    for (int i = 0; i < (int)indexes.size(); i++)
    {
        if (indexes[i]->getField() != field)
            continue;
        if (needOrder && !indexes[i]->supportsOrder())
            continue;
        if (!needOrder && indexes[i]->getKind() == "HASH")
            return indexes[i];
        found = indexes[i];
    }
    return found;
}

bool Database::createIndex(string kind, int field, string& error)
{
    Schema& schema = store->getSchema();
    if (field < 0 || field >= (int)schema.names.size())
    {
        error = "there is no such field";
        return false;
    }

    for (int i = 0; i < (int)indexes.size(); i++)
    {
        if (indexes[i]->getField() == field && indexes[i]->getKind() == kind)
        {
            error = "there is already an index like that (" + kind + " on " + schema.names[field] + ")";
            return false;
        }
    }

    Index* index;
    if (kind == "HASH")
        index = new HashIndex(field);
    else if (kind == "AVL")
        index = new AVLIndex(field, schema.isNumber[field]);
    else
    {
        error = "the index kind has to be HASH or AVL";
        return false;
    }

    // put every record that is not deleted in the new index
    for (int i = 0; i < store->getRowCount(); i++)
    {
        if (!store->getRow(i).deleted)
            index->add(store->getKey(i, field), i);
    }

    indexes.push_back(index);
    return true;
}

bool Database::dropIndex(string kind, int field, string& error)
{
    for (int i = 0; i < (int)indexes.size(); i++)
    {
        if (indexes[i]->getField() == field && indexes[i]->getKind() == kind)
        {
            delete indexes[i];
            indexes.erase(indexes.begin() + i);
            return true;
        }
    }
    error = "there is no " + kind + " index on that field";
    return false;
}

void Database::listIndexes()
{
    if (indexes.size() == 0)
    {
        cout << "No indexes yet, every query does a full scan" << endl;
        return;
    }

    Schema& schema = store->getSchema();
    for (int i = 0; i < (int)indexes.size(); i++)
    {
        cout << i + 1 << ". " << indexes[i]->getKind() << " on " << schema.names[indexes[i]->getField()]
             << " (" << indexes[i]->countKeys() << " different values)" << endl;
    }
}

void Database::showTree(int field)
{
    for (int i = 0; i < (int)indexes.size(); i++)
    {
        if (indexes[i]->getField() == field && indexes[i]->getKind() == "AVL")
        {
            indexes[i]->printInfo();
            return;
        }
    }
    cout << "There is no AVL index on that field, make one with CREATE INDEX AVL <field>" << endl;
}

// ---------- record changes (every index has to stay correct) ----------

bool Database::addRecord(vector<string> values, string& error)
{
    int row = store->addRecord(values, error);
    if (row == -1)
        return false;

    for (int i = 0; i < (int)indexes.size(); i++)
        indexes[i]->add(store->getKey(row, indexes[i]->getField()), row);
    return true;
}

// the indexes on this field get the old value taken out and the new one put in.
// indexes on other fields don't change because the row number stays the same
bool Database::updateRecord(string id, int field, string value, string& error)
{
    int row = store->findRow(id);
    if (row == -1)
    {
        error = "no record with id " + id;
        return false;
    }
    if (!checkValue(field, value, error))
        return false;

    string oldKey = store->getKey(row, field);
    if (!store->setValue(row, field, value, error))
        return false;
    string newKey = store->getKey(row, field);

    for (int i = 0; i < (int)indexes.size(); i++)
    {
        if (indexes[i]->getField() == field)
        {
            indexes[i]->remove(oldKey, row);
            indexes[i]->add(newKey, row);
        }
    }
    return true;
}

bool Database::deleteRecord(string id, string& error)
{
    int row = store->findRow(id);
    if (row == -1)
    {
        error = "no record with id " + id;
        return false;
    }

    // take it out of the indexes first, while we can still read its values
    for (int i = 0; i < (int)indexes.size(); i++)
        indexes[i]->remove(store->getKey(row, indexes[i]->getField()), row);

    store->deleteRow(row);
    return true;
}

// ---------- merge sort (we can't use std::sort) ----------

void Database::merge(vector<int>& rows, int left, int middle, int right, int field, bool ascending)
{
    vector<int> temp;
    int i = left;
    int j = middle + 1;

    while (i <= middle && j <= right)
    {
        int r = compareKeys(field, store->getKey(rows[i], field), store->getKey(rows[j], field));
        if (!ascending)
            r = -r;
        // <= keeps equal values in the order they were, so the sort is stable
        if (r <= 0)
        {
            temp.push_back(rows[i]);
            i++;
        }
        else
        {
            temp.push_back(rows[j]);
            j++;
        }
    }
    while (i <= middle)
    {
        temp.push_back(rows[i]);
        i++;
    }
    while (j <= right)
    {
        temp.push_back(rows[j]);
        j++;
    }

    for (int k = 0; k < (int)temp.size(); k++)
        rows[left + k] = temp[k];
}

void Database::mergeSortPart(vector<int>& rows, int left, int right, int field, bool ascending)
{
    if (left >= right)
        return;
    int middle = (left + right) / 2;
    mergeSortPart(rows, left, middle, field, ascending);
    mergeSortPart(rows, middle + 1, right, field, ascending);
    merge(rows, left, middle, right, field, ascending);
}

// merge sort because it is always O(n log n), even when the data is already sorted
void Database::mergeSort(vector<int>& rows, int field, bool ascending)
{
    mergeSortPart(rows, 0, (int)rows.size() - 1, field, ascending);
}

