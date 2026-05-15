#ifndef BINARY_FILE_TAPE_HPP_
#define BINARY_FILE_TAPE_HPP_

#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

#include <tape.hpp>
#include <sort_config.hpp>

namespace tape_sort {

class BinaryFileTape final : public BaseFileTape {
private:
    std::uint64_t m_len;
    std::fstream m_file;

    void open_file() override;
    void close_file() override;
    void update_size(std::uint64_t newSize) override;
    int read_impl() override;
    void write_impl(int value) override;

public:
    BinaryFileTape(const std::string& path, std::uint64_t length, const SortConfig& config);
    ~BinaryFileTape() override;

    std::uint64_t size() const override;
};

class BinaryTapeManager final : public BaseFileTapeManager {
private:
    static void init_binary_file(const std::string& path, std::uint64_t count);

public:
    BinaryTapeManager(const std::string& tmpPath, const SortConfig& config);

    std::unique_ptr<ITape> create_tape(const std::string& path,
                                       std::uint64_t count) const override;
    std::unique_ptr<ITape> open_tape(const std::string& path) const override;
    std::uint64_t tape_size(const std::string& path) const override;
};

}  // namespace tape_sort

#endif
