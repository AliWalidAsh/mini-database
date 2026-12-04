#include "Record.h"
#include <cctype>

// field names are matched without caring about capital letters, so Speed = speed
int Schema::findField(string name)
{
    for (int i = 0; i < (int)names.size(); i++)
    {
        if (names[i].length() != name.length())
            continue;
        bool same = true;
        for (int j = 0; j < (int)name.length(); j++)
        {
            if (tolower((unsigned char)names[i][j]) != tolower((unsigned char)name[j]))
                same = false;
        }
        if (same)
            return i;
    }
    return -1;
}
