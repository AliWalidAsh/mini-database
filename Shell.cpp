#include "Shell.h"
#include <iostream>
#include <fstream>

Shell::Shell(Database* d, RecordStore* s, string file) : parser(&s->getSchema())
{
    db = d;
    store = s;
    dataFile = file;
    runDepth = 0;
}

void Shell::run()
{
    string line;
    while (true)
    {
        cout << "db> ";
        // getline fails at the end of the input, without this check we would loop forever
        if (!getline(cin, line))
            break;
        if (!runLine(line, false))
            break;
    }
}

bool Shell::runLine(string line, bool fromFile)
{
    // empty lines and lines starting with # are skipped
    size_t start = line.find_first_not_of(" \t\r");
    if (start == string::npos || line[start] == '#')
        return true;

    if (fromFile)
        cout << endl << "db> " << line << endl;

    Query q;
    string error;
    if (!parser.parse(line, q, error))
    {
        cout << "Error: " << error << endl;
        return true;
    }

    if (q.type == "EXIT")
        return false;

    if (q.type == "HELP")
        help();
    else if (q.type == "FIELDS")
    {
        Schema& schema = store->getSchema();
        for (int i = 0; i < (int)schema.names.size(); i++)
            cout << "  " << schema.names[i] << (schema.isNumber[i] ? " (number)" : " (text)") << endl;
    }
    else if (q.type == "RUN")
    {
        // a file that runs itself would never end, so we limit the depth
        if (runDepth >= 5)
            cout << "Error: too many RUN files inside each other" << endl;
        else
            runFile(q.path);
    }
    else if (q.type == "SAVE")
    {
        if (store->save(dataFile))
            cout << "Saved " << store->getLiveCount() << " records to " << dataFile << endl;
        else
            cout << "Error: could not save to " << dataFile << endl;
    }
    else if (q.type == "GET")
    {
        int row = store->findRow(q.id);
        if (row == -1)
            cout << "Error: no record with id " << q.id << endl;
        else
            printer.printRecord(*store, row);
    }
    else if (q.type == "ADD")
    {
        if (db->addRecord(q.values, error))
            cout << "Added record " << q.values[0] << endl;
        else
            cout << "Error: " << error << endl;
    }
    else if (q.type == "UPDATE")
    {
        if (db->updateRecord(q.id, q.field, q.value, error))
            cout << "Updated record " << q.id << endl;
        else
            cout << "Error: " << error << endl;
    }
    else if (q.type == "DELETE")
    {
        if (db->deleteRecord(q.id, error))
            cout << "Deleted record " << q.id << endl;
        else
            cout << "Error: " << error << endl;
    }
    else if (q.type == "CREATE")
    {
        if (db->createIndex(q.kind, q.field, error))
            cout << "Created " << q.kind << " index on " << store->getSchema().names[q.field] << endl;
        else
            cout << "Error: " << error << endl;
    }
    else if (q.type == "DROP")
    {
        if (db->dropIndex(q.kind, q.field, error))
            cout << "Dropped " << q.kind << " index on " << store->getSchema().names[q.field] << endl;
        else
            cout << "Error: " << error << endl;
    }
    else if (q.type == "INDEXES")
        db->listIndexes();
    else if (q.type == "TREE")
        db->showTree(q.field);
    else if (q.bench)
        db->bench(q, 1000);
    else
    {
        Result r = db->run(q);
        if (r.error != "")
            cout << "Error: " << r.error << endl;
        else if (r.isStats)
        {
            cout << "count: " << r.count << endl;
            if (r.count > 0)
                cout << "average " << store->getSchema().names[q.field] << ": " << r.average << endl;
            else
                cout << "average: none, no records match" << endl;
            cout << "Method: " << r.method << endl;
        }
        else
        {
            // long results are cut at 30 rows, unless the user asked for a number
            int maxRows = 30;
            if (q.k > maxRows)
                maxRows = q.k;
            printer.printRows(*store, r, maxRows);
        }
    }
    return true;
}

// EXIT inside a file only stops that file
void Shell::runFile(string fileName)
{
    ifstream in(fileName);
    if (!in)
    {
        cout << "Error: could not open " << fileName << endl;
        return;
    }

    runDepth++;
    string line;
    while (getline(in, line))
    {
        if (!runLine(line, true))
            break;
    }
    runDepth--;
}

void Shell::help()
{
    cout << "Operators: = < <= > >=   (put text with spaces in \"quotes\")\n"
            "  FIND f op v [AND f op v]   FIND type1 = fire AND speed > 80\n"
            "  RANGE f low high           RANGE speed 50 80\n"
            "  SORT f ASC|DESC [LIMIT n]  SORT total DESC LIMIT 10\n"
            "  TOP k f                    TOP 5 attack\n"
            "  BOTTOM k f                 BOTTOM 5 speed\n"
            "  MIN f                      MIN height\n"
            "  MAX f                      MAX weight\n"
            "  STATS f [WHERE cond [AND cond]]   STATS total WHERE type1 = water\n"
            "  GET id                     GET 25\n"
            "  ADD v1,v2,...              ADD 494,testmon,fire,none,4,50,50,50,50,50,50,300,10,100\n"
            "  UPDATE id f = v            UPDATE 25 speed = 100\n"
            "  DELETE id                  DELETE 25\n"
            "  SAVE                       SAVE\n"
            "  CREATE INDEX HASH|AVL f    CREATE INDEX HASH type1\n"
            "  DROP INDEX HASH|AVL f      DROP INDEX HASH type1\n"
            "  INDEXES                    INDEXES\n"
            "  TREE f                     TREE generation\n"
            "  BENCH query                BENCH RANGE speed 50 80\n"
            "  FIELDS                     FIELDS\n"
            "  RUN file                   RUN commands/sample_commands.txt\n"
            "  HELP                       HELP\n"
            "  EXIT                       EXIT\n";
}
