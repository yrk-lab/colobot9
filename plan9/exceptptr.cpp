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
