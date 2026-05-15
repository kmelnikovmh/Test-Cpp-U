#include <gtest/gtest.h>

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <random>
#include <string>
#include <vector>

#include "test-utils.hpp"

namespace {

#ifdef _WIN32
const std::string kExePath = "tape-sort.exe";
const std::string kSilentRedirect = " > NUL 2>&1";
#else
const std::string kExePath = "./tape-sort";
const std::string kSilentRedirect = " > /dev/null 2>&1";
#endif

int normalize_exit_code(int rc) {
#ifdef _WIN32
    return rc;
#else
    return WEXITSTATUS(rc);
#endif
}

int run_command(const std::string& command)
{
    return normalize_exit_code(std::system(command.c_str()));
}

std::vector<int> generate_random_vector()
{
    static std::mt19937 rng(std::random_device{}());

    std::uniform_int_distribution<int> sizeDist(1, 1000);
    std::uniform_int_distribution<int> valueDist(-100000, 100000);

    const int sz = sizeDist(rng);

    std::vector<int> data(sz);

    for (int& val : data) {
        val = valueDist(rng);
    }

    return data;
}

std::string to_text(const std::vector<int>& data)
{
    std::string result;

    for (size_t i = 0; i < data.size(); ++i) {
        if (i > 0) {
            result += " ";
        }

        result += std::to_string(data[i]);
    }

    return result;
}

}  // namespace

TEST(MainTest, ReturnsErrorWhenStartedWithoutArguments)
{
    EXPECT_EQ(run_command(kExePath + kSilentRedirect), 1);
}

TEST(MainTest, SortsBinaryInputFile)
{
    test_support::ScopedTempDir tempDir;

    auto configPath = tempDir.path() / "sort_config.txt";
    auto inputPath = tempDir.path() / "input.bin";
    auto outputPath = tempDir.path() / "output.bin";

    auto inputData = generate_random_vector();
    auto expected = inputData;
    std::sort(expected.begin(), expected.end());

    test_support::write_text_file(configPath, "0 0 0 0 2 8\n");
    test_support::write_binary_file(inputPath, inputData);

    std::string command =
        kExePath + " " + configPath.string() + " " +
        inputPath.string() + " " + outputPath.string() +
        kSilentRedirect;

    EXPECT_EQ(run_command(command), 0);
    EXPECT_EQ(test_support::read_binary_file(outputPath), expected);
}

TEST(MainTest, SortsTextInputFile)
{
    test_support::ScopedTempDir tempDir;

    auto configPath = tempDir.path() / "sort_config.txt";
    auto inputPath = tempDir.path() / "input.txt";
    auto outputPath = tempDir.path() / "output.txt";

    auto inputData = generate_random_vector();
    auto expected = inputData;
    std::sort(expected.begin(), expected.end());

    test_support::write_text_file(configPath, "0 0 0 0 2 8\n");
    test_support::write_text_file(inputPath, to_text(inputData));

    std::string command =
        kExePath + " " + configPath.string() + " " +
        inputPath.string() + " " + outputPath.string() +
        kSilentRedirect;

    EXPECT_EQ(run_command(command), 0);
    EXPECT_EQ(test_support::read_text_file(outputPath), to_text(expected));
}
