// Small stand-in for googletest: the subset CBot's tests use
// (TEST_F, TEST_P, INSTANTIATE_TEST_SUITE_P, ASSERT_*, FAIL, ADD_FAILURE).
#pragma once

#include <cstdio>
#include <limits>
#include <sstream>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

namespace testing
{

class Test
{
public:
    virtual ~Test() {}
    virtual void SetUp() {}
    virtual void TearDown() {}
    virtual void TestBody() = 0;
};

template<class T>
class WithParamInterface
{
public:
    typedef T ParamType;
    static const T& GetParam() { return *param; }
    static const T* param;
};

template<class T>
const T* WithParamInterface<T>::param;

template<class... T>
std::tuple<T...> Values(T... v)
{
    return std::tuple<T...>(v...);
}

namespace internal
{

typedef Test* (*Maker)();

void AddTest(const char* suite, const char* name, Maker make);
void AddInstance(void (*run)(const char* prefix, void* values), const char* prefix, void* values);
void RunOne(const std::string& name, Maker make);
void Failed(const char* file, int line, const std::string& what);

// TEST_P bodies of fixture F, run once per value of each instance
template<class F>
struct Params
{
    static std::vector<std::pair<const char*, Maker>>& Tests()
    {
        static std::vector<std::pair<const char*, Maker>> v;
        return v;
    }

    struct Add
    {
        Add(const char* name, Maker make) { Tests().push_back({name, make}); }
    };

    typedef typename F::ParamType P;

    static void Run(const char* prefix, void* values)
    {
        std::vector<P>& v = *static_cast<std::vector<P>*>(values);
        for (auto& t : Tests())
        {
            for (size_t i = 0; i < v.size(); i++)
            {
                F::param = &v[i];
                RunOne(std::string(prefix) + "/" + t.first + "/" + std::to_string(i), t.second);
            }
        }
    }

    struct Instance
    {
        std::vector<P> values;

        template<class... T>
        Instance(const char* prefix, std::tuple<T...> t)
        {
            std::apply([this](T... x) { (values.push_back(static_cast<P>(x)), ...); }, t);
            AddInstance(Run, prefix, &values);
        }
    };
};

struct Register
{
    Register(const char* suite, const char* name, Maker make) { AddTest(suite, name, make); }
};

template<class X, class = void>
struct Printable : std::false_type {};

template<class X>
struct Printable<X, decltype(void(std::declval<std::ostream&>() << std::declval<const X&>()))> : std::true_type {};

template<class X>
std::string Show(const X& x)
{
    if constexpr (Printable<X>::value)
    {
        std::ostringstream s;
        s << x;
        return s.str();
    }
    else
        return "?";
}

struct Msg
{
    std::ostringstream s;

    template<class X>
    Msg& operator<<(const X& x) { s << x; return *this; }
    Msg& operator<<(std::ostream& (*f)(std::ostream&)) { s << f; return *this; }
};

struct Fail
{
    const char* file;
    int line;
    std::string what;

    void operator=(const Msg& m) { Failed(file, line, what + m.s.str()); }
};

template<class A, class B>
std::string Cmp(const char* op, const char* ta, const char* tb, const A& a, const B& b)
{
    return std::string(ta) + " " + op + " " + tb + " (" + Show(a) + " vs " + Show(b) + ") ";
}

} // namespace internal

void InitGoogleTest(int* argc, char** argv);
int RunAllTests();

} // namespace testing

#define RUN_ALL_TESTS() ::testing::RunAllTests()

#define GTEST_CLASS(F, N) F##_##N##_Test

#define TEST_F(F, N) \
    class GTEST_CLASS(F, N) : public F { public: void TestBody() override; }; \
    static ::testing::Test* F##_##N##_make() { return new GTEST_CLASS(F, N); } \
    static ::testing::internal::Register F##_##N##_reg(#F, #N, F##_##N##_make); \
    void GTEST_CLASS(F, N)::TestBody()

#define TEST_P(F, N) \
    class GTEST_CLASS(F, N) : public F { public: void TestBody() override; }; \
    static ::testing::Test* F##_##N##_make() { return new GTEST_CLASS(F, N); } \
    static ::testing::internal::Params<F>::Add F##_##N##_reg(#F "." #N, F##_##N##_make); \
    void GTEST_CLASS(F, N)::TestBody()

#define INSTANTIATE_TEST_SUITE_P(P, F, ...) \
    static ::testing::internal::Params<F>::Instance P##_##F##_inst(#P, __VA_ARGS__)

#define GTEST_FAIL_AT(what) ::testing::internal::Fail{__FILE__, __LINE__, what} = ::testing::internal::Msg()

#define ADD_FAILURE() GTEST_FAIL_AT("")
#define FAIL() return GTEST_FAIL_AT("")

#define ASSERT_TRUE(c) \
    if (c) ; else return GTEST_FAIL_AT(#c " is false ")

#define GTEST_CMP(op, a, b) \
    if ((a) op (b)) ; else return GTEST_FAIL_AT(::testing::internal::Cmp(#op, #a, #b, a, b))

#define ASSERT_EQ(a, b) GTEST_CMP(==, a, b)
#define ASSERT_LT(a, b) GTEST_CMP(<, a, b)
