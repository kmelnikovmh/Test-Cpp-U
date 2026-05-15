#include <gtest/gtest.h>

#include <algorithm>
#include <filesystem>
#include <memory>
#include <vector>

#include "test-utils.hpp"

#include <binary_file_tape.hpp>
#include "sort.hpp"

namespace {

using tape_sort::BinaryTapeManager;
using tape_sort::ExternalTapeSorter;
using tape_sort::ITape;
using tape_sort::SortConfig;

std::vector<int> make_unsorted_values() {
    return {42, -5, 19, 0, 77, -11, 8, 3, 99, -42, 15};
}

std::vector<int> read_all(ITape& tape) {
    std::vector<int> values;
    while (!tape.is_eof()) {
        values.push_back(tape.read());
        tape.next_pos();
    }
    return values;
}

TEST(SortTest, SortsInput)
{
    test_support::ScopedTempDir tempDir;
    SortConfig config(0, 0, 0, 0, 2, sizeof(int) * 2);
    BinaryTapeManager manager((tempDir.path() / "tmp").string(), config);

    auto inputValues = make_unsorted_values();
    auto expected = inputValues;
    std::sort(expected.begin(), expected.end());

    auto inputPath = tempDir.path() / "input.bin";
    auto outputPath = tempDir.path() / "output.bin";
    test_support::write_binary_file(inputPath, inputValues);

    auto input = manager.open_tape(inputPath.string());
    auto output = manager.create_tape(outputPath.string(), 0);
    ExternalTapeSorter sorter(manager, config.max_files(), config.max_ram());

    sorter.sort(*input, *output);

    EXPECT_EQ(test_support::read_binary_file(outputPath), expected);
    output->rewind();
    EXPECT_EQ(read_all(*output), expected);
}

}  // namespace
