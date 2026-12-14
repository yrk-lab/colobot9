// GNU getopt_long_only, the part app.cpp uses: long options after
// one or two dashes, a value after = or in the next argument; parsing
// stops at the first argument that is not an option.
#include "getopt.h"
#include <cstring>

char* optarg;
int optind = 1, opterr = 1, optopt;

int getopt_long_only(int argc, char* const argv[], const char*, const struct option* longopts, int* longindex)
{
    optarg = nullptr;
    optopt = 0;
    if (optind >= argc || argv[optind][0] != '-' || argv[optind][1] == '\0')
        return -1;
    const char* arg = argv[optind] + 1;
    if (*arg == '-')
    {
        arg++;
        if (*arg == '\0')
        {
            optind++;
            return -1;
        }
    }
    optind++;

    const char* eq = std::strchr(arg, '=');
    size_t n = eq != nullptr ? eq - arg : std::strlen(arg);
    const option* found = nullptr;
    for (const option* o = longopts; o->name != nullptr; o++)
    {
        if (std::strncmp(o->name, arg, n) != 0)
            continue;
        if (o->name[n] == '\0')
        {
            found = o;
            break;
        }
        if (found != nullptr)
            return '?';    // ambiguous prefix
        found = o;
    }
    if (found == nullptr)
        return '?';

    if (longindex != nullptr)
        *longindex = found - longopts;
    optopt = found->val;
    if (found->has_arg == no_argument)
    {
        if (eq != nullptr)
            return '?';
    }
    else if (eq != nullptr)
        optarg = const_cast<char*>(eq + 1);
    else if (found->has_arg == required_argument)
    {
        if (optind >= argc)
            return '?';
        optarg = argv[optind++];
    }
    optopt = 0;
    if (found->flag != nullptr)
    {
        *found->flag = found->val;
        return 0;
    }
    return found->val;
}
