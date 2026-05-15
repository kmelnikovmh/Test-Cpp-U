#include <gtest/gtest.h>

#include <filesystem>
#include <memory>
#include <vector>

#include "test-utils.hpp"
#include "binary_file_tape.hpp"

namespace {

using tape_sort::BinaryTapeManager;
using tape_sort::ITape;
using tape_sort::SortConfig;

SortConfig make_config() {
    return SortConfig(0, 0, 0, 0, 8, 1024);
}

std::vector<int> read_all(ITape& tape) {
    std::vector<int> values;
    while (!tape.is_eof()) {
        values.push_back(tape.read());
        tape.next_pos();
    }
    return values;
}

TEST(BinaryFileTapeTest, CreateWriteReadAndRewindTape)
{
    test_support::ScopedTempDir tempDir;
    SortConfig config = make_config();
    BinaryTapeManager manager((tempDir.path() / "tmp").string(), config);
    auto tapePath = tempDir.path() / "numbers.bin";

    auto tape = manager.create_tape(tapePath.string(), 3);
    tape->write(11);
    ASSERT_TRUE(tape->next_pos());
    tape->write(-7);
    ASSERT_TRUE(tape->next_pos());
    tape->write(42);

    auto reopened = manager.open_tape(tapePath.string());
    EXPECT_EQ(read_all(*reopened), (std::vector<int>{11, -7, 42}));

    reopened->rewind();
    EXPECT_EQ(reopened->read(), 11);
}

}  // namespace
