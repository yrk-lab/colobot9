// Test main for CBot's tests on Plan 9 (no logger, no locale).
#include <gtest/gtest.h>

#include <string>

extern bool g_cbotTestSaveState;

int main(int argc, char* argv[])
{
    ::testing::InitGoogleTest(&argc, argv);
    for (int i = 1; i < argc; ++i)
        if (std::string(argv[i]) == "--CBotUT_TestSaveState")
            g_cbotTestSaveState = true;
    return RUN_ALL_TESTS();
}
