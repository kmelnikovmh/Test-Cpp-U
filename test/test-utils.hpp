#ifndef TEST_UTILS_HPP_
#define TEST_UTILS_HPP_

#include <chrono>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <sstream>
#include <string>
#include <vector>

namespace test_support {

class ScopedTempDir {
public:
    ScopedTempDir() {
        const auto uniqueId =
            std::chrono::steady_clock::now().time_since_epoch().count();
        m_path = std::filesystem::temp_directory_path() /
                 ("tape-sort-test-" + std::to_string(uniqueId));
        std::filesystem::create_directories(m_path);
    }

    ~ScopedTempDir() {
        std::error_code ec;
        std::filesystem::remove_all(m_path, ec);
    }

    const std::filesystem::path& path() const {
        return m_path;
    }

private:
    std::filesystem::path m_path;
};

inline void write_binary_file(const std::filesystem::path& path, const std::vector<int>& values) {
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    for (int val : values) {
        file.write(reinterpret_cast<const char*>(&val), sizeof(val));
    }
}

inline std::vector<int> read_binary_file(const std::filesystem::path& path) {
    if (!std::filesystem::exists(path)) {
        throw std::runtime_error("No file: " + path.string());
    }

    auto fileSize = std::filesystem::file_size(path);
    if (fileSize % sizeof(int) != 0) {
        throw std::runtime_error("Bad binary file size: " + path.string());
    }

    std::ifstream file(path, std::ios::binary);
    if (!file) {
        throw std::runtime_error("Can't open: " + path.string());
    }

    std::vector<int> values;
    int val = 0;
    while (file.read(reinterpret_cast<char*>(&val), sizeof(val))) {
        values.push_back(val);
    }
    return values;
}

inline void write_text_file(const std::filesystem::path& path, const std::string& content) {
    std::ofstream file(path, std::ios::trunc);
    file << content;
}

inline std::string read_text_file(const std::filesystem::path& path) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("Can't open: " + path.string());
    }
    std::ostringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

inline std::vector<int> read_text_values(const std::filesystem::path& path) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("Can't open: " + path.string());
    }

    std::vector<int> values;
    int val = 0;
    while (file >> val) {
        values.push_back(val);
    }

    if (!file.eof()) {
        throw std::runtime_error("Bad text file: " + path.string());
    }

    return values;
}

inline void write_text_values(const std::filesystem::path& path, const std::vector<int>& values) {
    std::ofstream file(path, std::ios::trunc);
    if (!file) {
        throw std::runtime_error("Can't write to: " + path.string());
    }

    for (size_t i = 0; i < values.size(); ++i) {
        if (i != 0) {
            file << ' ';
        }
        file << values[i];
    }
}

}  // namespace test_support

#endif
