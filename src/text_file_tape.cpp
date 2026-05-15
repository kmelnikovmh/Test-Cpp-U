#include <fstream>

#include <text_file_tape.hpp>

namespace tape_sort {

namespace {

std::uint64_t count_text_values(const std::string& path) {
    std::ifstream file(path);
    if (!file) {
        throw FileError(path);
    }

    std::uint64_t count = 0;
    int val;
    while (file >> val) {
        ++count;
    }

    if (!file.eof()) {
        throw FormatError(path);
    }

    return count;
}

void rewrite_value_at(const std::string& path,
                      std::uint64_t targetIdx,
                      std::uint64_t expectedLen,
                      int newValue) {
    std::string tmpPath = path + ".rewrite.tmp";

    std::ifstream input(path);
    if (!input) {
        throw FileError(path);
    }

    std::ofstream output(tmpPath, std::ios::trunc);
    if (!output) {
        throw FileError(tmpPath + " not created");
    }

    std::uint64_t idx = 0;
    int val = 0;
    bool first = true;
    while (input >> val) {
        if (!first) {
            output << ' ';
        }
        output << (idx == targetIdx ? newValue : val);
        first = false;
        ++idx;
    }

    if (!input.eof()) {
        throw FormatError(path);
    }
    if (idx != expectedLen || targetIdx >= expectedLen) {
        throw FormatError(path + " bad tape size");
    }

    output.close();
    input.close();
    std::filesystem::rename(tmpPath, path);
}

std::streamoff next_value_offset(std::ifstream& file, std::streamoff curOffset) {
    file.clear();
    file.seekg(curOffset, std::ios::beg);
    if (!file) {
        throw FormatError("bad text tape position");
    }

    int dummy = 0;
    if (!(file >> dummy)) {
        throw FormatError("text tape ended early");
    }

    file >> std::ws;
    std::streamoff nextOff = file.tellg();
    if (nextOff < 0) {
        throw FormatError("text tape ended early");
    }

    return nextOff;
}

}  // namespace

void TextTapeManager::init_text_file(const std::string& path,
                                     std::uint64_t count) {
    std::ofstream file(path, std::ios::trunc);
    if (!file) {
        throw FileError(path + " not created");
    }

    for (std::uint64_t i = 0; i < count; ++i) {
        if (i != 0) {
            file << ' ';
        }
        file << 0;
    }
}

TextFileTape::TextFileTape(const std::string& path,
                           std::uint64_t length,
                           const SortConfig& config)
    : BaseFileTape(path, config), m_len(length) {}

std::ifstream TextFileTape::open_reader() const {
    std::ifstream file(file_path());
    if (!file) {
        throw FileError(file_path());
    }
    return file;
}

void TextFileTape::open_file() {}

void TextFileTape::update_size(std::uint64_t newSize) {
    m_len = newSize;
}

std::uint64_t TextFileTape::size() const {
    return m_len;
}

int TextFileTape::read_impl() {
    std::ifstream file = open_reader();
    file.seekg(m_offset, std::ios::beg);
    if (!file) {
        throw FormatError(file_path() + " bad position");
    }

    int val = 0;
    if (!(file >> val)) {
        throw FormatError(file_path() + " bad tape size");
    }

    return val;
}

void TextFileTape::write_impl(int value) {
    rewrite_value_at(file_path(), position(), size(), value);
}

void TextFileTape::next_impl() {
    std::ifstream file = open_reader();
    m_offset = next_value_offset(file, m_offset);
}

void TextFileTape::rewind_impl() {
    m_offset = 0;
}

TextTapeManager::TextTapeManager(const std::string& tmpPath, const SortConfig& config)
    : BaseFileTapeManager(tmpPath, config) {}

std::unique_ptr<ITape> TextTapeManager::create_tape(const std::string& path,
                                                    std::uint64_t count) const {
    init_text_file(path, count);
    return std::make_unique<TextFileTape>(path, count, config());
}

std::unique_ptr<ITape> TextTapeManager::open_tape(const std::string& path) const {
    return std::make_unique<TextFileTape>(path, tape_size(path), config());
}

std::uint64_t TextTapeManager::tape_size(const std::string& path) const {
    return count_text_values(path);
}

}  // namespace tape_sort
