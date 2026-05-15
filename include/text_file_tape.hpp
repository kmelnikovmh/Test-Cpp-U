#ifndef TEXT_FILE_TAPE_HPP_
#define TEXT_FILE_TAPE_HPP_

#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

#include <tape.hpp>
#include <sort_config.hpp>

namespace tape_sort {

class TextFileTape final : public BaseFileTape {
private:
    std::uint64_t m_len;
    std::streamoff m_offset = 0;

    std::ifstream open_reader() const;

    void open_file() override;
    void update_size(std::uint64_t newSize) override;
    int read_impl() override;
    void write_impl(int value) override;
    void next_impl() override;
    void rewind_impl() override;

public:
    TextFileTape(const std::string& path, std::uint64_t length, const SortConfig& config);
    ~TextFileTape() override = default;

    std::uint64_t size() const override;
};

class TextTapeManager final : public BaseFileTapeManager {
private:
    static void init_text_file(const std::string& path, std::uint64_t count);

public:
    TextTapeManager(const std::string& tmpPath, const SortConfig& config);

    std::unique_ptr<ITape> create_tape(const std::string& path,
                                       std::uint64_t count) const override;
    std::unique_ptr<ITape> open_tape(const std::string& path) const override;
    std::uint64_t tape_size(const std::string& path) const override;
};

}  // namespace tape_sort

#endif
