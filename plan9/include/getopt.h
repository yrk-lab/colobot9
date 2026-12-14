// GNU getopt_long_only, the part app.cpp uses (plan9/getopt.cpp).
#pragma once

struct option
{
    const char* name;
    int has_arg;
    int* flag;
    int val;
};

enum { no_argument, required_argument, optional_argument };

extern char* optarg;
extern int optind, opterr, optopt;

int getopt_long_only(int argc, char* const argv[], const char* optstring, const struct option* longopts, int* longindex);
