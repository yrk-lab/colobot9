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

// std::exception_ptr, which edg9's runtime does not have (edg9
// doc/libcxx.md): only CSystemUtils's terminate handler uses it, so
// here current_exception is always empty and the handler reports
// "std::terminate called without an exception" for every crash.
#include <exception>
#include <cstdlib>
namespace std
{
exception_ptr::~exception_ptr() noexcept {}
exception_ptr::exception_ptr(const exception_ptr& other) noexcept : __ptr_(other.__ptr_) {}
exception_ptr& exception_ptr::operator=(const exception_ptr& other) noexcept
{
    __ptr_ = other.__ptr_;
    return *this;
}
exception_ptr current_exception() noexcept { return exception_ptr(); }
[[noreturn]] void rethrow_exception(exception_ptr) { std::abort(); }
}
