#include <gtest/gtest.h>

#include <filesystem>

#include "sort_config.hpp"
#include "test-utils.hpp"

namespace {

using tape_sort::SortConfig;

TEST(SortConfigTest, StoresUnsignedLimits)
{
    test_support::ScopedTempDir tempDir;
    auto configPath = tempDir.path() / "sort_config.txt";
    test_support::write_text_file(configPath, "1 2 3 4 5000000000 6000000000\n");

    SortConfig config = SortConfig::from_file(configPath.string());

    EXPECT_EQ(config.read_delay(), 1);
    EXPECT_EQ(config.write_delay(), 2);
    EXPECT_EQ(config.move_delay(), 3);
    EXPECT_EQ(config.rewind_delay(), 4);
    EXPECT_EQ(config.max_files(), 5000000000ULL);
    EXPECT_EQ(config.max_ram(), 6000000000ULL);
}

}  // namespace
