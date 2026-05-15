#include <gtest/gtest.h>

#include <filesystem>
#include <memory>
#include <vector>

#include "test-utils.hpp"
#include "text_file_tape.hpp"

namespace {

using tape_sort::ITape;
using tape_sort::SortConfig;
using tape_sort::TextTapeManager;

SortConfig make_config() {
    return SortConfig(0, 0, 0, 0, 8, 1024);
}

TEST(TextFileTapeTest, ReadsValues)
{
    test_support::ScopedTempDir tempDir;
    SortConfig config = make_config();
    TextTapeManager manager((tempDir.path() / "tmp").string(), config);
    auto tapePath = tempDir.path() / "numbers.txt";
    test_support::write_text_file(tapePath, "-10 5 1234 -99999 7");

    auto tape = manager.open_tape(tapePath.string());

    EXPECT_EQ(tape->read(), -10);
    ASSERT_TRUE(tape->next_pos());
    EXPECT_EQ(tape->read(), 5);
    ASSERT_TRUE(tape->next_pos());
    EXPECT_EQ(tape->read(), 1234);
    ASSERT_TRUE(tape->next_pos());
    EXPECT_EQ(tape->read(), -99999);
    ASSERT_TRUE(tape->next_pos());
    EXPECT_EQ(tape->read(), 7);
    EXPECT_FALSE(tape->next_pos());
    EXPECT_TRUE(tape->is_eof());
}

}  // namespace
