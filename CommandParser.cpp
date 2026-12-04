#include "CommandParser.h"
#include <cctype>

static string upper(string s)
{
    for (int i = 0; i < (int)s.length(); i++)
        s[i] = toupper((unsigned char)s[i]);
    return s;
}

static string trim(string s)
{
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == string::npos)
        return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

static bool isOperator(string s)
{
    return s == "=" || s == "<" || s == "<=" || s == ">" || s == ">=";
}

// a whole number from 1 up, short enough that stoi can't overflow
static bool readCount(string s, int& n)
{
    if (s.length() == 0 || s.length() > 9)
        return false;
    for (int i = 0; i < (int)s.length(); i++)
    {
        if (!isdigit((unsigned char)s[i]))
            return false;
    }
    n = stoi(s);
    return n >= 1;
}

static bool readField(Schema* schema, string word, int& field, string& error)
{
    field = schema->findField(word);
    if (field == -1)
    {
        error = "there is no field called " + word + " (type FIELDS to see them)";
        return false;
    }
    return true;
}

// reads "field op value" starting at words[i] and moves i past it
static bool readCondition(Schema* schema, vector<string>& words, int& i, Condition& c, string& error)
{
    if (i + 3 > (int)words.size())
    {
        error = "a condition looks like: field = value";
        return false;
    }
    if (!readField(schema, words[i], c.field, error))
        return false;
    if (!isOperator(words[i + 1]))
    {
        error = words[i + 1] + " is not an operator, use = < <= > >=";
        return false;
    }
    c.op = words[i + 1];
    c.value = words[i + 2];
    i += 3;
    return true;
}

// reads "cond [AND cond]", which has to be the rest of the line
static bool readConditions(Schema* schema, vector<string>& words, int i, Query& q, string& error)
{
    if (!readCondition(schema, words, i, q.cond1, error))
        return false;
    q.hasCond1 = true;

    if (i == (int)words.size())
        return true;
    if (upper(words[i]) != "AND")
    {
        error = "expected AND before " + words[i];
        return false;
    }
    i++;
    if (!readCondition(schema, words, i, q.cond2, error))
        return false;
    q.hasCond2 = true;

    if (i != (int)words.size())
    {
        error = "only two conditions are allowed";
        return false;
    }
    return true;
}

CommandParser::CommandParser(Schema* s)
{
    schema = s;
}

// words are separated by spaces. operators are words of their own even without
// spaces (speed>80), and "quotes" keep spaces inside one value
vector<string> CommandParser::splitWords(string line)
{
    vector<string> words;
    string word = "";
    int n = line.length();

    for (int i = 0; i < n; i++)
    {
        char c = line[i];
        if (c == ' ' || c == '\t' || c == '\r' || c == '=' || c == '<' || c == '>' || c == '"')
        {
            if (word != "")
                words.push_back(word);
            word = "";
        }

        if (c == '"')
        {
            i++;
            while (i < n && line[i] != '"')
                word += line[i++];
            words.push_back(word);
            word = "";
        }
        else if (c == '=')
            words.push_back("=");
        else if (c == '<' || c == '>')
        {
            string op(1, c);
            if (i + 1 < n && line[i + 1] == '=')
            {
                op += "=";
                i++;
            }
            words.push_back(op);
        }
        else if (c != ' ' && c != '\t' && c != '\r')
            word += c;
    }
    if (word != "")
        words.push_back(word);
    return words;
}

bool CommandParser::parse(string line, Query& q, string& error)
{
    // start from a clean query so nothing is left from the last command
    q = Query();
    q.bench = false;
    q.hasCond1 = false;
    q.hasCond2 = false;
    q.cond1.field = -1;
    q.cond2.field = -1;
    q.field = -1;
    q.ascending = true;
    q.k = -1;

    line = trim(line);

    // BENCH is just a flag in front of a normal query
    if (upper(line.substr(0, 6)) == "BENCH " || upper(line) == "BENCH")
    {
        q.bench = true;
        line = trim(line.substr(5));
        if (line == "")
        {
            error = "usage: BENCH <query>";
            return false;
        }
    }

    vector<string> words = splitWords(line);
    if (words.size() == 0)
    {
        error = "empty command";
        return false;
    }
    string type = upper(words[0]);
    int n = words.size();
    q.type = type;

    bool isQuery = type == "FIND" || type == "RANGE" || type == "SORT" || type == "TOP"
                   || type == "BOTTOM" || type == "MIN" || type == "MAX" || type == "STATS";
    if (q.bench && !isQuery)
    {
        error = "BENCH only works with FIND, RANGE, SORT, TOP, BOTTOM, MIN, MAX and STATS";
        return false;
    }

    if (type == "FIND")
    {
        if (n < 2)
        {
            error = "usage: FIND field op value [AND field op value]";
            return false;
        }
        return readConditions(schema, words, 1, q, error);
    }
    if (type == "STATS")
    {
        if (n < 2 || (n > 2 && (upper(words[2]) != "WHERE" || n == 3)))
        {
            error = "usage: STATS field [WHERE field op value [AND field op value]]";
            return false;
        }
        if (!readField(schema, words[1], q.field, error))
            return false;
        if (n == 2)
            return true;
        return readConditions(schema, words, 3, q, error);
    }
    if (type == "RANGE")
    {
        if (n != 4)
        {
            error = "usage: RANGE field low high";
            return false;
        }
        q.low = words[2];
        q.high = words[3];
        return readField(schema, words[1], q.field, error);
    }
    if (type == "SORT")
    {
        string usage = "usage: SORT field ASC|DESC [LIMIT n]";
        if ((n != 3 && n != 5) || (upper(words[2]) != "ASC" && upper(words[2]) != "DESC"))
        {
            error = usage;
            return false;
        }
        q.ascending = upper(words[2]) == "ASC";
        if (n == 5 && (upper(words[3]) != "LIMIT" || !readCount(words[4], q.k)))
        {
            error = usage + ", n is a whole number from 1";
            return false;
        }
        return readField(schema, words[1], q.field, error);
    }
    if (type == "TOP" || type == "BOTTOM")
    {
        if (n != 3 || !readCount(words[1], q.k))
        {
            error = "usage: " + type + " k field, k is a whole number from 1";
            return false;
        }
        return readField(schema, words[2], q.field, error);
    }
    if (type == "MIN" || type == "MAX" || type == "TREE")
    {
        if (n != 2)
        {
            error = "usage: " + type + " field";
            return false;
        }
        return readField(schema, words[1], q.field, error);
    }
    if (type == "GET" || type == "DELETE")
    {
        if (n != 2)
        {
            error = "usage: " + type + " id";
            return false;
        }
        q.id = words[1];
        return true;
    }
    if (type == "ADD")
    {
        // values are separated by commas and may have spaces, so we don't use words here
        string rest = trim(line.substr(3));
        if (rest == "")
        {
            error = "usage: ADD v1,v2,... (one value for every field)";
            return false;
        }
        string value = "";
        for (int i = 0; i < (int)rest.length(); i++)
        {
            if (rest[i] == ',')
            {
                q.values.push_back(trim(value));
                value = "";
            }
            else
                value += rest[i];
        }
        q.values.push_back(trim(value));
        return true;
    }
    if (type == "UPDATE")
    {
        if (n != 5 || words[3] != "=")
        {
            error = "usage: UPDATE id field = value";
            return false;
        }
        q.id = words[1];
        q.value = words[4];
        return readField(schema, words[2], q.field, error);
    }
    if (type == "CREATE" || type == "DROP")
    {
        if (n != 4 || upper(words[1]) != "INDEX" || (upper(words[2]) != "HASH" && upper(words[2]) != "AVL"))
        {
            error = "usage: " + type + " INDEX HASH|AVL field";
            return false;
        }
        q.kind = upper(words[2]);
        return readField(schema, words[3], q.field, error);
    }
    if (type == "RUN")
    {
        // everything after RUN is the file name, it may have spaces
        q.path = trim(line.substr(3));
        if (q.path.length() >= 2 && q.path[0] == '"' && q.path[q.path.length() - 1] == '"')
            q.path = q.path.substr(1, q.path.length() - 2);
        if (q.path == "")
        {
            error = "usage: RUN file";
            return false;
        }
        return true;
    }
    if (type == "SAVE" || type == "INDEXES" || type == "FIELDS" || type == "HELP" || type == "EXIT")
    {
        if (n != 1)
        {
            error = type + " takes nothing after it";
            return false;
        }
        return true;
    }

    error = "unknown command " + words[0] + " (type HELP to see the commands)";
    return false;
}
