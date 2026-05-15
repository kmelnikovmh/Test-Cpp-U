#include <filesystem>

#include <binary_file_tape.hpp>

namespace tape_sort {

void BinaryTapeManager::init_binary_file(const std::string& path,
                                         std::uint64_t count) {
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file) {
        throw FileError(path + " not created");
    }

    int zero = 0;
    for (std::uint64_t i = 0; i < count; ++i) {
        file.write(reinterpret_cast<char*>(&zero), sizeof(int));
    }
}

void BinaryFileTape::open_file() {
    m_file.open(file_path(), std::ios::out | std::ios::in | std::ios::binary);
    if (!m_file) {
        throw FileError(file_path());
    }
}

void BinaryFileTape::close_file() {
    if (m_file.is_open()) {
        m_file.close();
    }
}

void BinaryFileTape::update_size(std::uint64_t newSize) {
    m_len = newSize;
}

BinaryFileTape::BinaryFileTape(const std::string& path,
                               std::uint64_t length,
                               const SortConfig& config)
    : BaseFileTape(path, config), m_len(length) {
    open_file();
}

BinaryFileTape::~BinaryFileTape() {
    close_file();
}

std::uint64_t BinaryFileTape::size() const {
    return m_len;
}

int BinaryFileTape::read_impl() {
    int val;
    auto bytePos = (std::streamoff)(position() * sizeof(int));
    m_file.clear();
    m_file.seekg(bytePos, std::ios::beg);
    m_file.read(reinterpret_cast<char*>(&val), sizeof(int));
    return val;
}

void BinaryFileTape::write_impl(int value) {
    auto bytePos = (std::streamoff)(position() * sizeof(int));
    m_file.clear();
    m_file.seekp(bytePos, std::ios::beg);
    m_file.write(reinterpret_cast<char*>(&value), sizeof(int));
    m_file.flush();
}

BinaryTapeManager::BinaryTapeManager(const std::string& tmpPath, const SortConfig& config)
    : BaseFileTapeManager(tmpPath, config) {}

std::unique_ptr<ITape> BinaryTapeManager::create_tape(const std::string& path,
                                                      std::uint64_t count) const {
    init_binary_file(path, count);
    return std::make_unique<BinaryFileTape>(path, count, config());
}

std::unique_ptr<ITape> BinaryTapeManager::open_tape(const std::string& path) const {
    return std::make_unique<BinaryFileTape>(path, tape_size(path), config());
}

std::uint64_t BinaryTapeManager::tape_size(const std::string& path) const {
    auto fileSize = std::filesystem::file_size(path);
    if (fileSize % sizeof(int) != 0) {
        throw FormatError(path + " bad binary size");
    }
    return fileSize / sizeof(int);
}

}  // namespace tape_sort
