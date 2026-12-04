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
    // very long digit strings make stod() throw, so we don't accept them as numbers
    if (s.length() == 0 || s.length() > 15)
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

// ---------- running queries ----------

// rows that match one condition, using an index if there is a good one
vector<int> Database::findRows(Condition c, string& method)
{
    string name = store->getSchema().names[c.field];

    if (c.op == "=")
    {
        Index* index = findIndex(c.field, false);
        if (index != nullptr)
        {
            method = index->getKind() + " index on " + name;
            return index->findEqual(store->makeKey(c.field, c.value));
        }
    }
    else
    {
        // < <= > >= : ask the AVL tree for a range from its min or up to its max,
        // then matches() drops the value itself for < and >
        Index* index = findIndex(c.field, true);
        if (index != nullptr && index->countKeys() > 0)
        {
            string value = store->makeKey(c.field, c.value);
            string low = value;
            string high = value;
            if (c.op == "<" || c.op == "<=")
                low = store->getKey(index->getMin()[0], c.field);
            else
                high = store->getKey(index->getMax()[0], c.field);

            vector<int> result;
            if (compareKeys(c.field, low, high) <= 0)
            {
                vector<int> found = index->findRange(low, high);
                for (int i = 0; i < (int)found.size(); i++)
                {
                    if (matches(found[i], c))
                        result.push_back(found[i]);
                }
            }
            method = "AVL index on " + name;
            return result;
        }
    }

    method = "full scan (no index on " + name + " for this)";
    return fullScan(c);
}

Result Database::run(Query q)
{
    Result r;
    r.isStats = false;
    r.count = 0;
    r.average = 0;
    r.error = "";
    r.method = "";

    Schema& schema = store->getSchema();
    int fieldCount = schema.names.size();

    if (q.type == "FIND" || q.type == "STATS")
    {
        if (q.hasCond1 && !checkValue(q.cond1.field, q.cond1.value, r.error))
            return r;
        if (q.hasCond2 && !checkValue(q.cond2.field, q.cond2.value, r.error))
            return r;
        if (q.type == "STATS" && (q.field < 0 || q.field >= fieldCount || !schema.isNumber[q.field]))
        {
            r.error = "STATS needs a number field";
            return r;
        }

        if (!q.hasCond1)
        {
            r.rows = allRows();
            r.method = "all records";
        }
        else if (!q.hasCond2)
        {
            r.rows = findRows(q.cond1, r.method);
        }
        else
        {
            // two conditions: use the one that has an index to get a few rows,
            // then check the other condition only on those rows
            Condition first = q.cond1;
            Condition second = q.cond2;
            bool firstHasIndex = findIndex(first.field, first.op != "=") != nullptr;
            bool secondHasIndex = findIndex(second.field, second.op != "=") != nullptr;
            if (!firstHasIndex && secondHasIndex)
            {
                first = q.cond2;
                second = q.cond1;
            }

            vector<int> found = findRows(first, r.method);
            for (int i = 0; i < (int)found.size(); i++)
            {
                if (matches(found[i], second))
                    r.rows.push_back(found[i]);
            }
            r.method += ", then checked " + schema.names[second.field] + " on " + to_string(found.size()) + " rows";
        }

        if (q.type == "STATS")
        {
            r.isStats = true;
            r.count = r.rows.size();
            double total = 0;
            for (int i = 0; i < r.count; i++)
            {
                string value = store->getKey(r.rows[i], q.field);
                if (isNumberText(value))
                    total += stod(value);
            }
            if (r.count > 0)
                r.average = total / r.count;
        }
        return r;
    }

    if (q.field < 0 || q.field >= fieldCount)
    {
        r.error = "there is no such field";
        return r;
    }
    string name = schema.names[q.field];
    Index* index = findIndex(q.field, true);

    if (q.type == "RANGE")
    {
        if (!schema.isNumber[q.field])
        {
            r.error = "RANGE needs a number field, " + name + " is text";
            return r;
        }
        if (!checkValue(q.field, q.low, r.error) || !checkValue(q.field, q.high, r.error))
            return r;
        if (stod(q.low) > stod(q.high))
        {
            r.error = "the low value is bigger than the high value";
            return r;
        }

        string low = store->makeKey(q.field, q.low);
        string high = store->makeKey(q.field, q.high);
        if (index != nullptr)
        {
            r.rows = index->findRange(low, high);
            r.method = "AVL index on " + name;
        }
        else
        {
            vector<int> all = allRows();
            for (int i = 0; i < (int)all.size(); i++)
            {
                string key = store->getKey(all[i], q.field);
                if (compareKeys(q.field, key, low) >= 0 && compareKeys(q.field, key, high) <= 0)
                    r.rows.push_back(all[i]);
            }
            mergeSort(r.rows, q.field, true);
            r.method = "full scan + merge sort (no AVL index on " + name + ")";
        }
    }
    else if (q.type == "SORT" || q.type == "TOP" || q.type == "BOTTOM")
    {
        bool ascending = q.ascending;
        if (q.type == "TOP")
            ascending = false;
        if (q.type == "BOTTOM")
            ascending = true;

        if (q.type != "SORT" && q.k < 1)
        {
            r.error = "k has to be 1 or more";
            return r;
        }

        if (index != nullptr)
        {
            if (q.k > 0)
                r.rows = index->getFirstK(q.k, !ascending);
            else
                r.rows = index->getSorted(ascending);
            r.method = "AVL index on " + name;
        }
        else
        {
            r.rows = allRows();
            mergeSort(r.rows, q.field, ascending);
            if (q.k > 0 && q.k < (int)r.rows.size())
                r.rows.resize(q.k);
            r.method = "full scan + merge sort (no AVL index on " + name + ")";
        }
    }
    else if (q.type == "MIN" || q.type == "MAX")
    {
        if (index != nullptr)
        {
            if (q.type == "MIN")
                r.rows = index->getMin();
            else
                r.rows = index->getMax();
            r.method = "AVL index on " + name;
        }
        else
        {
            // one pass to find the best value, keeping every row that ties with it
            vector<int> all = allRows();
            for (int i = 0; i < (int)all.size(); i++)
            {
                if (r.rows.size() == 0)
                {
                    r.rows.push_back(all[i]);
                    continue;
                }
                int c = compareKeys(q.field, store->getKey(all[i], q.field), store->getKey(r.rows[0], q.field));
                if (q.type == "MAX")
                    c = -c;
                if (c < 0)
                {
                    r.rows.clear();
                    r.rows.push_back(all[i]);
                }
                else if (c == 0)
                    r.rows.push_back(all[i]);
            }
            r.method = "full scan (no AVL index on " + name + ")";
        }
    }
    else
    {
        r.error = q.type + " is not a query";
    }

    return r;
}

// BENCH results (1000 runs each, 493 records):
// measured on our laptop (Windows 10, MinGW g++ -std=c++17, no optimization), us per query:
//                              with index   full scan   speed-up
//   FIND name = pikachu (hash)      4.9         989        ~200x
//   RANGE speed 100 105 (AVL)      63          2202         ~35x
//   SORT speed ASC (AVL)           30         15632        ~520x
// (a second run gave 211x, 32x and 832x. the hash and range ones stay close, the SORT
//  one moves a lot because 30 us with the index is so small that a few us change it)
//
// What to expect and why:
// - FIND with = on a hash index: the lookup itself doesn't grow with the number of
//   records, only with the number of matches. A full scan checks every record.
// - RANGE on an AVL index: about O(log n + matches), so a narrow range gains the most.
//   A full scan is O(n) and then still has to merge sort the matches.
// - SORT: the tree is already in order (O(n)), a full scan has to sort (O(n log n)).
// - a query that matches most records gains little, copying the result dominates.
//
// runs the same query many times with the indexes and then with no indexes.
// we hide the indexes by moving them out of the vector for a moment,
// so it is the exact same run() code both times and only the method changes
void Database::bench(Query q, int times)
{
    Result check = run(q);
    if (check.error != "")
    {
        cout << "Error: " << check.error << endl;
        return;
    }

    chrono::steady_clock::time_point start = chrono::steady_clock::now();
    for (int i = 0; i < times; i++)
        run(q);
    chrono::steady_clock::time_point end = chrono::steady_clock::now();
    double withIndex = chrono::duration_cast<chrono::microseconds>(end - start).count();

    vector<Index*> saved = indexes;
    indexes.clear();
    start = chrono::steady_clock::now();
    for (int i = 0; i < times; i++)
        run(q);
    end = chrono::steady_clock::now();
    indexes = saved;
    double scan = chrono::duration_cast<chrono::microseconds>(end - start).count();

    cout << "Ran it " << times << " times each way (" << check.rows.size() << " rows in the result)" << endl;
    cout << "  with index (" << check.method << "): " << withIndex << " us total, "
         << withIndex / times << " us per query" << endl;
    cout << "  full scan: " << scan << " us total, " << scan / times << " us per query" << endl;
    if (withIndex > 0)
        cout << "  speed-up: " << scan / withIndex << "x" << endl;
    else
        cout << "  speed-up: too fast to measure with the index" << endl;
}
