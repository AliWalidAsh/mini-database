/*
CSCE 1101 Assignment 3 - Mini Database
Ali Ahmad - 900241466
Malek Ahmed - 900251072

DATASET  (data/pokemon.csv)
  Topic: Pokemon of generations 1 to 4
  Records and fields: 493 records, 14 fields. Text: name, type1, type2.
    Numbers: id, generation, hp, attack, defense, sp_attack, sp_defense, speed,
    total, height (decimetres), weight (hectograms)
  Source: PokeAPI public CSV files, github.com/PokeAPI/pokeapi, data/v2/csv
    (pokemon, pokemon_types, types, pokemon_stats, pokemon_species)
  How it was collected: downloaded on 4 December 2026 and joined with a script.
    total is the sum of the six stats, a missing second type is written as none.
    Types are the current ones, so some old Pokemon show the fairy type.
  File format: the first line is name:type for each column, then one record per
    line. Values can't contain commas.

OVERVIEW
  The records are kept in a vector by RecordStore. Indexes store row numbers into
  that vector. A deleted record is only flagged, so row numbers never change.

    Shell --> CommandParser (line to Query)
      |
      +----> Database --> RecordStore (records, data file)
      |         |
      |         +--> Index* (any number of them)
      +----> ResultPrinter (table and method used)

                     Index (abstract)
                    /                \
            HashIndex                AVLIndex
       exact match only       exact match and ordered questions
       chaining hash table    AVL tree, one node per value

WHERE EACH FEATURE LIVES
  F1 dataset                      data/
  F2 add, update, delete, save    RecordStore, Record
  F3 abstract index               Index.h
  F4 hash index                   HashIndex
  F5 AVL index                    AVLIndex
  F6 create/drop indexes, choose  Database
  F7 commands                     CommandParser, Shell, Database::run
  F8 result table                 ResultPrinter
  F9 benchmark                    Database::bench

HOW A QUERY PICKS ITS METHOD
  =                           hash index, else AVL index, else full scan
  < <= > >=, RANGE, SORT,
  TOP, BOTTOM, MIN, MAX       AVL index, else full scan (merge sort when ordering)
  two conditions              start with one that has an index, check the other

COMMANDS  (op is = < <= > >=, text with spaces goes in "quotes")
  FIND f op v [AND f op v]    FIND type1 = fire AND speed > 80
  RANGE f lo hi               RANGE speed 50 80
  SORT f ASC|DESC [LIMIT n]   SORT total DESC LIMIT 10
  TOP k f                     TOP 5 attack
  BOTTOM k f                  BOTTOM 5 speed
  STATS f [WHERE cond [AND cond]]  STATS total WHERE type1 = water
  MIN f                       MIN height
  MAX f                       MAX weight
  GET id                      GET 25
  ADD v1,v2,...               ADD 494,testmon,fire,none,4,50,50,50,50,50,50,300,10,100
  UPDATE id f = v             UPDATE 25 speed = 100
  DELETE id                   DELETE 25
  SAVE                        SAVE
  CREATE INDEX HASH|AVL f     CREATE INDEX HASH type1
  DROP INDEX HASH|AVL f       DROP INDEX HASH type1
  INDEXES                     INDEXES
  FIELDS                      FIELDS
  TREE f                      TREE generation
  BENCH query                 BENCH RANGE speed 50 80
  RUN file                    RUN commands/sample_commands.txt
  HELP                        HELP
  EXIT                        EXIT

BUILD AND RUN
  Qt Creator: open MiniDatabase.pro, build and run.
  Or: g++ -std=c++17 *.cpp -o minidb  then  ./minidb
  Run it from the project folder so data/ and commands/ are found.

LIMITATIONS
  - Everything is in memory. Changes are lost unless you SAVE.
  - Indexes are not saved, they have to be created again after a restart.
  - SORT, FIND and other results longer than 30 rows are cut, unless a larger
    number is asked for with LIMIT, TOP or BOTTOM.
  - Deleted records stay in the vector until the program is restarted.
  - Queries take at most two conditions, joined by AND (no OR).
  - Query numbers longer than 15 characters are rejected.
  - Removing a row from an index searches that value's row list, so it is slow
    for a value shared by very many records.
  - BENCH times depend on the machine and the build settings.

AI USAGE LOG
    Claude: Wrote data samples, sample commands, and a draft of this comment.
        https://claude.ai/share/2ca6a607-94a7-4cba-a117-fe837578e815
*/

#include <iostream>
#include <string>
#include "RecordStore.h"
#include "Database.h"
#include "Shell.h"
using namespace std;

int main(int argc, char* argv[])
{
    // another data file can be given on the command line
    string dataFile = "data/pokemon.csv";
    if (argc > 1)
        dataFile = argv[1];

    RecordStore store;
    if (!store.load(dataFile))
    {
        cout << "Error: could not load " << dataFile << endl;
        cout << "Run the program from the project folder, or give the file path" << endl;
        return 1;
    }

    cout << "Mini Database: loaded " << store.getLiveCount() << " records from " << dataFile << endl;
    cout << "Type HELP to see the commands" << endl;

    Database db(&store);
    Shell shell(&db, &store, dataFile);
    shell.run();
    return 0;
}
