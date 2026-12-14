// The runner behind gtest/gtest.h.
#include <gtest/gtest.h>

#include <cstring>
#include <exception>

namespace testing
{
namespace internal
{

struct Case
{
    const char* suite;
    const char* name;
    Maker make;
};

struct Inst
{
    void (*run)(const char*, void*);
    const char* prefix;
    void* values;
};

static std::vector<Case>& Cases()
{
    static std::vector<Case> v;
    return v;
}

static std::vector<Inst>& Insts()
{
    static std::vector<Inst> v;
    return v;
}

static const char* filter;
static int nrun, nfail;
static bool failed;

void AddTest(const char* suite, const char* name, Maker make)
{
    Cases().push_back({suite, name, make});
}

void AddInstance(void (*run)(const char*, void*), const char* prefix, void* values)
{
    Insts().push_back({run, prefix, values});
}

void Failed(const char* file, int line, const std::string& what)
{
    failed = true;
    std::printf("%s:%d: failure: %s\n", file, line, what.c_str());
}

void RunOne(const std::string& name, Maker make)
{
    if (filter != nullptr && std::strstr(name.c_str(), filter) == nullptr)
        return;
    if (name.find("DISABLED_") != std::string::npos)
        return;
    std::printf("[ RUN      ] %s\n", name.c_str());
    std::fflush(stdout);
    failed = false;
    Test* t = make();
    try
    {
        t->SetUp();
        t->TestBody();
        t->TearDown();
    }
    catch (std::exception& e)
    {
        Failed("?", 0, std::string("exception: ") + e.what());
    }
    catch (...)
    {
        Failed("?", 0, "unknown exception");
    }
    delete t;
    nrun++;
    if (failed)
        nfail++;
    std::printf("%s %s\n", failed ? "[  FAILED  ]" : "[       OK ]", name.c_str());
    std::fflush(stdout);
}

} // namespace internal

void InitGoogleTest(int* argc, char** argv)
{
    // a first argument not starting with - selects tests by substring
    if (*argc > 1 && argv[1][0] != '-')
        internal::filter = argv[1];
}

int RunAllTests()
{
    using namespace internal;
    for (auto& c : Cases())
        RunOne(std::string(c.suite) + "." + c.name, c.make);
    for (auto& i : Insts())
        i.run(i.prefix, i.values);
    std::printf("%d tests, %d failed\n", nrun, nfail);
    return nfail != 0;
}

} // namespace testing
