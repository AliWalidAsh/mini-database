#include "RecordStore.h"
#include <fstream>
#include <iostream>
#include <cctype>
#include <cstdio>

// splits a line of the file at the commas, keeping empty parts so we can report them
static vector<string> splitLine(string line)
{
    vector<string> parts;
    string part = "";
    for (int i = 0; i < (int)line.length(); i++)
    {
        if (line[i] == ',')
        {
            parts.push_back(part);
            part = "";
        }
        else if (line[i] != '\r')    // files made on Windows end lines with \r\n
            part += line[i];
    }
    parts.push_back(part);
    return parts;
}

// digits with an optional minus and one dot, at most 15 characters (same rule as Database)
static bool validNumber(string s)
{
    if (s.length() == 0 || s.length() > 15)
        return false;
    int start = 0;
    if (s[0] == '-')
        start = 1;
    bool dot = false;
    bool digit = false;
    for (int i = start; i < (int)s.length(); i++)
    {
        if (s[i] == '.' && !dot)
            dot = true;
        else if (s[i] >= '0' && s[i] <= '9')
            digit = true;
        else
            return false;
    }
    return digit;
}

// can this text be stored in this field?
static bool checkField(Schema& schema, int field, string value, string& error)
{
    if (value == "")
    {
        error = schema.names[field] + " can't be empty";
        return false;
    }
    // a comma or a new line would break the data file
    if (value.find_first_of(",\r\n") != string::npos)
    {
        error = schema.names[field] + " can't contain commas or new lines";
        return false;
    }
    if (schema.isNumber[field] && !validNumber(value))
    {
        error = schema.names[field] + " is a number field, " + value + " is not a valid number";
        return false;
    }
    return true;
}

RecordStore::RecordStore()
{
}

// the first line is name:type for every column, then one record per line.
// bad lines are skipped with a warning so one mistake doesn't stop the program
bool RecordStore::load(string fileName)
{
    ifstream in(fileName);
    if (!in)
        return false;

    string line;
    if (!getline(in, line))
        return false;

    schema.names.clear();
    schema.isNumber.clear();
    rows.clear();

    vector<string> header = splitLine(line);
    for (int i = 0; i < (int)header.size(); i++)
    {
        size_t colon = header[i].find(':');
        if (colon == string::npos || colon == 0)
            return false;
        string type = header[i].substr(colon + 1);
        if (type != "num" && type != "text")
            return false;
        schema.names.push_back(header[i].substr(0, colon));
        schema.isNumber.push_back(type == "num");
    }

    int lineNumber = 1;
    while (getline(in, line))
    {
        lineNumber++;
        if (line == "" || line == "\r")
            continue;
        string error;
        if (addRecord(splitLine(line), error) == -1)
            cout << "Warning: skipped line " << lineNumber << ": " << error << endl;
    }
    return true;
}

// we write to a temporary file first, so a failed save doesn't destroy the data
bool RecordStore::save(string fileName)
{
    string tempName = fileName + ".tmp";
    ofstream out(tempName);
    if (!out)
        return false;

    int fields = schema.names.size();
    for (int i = 0; i < fields; i++)
    {
        if (i > 0)
            out << ",";
        out << schema.names[i] << ":" << (schema.isNumber[i] ? "num" : "text");
    }
    out << "\n";

    for (int r = 0; r < (int)rows.size(); r++)
    {
        if (rows[r].deleted)
            continue;
        for (int i = 0; i < fields; i++)
        {
            if (i > 0)
                out << ",";
            out << rows[r].values[i];
        }
        out << "\n";
    }

    out.close();
    if (!out)
        return false;

    // on Windows rename() fails if the file is already there
    std::remove(fileName.c_str());
    return std::rename(tempName.c_str(), fileName.c_str()) == 0;
}

Schema& RecordStore::getSchema()
{
    return schema;
}

int RecordStore::getRowCount()
{
    return rows.size();
}

int RecordStore::getLiveCount()
{
    int count = 0;
    for (int i = 0; i < (int)rows.size(); i++)
    {
        if (!rows[i].deleted)
            count++;
    }
    return count;
}

Record& RecordStore::getRow(int row)
{
    return rows[row];
}

// a linear search: simple, and fast enough for a few hundred records
int RecordStore::findRow(string id)
{
    if (schema.names.size() == 0)
        return -1;
    string key = makeKey(0, id);
    for (int i = 0; i < (int)rows.size(); i++)
    {
        if (!rows[i].deleted && getKey(i, 0) == key)
            return i;
    }
    return -1;
}

int RecordStore::addRecord(vector<string> values, string& error)
{
    if (values.size() != schema.names.size())
    {
        error = "a record needs " + to_string(schema.names.size()) + " values, got " + to_string(values.size());
        return -1;
    }
    for (int i = 0; i < (int)values.size(); i++)
    {
        if (!checkField(schema, i, values[i], error))
            return -1;
    }
    if (findRow(values[0]) != -1)
    {
        error = "there is already a record with id " + values[0];
        return -1;
    }

    Record record;
    record.values = values;
    record.deleted = false;
    rows.push_back(record);
    return rows.size() - 1;
}

bool RecordStore::setValue(int row, int field, string value, string& error)
{
    if (row < 0 || row >= (int)rows.size() || rows[row].deleted)
    {
        error = "there is no such record";
        return false;
    }
    if (field < 0 || field >= (int)schema.names.size())
    {
        error = "there is no such field";
        return false;
    }
    if (!checkField(schema, field, value, error))
        return false;

    // the id has to stay unique
    if (field == 0)
    {
        int other = findRow(value);
        if (other != -1 && other != row)
        {
            error = "there is already a record with id " + value;
            return false;
        }
    }

    rows[row].values[field] = value;
    return true;
}

bool RecordStore::deleteRow(int row)
{
    if (row < 0 || row >= (int)rows.size() || rows[row].deleted)
        return false;
    rows[row].deleted = true;
    return true;
}

string RecordStore::getKey(int row, int field)
{
    return makeKey(field, rows[row].values[field]);
}

// equal values must give the same key, or the hash index would miss them:
// text ignores capitals, and 007, 7 and 7.0 are all the number 7
string RecordStore::makeKey(int field, string value)
{
    if (!schema.isNumber[field] || !validNumber(value))
    {
        for (int i = 0; i < (int)value.length(); i++)
            value[i] = tolower((unsigned char)value[i]);
        return value;
    }

    bool negative = value[0] == '-';
    if (negative)
        value = value.substr(1);

    size_t dot = value.find('.');
    string whole = value.substr(0, dot);
    string part = "";
    if (dot != string::npos)
        part = value.substr(dot + 1);

    while (whole.length() > 0 && whole[0] == '0')
        whole = whole.substr(1);
    while (part.length() > 0 && part[part.length() - 1] == '0')
        part = part.substr(0, part.length() - 1);

    if (whole == "")
        whole = "0";
    string key = whole;
    if (part != "")
        key += "." + part;
    if (negative && key != "0")
        key = "-" + key;
    return key;
}
