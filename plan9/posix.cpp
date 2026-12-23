// POSIX calls the game makes that Plan 9's libc spells otherwise.
#include "posix.h"
#include <cstring>
#include <string>

extern "C" int putenv(char* name, char* val);    // libc's

// putenv("NAME=value"): libc's putenv takes the two apart
int putenv(char* nameval)
{
    const char* eq = std::strchr(nameval, '=');
    if (eq == nullptr)
        return -1;
    std::string name(nameval, eq - nameval);
    return putenv(name.data(), const_cast<char*>(eq + 1)) < 0 ? -1 : 0;
}

// gnulib's gl_locale_name (lib/localename), for the game's language:
// the POSIX variables in their order of precedence, else "C"
#include <cstdlib>
extern "C" const char* gl_locale_name(int, const char* categoryname)
{
    for (const char* v : { "LC_ALL", categoryname, "LANG" })
    {
        const char* s = std::getenv(v);
        if (s != nullptr && s[0] != '\0')
            return s;
    }
    return "C";
}
