#include "ResultPrinter.h"
#include <iostream>
#include <iomanip>

static void printLine(vector<int>& widths)
{
    cout << "+";
    for (int i = 0; i < (int)widths.size(); i++)
        cout << string(widths[i] + 2, '-') << "+";
    cout << endl;
}

// numbers line up on the right, text on the left
static void printCells(vector<string>& cells, vector<int>& widths, Schema& schema)
{
    cout << "|";
    for (int i = 0; i < (int)cells.size(); i++)
    {
        if (schema.isNumber[i])
            cout << right;
        else
            cout << left;
        cout << " " << setw(widths[i]) << cells[i] << " |";
    }
    cout << right << endl;
}

// shows at most maxRows rows, then the count and the method that was used
void ResultPrinter::printRows(RecordStore& store, Result r, int maxRows)
{
    Schema& schema = store.getSchema();
    int shown = r.rows.size();
    if (shown > maxRows)
        shown = maxRows;

    if (shown > 0)
    {
        // every column is as wide as its longest value
        vector<int> widths;
        for (int f = 0; f < (int)schema.names.size(); f++)
        {
            int width = schema.names[f].length();
            for (int i = 0; i < shown; i++)
            {
                int length = store.getRow(r.rows[i]).values[f].length();
                if (length > width)
                    width = length;
            }
            widths.push_back(width);
        }

        printLine(widths);
        printCells(schema.names, widths, schema);
        printLine(widths);
        for (int i = 0; i < shown; i++)
            printCells(store.getRow(r.rows[i]).values, widths, schema);
        printLine(widths);
    }

    if (shown < (int)r.rows.size())
        cout << "(showing the first " << shown << ")" << endl;
    cout << r.rows.size() << " record(s). Method: " << r.method << endl;
}

// one record, a field on every line
void ResultPrinter::printRecord(RecordStore& store, int row)
{
    Schema& schema = store.getSchema();
    int width = 0;
    for (int f = 0; f < (int)schema.names.size(); f++)
    {
        if ((int)schema.names[f].length() > width)
            width = schema.names[f].length();
    }
    for (int f = 0; f < (int)schema.names.size(); f++)
        cout << "  " << left << setw(width) << schema.names[f] << right << " : " << store.getRow(row).values[f] << endl;
}
